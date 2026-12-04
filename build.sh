#!/bin/sh

V8EVAL_ROOT=`cd $(dirname ${0}) && pwd`

PLATFORM=`uname`
if [ ! ${PLATFORM} = "Linux" -a ! ${PLATFORM} = "Darwin" ]; then
  echo "unsupported platform: ${PLATFORM}"
  exit 1
fi

V8_VERSION=15.8.62.84
V8_OUT=${V8EVAL_ROOT}/v8/out.gn/x64.release

# V8 objects are assembled with CREL relocations on Linux, which only the lld
# bundled with V8 reads, so the bindings are compiled and linked with V8's own
# Clang there. macOS uses the system Clang and linker.
if [ ${PLATFORM} = "Linux" ]; then
  export CC=${V8EVAL_ROOT}/v8/third_party/llvm-build/Release+Asserts/bin/clang
  export CXX=${V8EVAL_ROOT}/v8/third_party/llvm-build/Release+Asserts/bin/clang++
fi

install_depot_tools() {
  export PATH=${V8EVAL_ROOT}/depot_tools:${PATH}
  if [ -d ${V8EVAL_ROOT}/depot_tools ]; then
    return 0
  fi

  cd ${V8EVAL_ROOT}
  git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git
}

# V8 is built as one static library against the system C++ standard library,
# so the bindings link it with the compiler's default library. The sandbox
# needs V8's own libc++, and pointer compression, the cppgc caged heap and
# Temporal (which needs Rust) are left out so the bindings need no V8 build
# macros or Rust runtime.
V8_GN_ARGS="target_cpu=\"x64\" is_debug=false is_component_build=false \
v8_monolithic=true v8_monolithic_for_shared_library=true \
v8_use_external_startup_data=false use_custom_libcxx=false \
v8_enable_i18n_support=false v8_enable_temporal_support=false \
v8_enable_pointer_compression=false v8_enable_sandbox=false \
cppgc_enable_caged_heap=false treat_warnings_as_errors=false"

install_v8() {
  if [ -f ${V8_OUT}/obj/libv8_monolith.a ]; then
    return 0
  fi

  cd ${V8EVAL_ROOT}
  if [ ! -d ${V8EVAL_ROOT}/v8 ]; then
    fetch --nohooks --no-history v8
  fi
  gclient sync -D --no-history --revision v8@refs/tags/${V8_VERSION}
  cd v8

  GN_ARGS="${V8_GN_ARGS}"
  if [ ${PLATFORM} = "Linux" ]; then
    GN_ARGS="${GN_ARGS} use_sysroot=false"
  fi
  gn gen ${V8_OUT} --args="${GN_ARGS}"
  ninja -C ${V8_OUT} v8_monolith
}

build() {
  install_depot_tools
  install_v8

  cd ${V8EVAL_ROOT}
  mkdir -p build
  cd build
  cmake -DCMAKE_BUILD_TYPE=Release -DV8EVAL_TEST=OFF ..
  make VERBOSE=1
}

docs() {
  cd ${V8EVAL_ROOT}/docs
  rm -rf ./html
  doxygen
}

test() {
  build

  cd ${V8EVAL_ROOT}/build
  cmake -DCMAKE_BUILD_TYPE=Release -DV8EVAL_TEST=ON ..
  make VERBOSE=1
  ./test/v8eval-test
}

# dispatch subcommands
SUBCOMMAND=${1}
case ${SUBCOMMAND} in
  ""     ) build ;;
  "docs" ) docs ;;
  "test" ) test ;;
  *      ) echo "unknown subcommand: ${SUBCOMMAND}"; exit 1 ;;
esac
