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
 * These tests confirm that the mitigations implemented to prevent application failures on
 * 4KiB base page size devices are working as expected.
 *
 * Specifically, these tests address potential issues caused by:
 *
 * - Platform ELF files with segment alignment greater than 4KiB: Moving to 16KiB page size
 *   requires ELFs to have a larger than 4KiB alignment.
 *
 * - Enabled segment extension: This feature, designed to reduce memory usage by removing
 *   unused memory regions between program segments, when the Elf segment alignment is
 *   greater than the runtime page size, is known to cause some obfuscated applications
 *   to break.
 *
 *   These tests ensure that the implemented solutions (mitigations) to prevent application
 *   failures in these scenarios, are working as expected.
 */

#include "page_size_compat_helpers.h"

#include <android-base/file.h>
#include <android-base/stringprintf.h>
#include <meminfo/procmeminfo.h>
#include <sys/mman.h>
#include <unistd.h>

#include <algorithm>
#include <string>

using ::android::base::ReadFileToString;

using android::meminfo::ProcMemInfo;
using android::meminfo::Vma;

using LoadSegmentCallback = std::function<bool(const Vma&)>;

static std::string kElfPath = GetTestLibRoot() + "/libtest_elf_max_page_size_16kib.so";

static bool CanReadSmaps() {
  static std::string smaps;

  // Check that the page table walks from smaps are valid.
  // The kernel will likely panic if this isn't the case.
  return ReadFileToString("/proc/self/smaps", &smaps);
}

static std::vector<Vma> GetProcessTestVmas() {
  uint64_t startVaddr = UINT64_MAX;;
  uint64_t endVaddr = 0;
  std::string elfPath = kElfPath;

  auto libRangeCb = [&elfPath, &startVaddr, &endVaddr](const Vma& vma) {
    if (vma.name != elfPath) return true;

    startVaddr = std::min(startVaddr, vma.start);
    endVaddr = std::max(endVaddr, vma.end);

    return true;
  };

  std::vector<Vma> vmas;

  auto vmaCollectorCb = [&startVaddr, &endVaddr, &vmas](const Vma& vma) {
    if (vma.start >= startVaddr && vma.end <= endVaddr) vmas.push_back(vma);

    return true;
  };

  ProcMemInfo meminfo(getpid());

  // Get the full extent of any VMAs backed by the file
  meminfo.ForEachVmaFromMaps(libRangeCb);
  // Collect all the VMAs in the range even if not backed by the file (e.g. NO_BITS sections)
  meminfo.ForEachVmaFromMaps(vmaCollectorCb);

  return vmas;
}

void ValidateVmas(const std::vector<Vma>& vmas) {
  static std::vector<std::string> validNames = {kElfPath, "[page size compat]", "" /* PROT_NONE */};

  ASSERT_GT(vmas.size(), 0U);

  for (const auto& vma : vmas) {
    ASSERT_NE(std::find(validNames.begin(), validNames.end(), vma.name), validNames.end())
        << "Unexpected vma name: " << vma.name;
    ASSERT_LT(vma.start, vma.end) << "Invalid vma range: [" << vma.start << ", " << vma.end
                                  << "]; name: " << vma.name;
  }
}

void CompareVmaNamesAndRanges(const std::vector<Vma>& newVmas, const std::vector<Vma>& oldVmas) {
  for (size_t i = 0; i < oldVmas.size(); i++) {
    const Vma& newVma = newVmas[i];
    const Vma& oldVma = oldVmas[i];

    ASSERT_EQ(newVma.name, oldVma.name);
    ASSERT_EQ(newVma.start, oldVma.start) << "start addr mismatch for VMA (" << newVma.name << ")";
    ASSERT_EQ(newVma.end, oldVma.end) << "end addr mismatch for VMA (" << newVma.name << ")";
  }
}

void ForEachLoadSegment(const std::vector<Vma>& vmas, LoadSegmentCallback cb) {
  for (const auto& vma : vmas) {
    if (vma.name != kElfPath) {
      continue;
    }
    ASSERT_TRUE(cb(vma)) << "Failed for " << vma.name << " Error: " << strerror(errno);
  }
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

 public:
  virtual void SetUp() override {
    OpenTestLibrary(kElfPath, false, &handle);

    CallTestFunction(handle);
  }

  void* handle = nullptr;
};

TEST_F(PageSize4KiBCompatTest,
       ElfAlignment16KiB_MlockSplitPaddingVmaAtBoundary_DoesntChangeVmaRanges) {
  std::vector<Vma> oldVmas = GetProcessTestVmas();
  ValidateVmas(oldVmas);

  ForEachLoadSegment(oldVmas, [](const Vma& vma) {
    void* start = reinterpret_cast<void*>(vma.start);
    size_t len = vma.end - vma.start;

    // Some segments may be mapped to an area larger than
    // the backing file, due to NO_BITS sections
    // (e.g. .relro_padding). In this case mlock will
    // fail with ENOMEM
    return mlock(start, len) == 0 || errno == ENOMEM;
  });

  std::vector<Vma> newVmas = GetProcessTestVmas();

  ValidateVmas(newVmas);

  // Expect that the new VMAs are the same as old
  // since the splitting operations were only performed
  // at the boundaries.
  ASSERT_EQ(newVmas.size(), oldVmas.size());
  CompareVmaNamesAndRanges(newVmas, oldVmas);

  ASSERT_TRUE(CanReadSmaps());
}

TEST_F(PageSize4KiBCompatTest,
       ElfAlignment16KiB_MprotectSplitPaddingVmaAtBoundary_DoesntChangeVmaRanges) {
  std::vector<Vma> oldVmas = GetProcessTestVmas();
  ValidateVmas(oldVmas);

  ForEachLoadSegment(oldVmas, [](const Vma& vma) {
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
  });

  std::vector<Vma> newVmas = GetProcessTestVmas();
  ValidateVmas(newVmas);

  // Expect that the new VMAs are the same as old
  // since the splitting operations were only performed
  // at the boundaries.
  ASSERT_EQ(newVmas.size(), oldVmas.size());
  CompareVmaNamesAndRanges(newVmas, oldVmas);

  ASSERT_TRUE(CanReadSmaps());
}
