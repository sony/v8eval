#!/bin/sh

V8EVAL_ROOT=`cd $(dirname ${0})/.. && pwd`

V8EVAL_INCLUDE_PATH="-I${V8EVAL_ROOT}/v8/include"

V8_OUT=${V8EVAL_ROOT}/v8/out.gn/x64.release/obj
V8EVAL_LIBRARY_PATH="-L${V8EVAL_ROOT}/build -L${V8_OUT}"

V8EVAL_LIBRARIES="-lv8eval_go -lv8eval -lv8_monolith"
if [ `uname` = "Linux" ] ; then
  V8EVAL_LIBRARIES="${V8EVAL_LIBRARIES} -latomic -ldl -lpthread -lrt -fuse-ld=lld"
  # cgo rejects -fuse-ld=lld in #cgo LDFLAGS unless it is explicitly allowed.
  export CGO_LDFLAGS_ALLOW='-fuse-ld=lld'
fi
# libv8_monolith.a uses CoreFoundation for the local time zone on macOS.
if [ `uname` = "Darwin" ] ; then
  V8EVAL_LIBRARIES="${V8EVAL_LIBRARIES} -framework CoreFoundation"
fi

V8EVAL_CFLAGS="-std=c++20"

if [ `uname` = "Linux" ] ; then
  export CC=${V8EVAL_ROOT}/v8/third_party/llvm-build/Release+Asserts/bin/clang
  export CXX=${V8EVAL_ROOT}/v8/third_party/llvm-build/Release+Asserts/bin/clang++
fi

CGO_FLAGS="// #cgo CXXFLAGS: ${V8EVAL_CFLAGS} ${V8EVAL_INCLUDE_PATH}\n// #cgo LDFLAGS: ${V8EVAL_LIBRARY_PATH} ${V8EVAL_LIBRARIES}"

build() {
  ${V8EVAL_ROOT}/build.sh

  cd ${V8EVAL_ROOT}/go/v8eval
  cp ${V8EVAL_ROOT}/src/v8eval.h .
  cp ${V8EVAL_ROOT}/src/v8eval_go.h .
  swig -c++ -go -intgosize 64 -cgo -outdir . -o ./v8eval_wrap.cxx v8eval.i
  perl -i -l -p -e "print \"${CGO_FLAGS}\" if(/^import \"C\"$/);" ./v8eval.go
  go build -x .
}

install() {
  build

  cd ${V8EVAL_ROOT}/go/v8eval
  go install -x .
}

test() {
  build
  go get github.com/stretchr/testify@v1.6.1

  cd ${V8EVAL_ROOT}/go/v8eval
  go test
}

# dispatch subcommand
SUBCOMMAND=${1};
case ${SUBCOMMAND} in
  ""        ) build ;;
  "go"      ) shift; go "${@}" ;;
  "install" ) install ;;
  "test"    ) test ;;
  *         ) echo "unknown subcommand: ${SUBCOMMAND}"; exit 1 ;;
esac
