cmake_minimum_required(VERSION 3.16)

project(v8eval)

option(V8EVAL_TEST "Build tests" OFF)

if(COMMAND cmake_policy)
    cmake_policy(SET CMP0015 NEW)
endif(COMMAND cmake_policy)

include_directories(
    v8
    v8/include
    src
)

link_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/v8/out.gn/x64.release/obj
)

add_library(v8eval STATIC
    src/v8eval.cxx
)

add_library(v8eval_go STATIC
    src/v8eval_go.cxx
)

add_library(v8eval_python STATIC
    src/v8eval_python.cxx
)

add_library(v8eval_ruby STATIC
    src/v8eval_ruby.cxx
)

set(v8eval-cflags
    -Wall
    -Werror
    -Wno-missing-field-initializers
    -Wno-unused-parameter
    -Wshorten-64-to-32
    -fPIC
    -fno-exceptions
    -fno-rtti
    -fno-strict-aliasing
    -fno-threadsafe-statics
    -fvisibility=hidden
    -fvisibility-inlines-hidden
    -gdwarf-2
    -std=c++20
)

if(APPLE)
    set(v8eval-cflags
        ${v8eval-cflags}
        -stdlib=libc++
    )
endif(APPLE)

# libv8_monolith.a holds CREL relocations on Linux, which only lld reads.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fuse-ld=lld")
endif(CMAKE_SYSTEM_NAME STREQUAL "Linux")

string(REPLACE ";" " " v8eval-cflags "${v8eval-cflags}")

set_target_properties(v8eval PROPERTIES
    COMPILE_FLAGS "${v8eval-cflags}"
)

set_target_properties(v8eval_go PROPERTIES
    COMPILE_FLAGS "${v8eval-cflags}"
)

set_target_properties(v8eval_python PROPERTIES
    COMPILE_FLAGS "${v8eval-cflags}"
)

set_target_properties(v8eval_ruby PROPERTIES
    COMPILE_FLAGS "${v8eval-cflags}"
)

if(V8EVAL_TEST)
    add_subdirectory(test)
endif(V8EVAL_TEST)
