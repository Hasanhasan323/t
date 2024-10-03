#!/bin/bash
#
# Bionic doesn't support the references to STB_LOCAL symbols of type STT_TLS
# and STT_SECTION that ld.gold generates. Set NDK21E to the path to a copy of
# NDK r21e, which still has ld.gold (unlike the platform build or newer NDKs).
#
# In case of using newer NDKs, set CC to the path where the crosscompiler
# is located.

set -e

cat >test.c <<EOF
  static __thread int tls_var_1;
  extern __thread int tls_var_2;
  int* getaddr1() { return &tls_var_1; }
  int* getaddr2() { return &tls_var_2; }
EOF
cat >test2.c <<EOF
  __attribute__((visibility("hidden"))) __thread int tls_var_2;
EOF

build() {
  arch=$1
  target=$2
  ldpath=$3

  $NDK21E/toolchains/llvm/prebuilt/linux-x86_64/bin/clang -O2 --target=$target \
      -fpic -shared -o $arch/libtest_invalid-local-tls.so -fno-emulated-tls \
      -fuse-ld=ld.gold --ld-path=$ldpath -Wl,-z,max-page-size=16384 test.c test2.c
}

build arm armv7a-linux-androideabi29 $CC/aarch64-linux-gnu-ld.gold
build arm64 aarch64-linux-android29 $CC/aarch64-linux-gnu-ld.gold
build x86 i686-linux-android29 $CC/ld.gold
build x86_64 x86_64-linux-android29 $CC/ld.gold

