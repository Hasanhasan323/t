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

#include <gtest/gtest.h>
#include <procinfo/process_map.h>
#include <sys/utsname.h>
#include <regex>
#include <string>
#include "./libs/xom_test_lib.h"
#include "gtest_globals.h"

// Primary Part Numbers of CPUs that implement FEAT_PAN3, thus have support for SCTLR_ELx.EPAN.
// This list needs to be manually maintained.
static const char* cpus_with_epan[] = {
    "0xd46",  // Cortex-A510
    "0xd4d",  // Cortex-A715
    "0xd4e",  // Cortex-X3
    "0xd80",  // Cortex-A520
    "0xd81",  // Cortex-A720
    "0xd82",  // Cortex-X4
};

static bool parse_kernel_release(long* const major, long* const minor) {
  struct utsname buf;
  if (uname(&buf) == -1) {
    return false;
  }
  return sscanf(buf.release, "%ld.%ld", major, minor) == 2;
}

static bool check_kernel_version() {
  // EPAN (FEAT_PAN3) and XOM are supported in the kernel since 5.13
  // https://patchwork.kernel.org/project/linux-arm-kernel/patch/20210426142710.GA10892@arm.com/#24140615
  // which was merged in:
  // https://android-review.googlesource.com/c/kernel/common/+/1703385/-1..4
  long major = 0, minor = 0;
  if (!parse_kernel_release(&major, &minor)) {
    return false;
  }
  if (major > 5) {
    return true;
  }
  if (major == 5 && minor >= 13) {
    return true;
  }
  return false;
}

// Check if the test library is mapped execute-only
static bool check_maps() {
  bool loaded_xo = false;
  EXPECT_TRUE(android::procinfo::ReadMapFile(
      "/proc/self/maps", [&](const android::procinfo::MapInfo& mapinfo) {
        if (std::string::npos != mapinfo.name.find("libxom_test.so") &&
            (mapinfo.flags & PROT_EXEC) && !(mapinfo.flags & (PROT_READ | PROT_WRITE))) {
          loaded_xo = true;
        }
      }));

  return loaded_xo;
}

// Check whether the CPU has support for EPAN (FEAT_PAN3).
// Execute-only sections on hardware without EPAN, but with a sufficiently recent kernel are
// marked correctly as execute-only by the kernel, however no signal is raised if
// the section is read, causing the test to fail. Since there is no HWCAP for FEAT_PAN3,
// check from the list, whether EPAN is available or skip the test accordingly.
static bool check_cpu() {
  char line[255];
  std::regex cpu_part_regex("CPU part\\s*:\\s*(0x[0-9a-fA-F]+)\\s*");
  std::cmatch result;
  FILE* cpuinfo = fopen("/proc/cpuinfo", "r");
  if (!cpuinfo) {
    GTEST_LOG_(ERROR) << "cannot read /proc/cpuinfo: " << strerror(errno);
    return false;
  }
  while (fgets(line, sizeof(line), cpuinfo) != NULL) {
    if (!std::regex_match((const char*)line, result, cpu_part_regex)) {
      continue;
    }
    for (auto cpu_part : cpus_with_epan) {
      if (strcmp(cpu_part, result[1].str().c_str()) == 0) {
        return true;
      }
    }
  }
  return false;
}

static void invalid_read() {
  uintptr_t funcptr = reinterpret_cast<uintptr_t>(&xom_test_dummy);
  volatile uint32_t x = *(reinterpret_cast<uint32_t*>(funcptr));  // this should crash
  (void)x;
}

TEST(xom, xom_smoke) {
  if (!check_kernel_version()) {
    GTEST_SKIP() << "XOM is not supported by this kernel";
  }
  if (!check_maps()) {
    GTEST_SKIP() << "XOM not supported, library is not mapped execute-only";
  }
  if (!check_cpu()) {
    GTEST_SKIP() << "XOM is not supported by this CPU";
  }
  ASSERT_EXIT(invalid_read(), testing::KilledBySignal(SIGSEGV), "");
}
