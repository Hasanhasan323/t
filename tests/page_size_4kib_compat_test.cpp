/*
 * Copyright (C) 2024 The Android Open Source Project
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *  * Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *  * Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
 * OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

/*
 * NOTE: These tests ensure that mitigations for in-field apps
 * breakages, on 4KiB base page size devices due to platform ELFs
 * having segment alignment > 4KiB are working as expected.
 */

#include "elf_max_page_size.h"

#include <android-base/file.h>
#include <android-base/stringprintf.h>
#include <dlfcn.h>
#include <gtest/gtest.h>
#include <meminfo/procmeminfo.h>
#include <sys/mman.h>
#include <unistd.h>

#include <algorithm>
#include <string>

#include "gtest_globals.h"

using ::android::base::ReadFileToString;
using ::android::base::StringPrintf;

using android::meminfo::ProcMemInfo;
using android::meminfo::Vma;

using LoadSegmentCallback = std::function<bool(const Vma&)>;

#define TEST_LIB_NR_LOAD_SEGMENTS 4UL

static bool CanReadSmaps() {
  static std::string smaps;
  smaps.reserve(0x100000);

  // Check that the page table walks from smaps are valid.
  // The kernel will likely panic if this isn't the case.
  return ReadFileToString("/proc/self/smaps", &smaps);
}

static std::vector<Vma> GetProcessTestVmas() {
  std::string elfPath = GetTestLibRoot() + "/libtest_elf_max_page_size_16kib.so";
  std::vector<Vma> vmas;
  int loads_found = 0;

  auto vmaCollectorCb = [&vmas, &loads_found, &elfPath](const Vma& vma) {
    if (loads_found == TEST_LIB_NR_LOAD_SEGMENTS) {
      return false;
    }

    if (vma.name == elfPath) {
      loads_found += 1;
    }

    if (loads_found > 0) {
      vmas.push_back(vma);
    }

    return true;
  };

  ProcMemInfo meminfo(getpid());
  meminfo.ForEachVmaFromMaps(vmaCollectorCb);

  return vmas;
}

static bool MlockVma(const Vma& vma) {
  void* start = reinterpret_cast<void*>(vma.start);
  size_t len = vma.end - vma.start;

  // Some segments may be map to an area larger than
  // the backing file, due to NO_BITS sections
  // (e.g. .relro_padding). In this case mlock will
  // fail with EFAULT. This is converted to ENOMEM
  // for userspace to be POSIX compliant.
  return mlock(start, len) == 0 || errno == ENOMEM;
}

static bool MprotectVma(const Vma& vma) {
  void* start = reinterpret_cast<void*>(vma.start);
  size_t len = vma.end - vma.start;
  int flags = vma.flags;
  int newFlags = 0;

  // Choose suitable new different permissions.
  if (flags == PROT_NONE) {
    newFlags = PROT_READ;
  } else if (flags == PROT_READ) {
    newFlags = PROT_NONE;
  } else if (flags & PROT_WRITE) {
    newFlags = flags ^ PROT_WRITE;
  } else if (flags & PROT_EXEC) {
    newFlags = flags ^ PROT_EXEC;
  }

  return mprotect(start, len, newFlags) == 0;
}

class PageSize4KiBCompatTest : public ::testing::Test {
 protected:
  static void SetUpTestSuite() {
    if (getpagesize() != 0x1000) {
      GTEST_SKIP() << "This test is only applicable to 4KiB page-size devices";
    }

    std::string pgsize_migration;
    ASSERT_TRUE(ReadFileToString("/sys/kernel/mm/pgsize_migration/enabled", &pgsize_migration));
    bool enabled = pgsize_migration.find("1") != std::string::npos;

    if (!enabled) {
      GTEST_SKIP() << "Page-size migration is not enabled on this device kernel";
    }
  }

  void ValidateVmas(const std::vector<Vma>& vmas) {
    // We expect it to be more than the number of segments
    // since the ELF has alignment padding.
    ASSERT_GT(vmas.size(), TEST_LIB_NR_LOAD_SEGMENTS);

    for (const auto& vma : vmas) {
      ASSERT_NE(std::find(validNames.begin(), validNames.end(), vma.name), validNames.end())
          << "Unexpected vma name: " << vma.name;
      ASSERT_LT(vma.start, vma.end)
          << "Invalid vma range: [" << vma.start << ", " << vma.end << "]; name: " << vma.name;
    }
  }

  void ForEachLoadSegment(const std::vector<Vma>& vmas, LoadSegmentCallback cb) {
    for (const auto& vma : vmas) {
      if (vma.name != elfPath) {
        continue;
      }
      ASSERT_TRUE(cb(vma)) << "Failed for " << vma.name << " Error: " << strerror(errno);
    }
  }

  void CompareVmas(const std::vector<Vma>& newVmas, const std::vector<Vma>& oldVmas) {
    ASSERT_EQ(newVmas.size(), oldVmas.size());

    for (size_t i = 0; i < oldVmas.size(); i++) {
      const Vma& newVma = newVmas[i];
      const Vma& oldVma = oldVmas[i];

      ASSERT_EQ(newVma.name, oldVma.name);
      ASSERT_EQ(newVma.start, oldVma.start)
          << "start addr mismatch for VMA (" << newVma.name << ")";
      ASSERT_EQ(newVma.end, oldVma.end) << "end addr mismatch for VMA (" << newVma.name << ")";
    }
  }

  void RestoreProtections(std::vector<Vma>& oldVmas) {
    for (const auto& vma : oldVmas) {
      if (vma.name != elfPath) {
        continue;
      }

      void* start = reinterpret_cast<void*>(vma.start);
      size_t len = vma.end - vma.start;
      int flags = vma.flags;

      ASSERT_EQ(mprotect(start, len, flags), 0)
          << "VMA name: " << vma.name << " Failed mprotect: " << strerror(errno);
    }
  }

 public:
  virtual void SetUp() override {
    handle = dlopen(elfPath.c_str(), RTLD_LAZY);
    const char* dlopen_error = dlerror();
    ASSERT_NE(handle, nullptr) << "Failed to dlopen shared library \"" << elfPath
                               << "\": " << dlopen_error;

    loader_test_func_t loader_test_func = (loader_test_func_t)dlsym(handle, "loader_test_func");
    const char* dlsym_error = dlerror();
    ASSERT_EQ(dlsym_error, nullptr)
        << "Failed to locate symbol \"loader_test_func\": " << dlsym_error;

    for (int i = 1; i <= 5; i++) {
      int res = loader_test_func();
      ASSERT_EQ(res, TEST_RESULT_BASE + (i * TEST_RESULT_INCREMENT));
    }
  }

  virtual void TearDown() override { ASSERT_EQ(dlclose(handle), 0); }

  void* handle = nullptr;
  std::string elfPath = GetTestLibRoot() + "/libtest_elf_max_page_size_16kib.so";
  std::vector<std::string> validNames = {elfPath, "[page size compat]", "" /* PROT_NONE */};
};

TEST_F(PageSize4KiBCompatTest, ElfAlignment16KiB_MlockSplitPaddingVma) {
  std::vector<Vma> oldVmas = GetProcessTestVmas();
  ValidateVmas(oldVmas);

  ForEachLoadSegment(oldVmas, &MlockVma);

  std::vector<Vma> newVmas = GetProcessTestVmas();
  ValidateVmas(newVmas);

  // Expect that the new VMAs are the same as old
  // since the splitting operations were only performed
  // the boundaries.
  CompareVmas(newVmas, oldVmas);

  ASSERT_TRUE(CanReadSmaps());
}

TEST_F(PageSize4KiBCompatTest, ElfAlignment16KiB_MprotectSplitPaddingVma) {
  std::vector<Vma> oldVmas = GetProcessTestVmas();
  ValidateVmas(oldVmas);

  ForEachLoadSegment(oldVmas, &MprotectVma);

  std::vector<Vma> newVmas = GetProcessTestVmas();
  ValidateVmas(newVmas);

  // Expect that the new VMAs are the same as old
  // since the splitting operations were only performed
  // the boundaries.
  CompareVmas(newVmas, oldVmas);

  ASSERT_TRUE(CanReadSmaps());

  // Restore the protections to allow proper teardown
  RestoreProtections(oldVmas);
}
