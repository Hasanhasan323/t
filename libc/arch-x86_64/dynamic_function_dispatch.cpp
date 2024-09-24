/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include <stddef.h>

#include <private/bionic_ifuncs.h>

static bool is_cpu_x86_64_v3() {
  __builtin_cpu_init();
  return __builtin_cpu_supports("x86-64-v3");
}

/*
 * Defines an ifunc for `func_name`, presuming that there's a baseline llvm-libc
 * impl and x86-64-v3 impl provided by llvm-libc.
 */
#define DEFINE_LLVM_LIBC_OPT_IFUNC(func_name, FUNC_NAME) \
  DEFINE_IFUNC_FOR(func_name) {                          \
    if (is_cpu_x86_64_v3()) {                            \
      return llvmlibc_x86_64_v3::func_name;              \
    }                                                    \
    return llvmlibc_x86_64_baseline::func_name;          \
  }                                                      \
  FUNC_NAME##_SHIM()

/*
 * Declares prototypes for the given llvm-libc func, and defines an ifunc to
 * pick them based on whether the current chip is at least x86-64-v3.
 */
#define DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(return_ty, func_name, FUNC_NAME, ...) \
  namespace llvmlibc_x86_64_baseline {                                               \
  return_ty func_name(__VA_ARGS__);                                                  \
  }                                                                                  \
  namespace llvmlibc_x86_64_v3 {                                                     \
  return_ty func_name(__VA_ARGS__);                                                  \
  }                                                                                  \
  extern "C" {                                                                       \
  DEFINE_LLVM_LIBC_OPT_IFUNC(func_name, FUNC_NAME)                                   \
  }

DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(int, memcmp, MEMCMP, const void*, const void*, size_t)
// N.B., memcpy is 'aliased' to memmove below.
DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(void*, memmove, MEMMOVE, void*, const void*, size_t)

/* These would be nice to have, but llvm-libc currently offers pretty trivial
 * implementations, so they're either provided directly as part of an llvm-libc
 * `whole_static_lib`, or have custom asm implementations.
 *
 * DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(void*, memchr, MEMCHR, const void*, int, size_t)
 * DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(char*, strchr, STRCHR, const char*, int)
 * DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(char*, strchrnul, STRCHRNUL, const char*, int)
 * DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(char*, strrchr, STRRCHR, const char*, int)
 * DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(int, strcmp, STRCMP, const char*, const char*)
 * DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(int, strncmp, STRNCMP, const char*, const char*, size_t)
 * DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(size_t, strlen, STRLEN, const char*)
 * DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(size_t, strnlen, STRNLEN, const char*, size_t)
 *
 * // NOTE: stpcpy and strcpy are implemented in terms of `llvm_libc::strlen()` +
 * // `llvm_libc::memcpy()`, but the strlen is an llvm-libc one, which is pretty
 * // simplistic.
 * DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(char*, stpcpy, STPCPY, char*, const char*)
 * DECLARE_AND_DEFINE_LLVM_LIBC_OPT_IFUNC(char*, strcpy, STRCPY, char*, const char*)
 */

extern "C" {

DEFINE_IFUNC_FOR(memcpy) {
  return memmove_resolver();
}
MEMCPY_SHIM()

DEFINE_IFUNC_FOR(memset) {
  __builtin_cpu_init();
  if (__builtin_cpu_supports("avx2")) RETURN_FUNC(memset_func_t, memset_avx2);
  RETURN_FUNC(memset_func_t, memset_generic);
}
MEMSET_SHIM()

DEFINE_IFUNC_FOR(__memset_chk) {
  __builtin_cpu_init();
  if (__builtin_cpu_supports("avx2")) RETURN_FUNC(__memset_chk_func_t, __memset_chk_avx2);
  RETURN_FUNC(__memset_chk_func_t, __memset_chk_generic);
}
__MEMSET_CHK_SHIM()

}  // extern "C"
