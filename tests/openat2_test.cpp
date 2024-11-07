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

#include <errno.h>
#include <fcntl.h>
#include <linux/openat2.h>
#include <stdint.h>

TEST(openat2, openat2) {
#if defined(__GLIBC__)
  GTEST_SKIP() << "older glibc does not define openat2";
#else   // __GLIBC__
  // All supported flags for resolve.
  uint64_t resolve_all = RESOLVE_BENEATH | RESOLVE_CACHED | RESOLVE_IN_ROOT |
                         RESOLVE_NO_MAGICLINKS | RESOLVE_NO_SYMLINKS | RESOLVE_NO_XDEV;
  struct open_how how {
    .flags = O_RDONLY, .mode = 0, .resolve = RESOLVE_BENEATH & resolve_all,
  };
  int fd = openat2(AT_FDCWD, "/proc/version", &how, sizeof(struct open_how));
  // We've asked for an absolute filename while specifying RESOLVE_BENEATH.
  // This should fail with EXDEV.
  // Not all kernels support openat2 (it was introduced in Linux 5.6).
  if (fd == -1 && errno == ENOSYS) GTEST_SKIP() << "no openat2() in this kernel";
  // This assert should fail.
  ASSERT_NE(fd, -1);
#endif  // __GLIBC__
}
