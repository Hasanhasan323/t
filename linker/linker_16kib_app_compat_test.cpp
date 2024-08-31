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

#include "elf_max_page_size.h"

#include <android-base/file.h>
#include <android-base/properties.h>
#include <android-base/stringprintf.h>
#include <dlfcn.h>
#include <gtest/gtest.h>
#include <unistd.h>

#include <string>

using ::android::base::GetBoolProperty;
using ::android::base::GetExecutableDirectory;
using ::android::base::StringPrintf;

#define TEST_LIB TEST_LIB_4KIB

static std::string GetTestElfPath(const std::string& filename) {
  static std::string test_data_dir = GetExecutableDirectory();

  return test_data_dir + "/" + filename;
}

TEST(AppCompat16KiB, Load4KiBElfOn16KiBPageSizeDevice) {
  if (getpagesize() != 0x4000) {
    GTEST_SKIP() << "This test is only applicable to 16kB page-size devices";
  }

  std::string path = GetTestElfPath(TEST_LIB);

  void* handle = dlopen(path.c_str(), RTLD_LAZY);

  const char* dlopen_error = dlerror();

  bool app_compat_enabled = GetBoolProperty("bionic.linker.16kb.app_compat.enabled", false);

  if (app_compat_enabled) {
    ASSERT_NE(handle, nullptr) << "Failed to open shared library \"" << TEST_LIB
                               << "\": " << dlopen_error;
    loader_test_t loader_test = (loader_test_t)dlsym(handle, TEST_FUNC);
    const char* dlsym_error = dlerror();

    ASSERT_EQ(dlsym_error, nullptr)
        << "Failed to locate symbol \"" << TEST_FUNC << "\": " << dlsym_error;

    for (int i = 1; i <= 5; i++) {
      int res = loader_test();
      ASSERT_EQ(res, TEST_RESULT_BASE + (i * TEST_RESULT_ADDEND));
    }

    ASSERT_EQ(dlclose(handle), 0);
  } else {
    ASSERT_EQ(handle, nullptr);

    const std::string expected_error = StringPrintf(
        "dlopen failed: \"%s\" program alignment (%d) cannot be smaller than system page size (%d)",
        path.c_str(), 4096, getpagesize());

    ASSERT_EQ(expected_error, dlopen_error);
  }
}
