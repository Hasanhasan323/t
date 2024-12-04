/*
 * Copyright (C) 2008 The Android Open Source Project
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

#include "malloc_common.h"

extern "C" void* __mmap(void*, size_t, int, int, int, size_t);

void* sys_mmap64(void* addr, size_t size, int prot, int flags, int fd, off64_t offset) {
  return __mmap(addr, size, prot, flags, fd, offset);
}
void* mmap64(void* addr, size_t size, int prot, int flags, int fd, off64_t offset) {
  auto dispatch_table = GetDispatchTable();
  if (__predict_false(dispatch_table!= nullptr)
      && __predict_false(dispatch_table->mmap64 != nullptr)) {
    return dispatch_table->mmap64(addr, size, prot, flags, fd, offset);
  }
  return __mmap(addr, size, prot, flags, fd, offset);
}
void* mmap(void* addr, size_t size, int prot, int flags, int fd, off_t offset) {
  return mmap64(addr, size, prot, flags, fd, static_cast<off64_t>(offset));
}

extern "C" void* __mremap(void*, size_t, size_t, int, void*);

void* sys_mremap(void* old_address, size_t old_size, size_t new_size, int flags, void* new_address) {
  return __mremap(old_address, old_size, new_size, flags, new_address);
}

void* mremap(void* old_address, size_t old_size, size_t new_size, int flags, ...) {
  void* new_address = nullptr;
  if ((flags & MREMAP_FIXED) != 0) {
    va_list ap;
    va_start(ap, flags);
    new_address = va_arg(ap, void*);
    va_end(ap);
  }
  auto dispatch_table = GetDispatchTable();
  if (__predict_false(dispatch_table!= nullptr)
      && __predict_false(dispatch_table->mremap != nullptr)) {
    return dispatch_table->mremap(old_address, old_size, new_size, flags, new_address);
  }
  return __mremap(old_address, old_size, new_size, flags, new_address);
}