// SPDX-License-Identifier: Apache-2.0

#include "linker_phdr.h"

#include <stddef.h>
#include <stdint.h>

#include <android-base/file.h>

// See current fuzz coverage here:
// https://android-coverage.googleplex.com/fuzz_targets/ElfReader_fuzzer/index.html

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  TemporaryFile tf;
  android::base::WriteFully(tf.fd, data, size);

  ElfReader er;
  er.Read(tf.path, tf.fd, 0, size);
  return 0;
}
