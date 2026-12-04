cmake_minimum_required(VERSION 3.16)

project(v8eval-test)

find_package(GTest REQUIRED)
find_package(Threads REQUIRED)

add_executable(v8eval-test
    v8eval_test.cxx
)

# The system GoogleTest is built with exceptions and RTTI, so the test keeps
# them instead of taking the -fno-exceptions -fno-rtti flags of v8eval.
target_compile_options(v8eval-test PRIVATE -Wall -Werror -std=c++20)

set(v8eval-linklibs
    v8eval
    v8_monolith
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(v8eval-linklibs
        ${v8eval-linklibs}
        atomic
        dl
        rt
    )
endif(CMAKE_SYSTEM_NAME STREQUAL "Linux")

# libv8_monolith.a uses CoreFoundation for the local time zone on macOS.
if(APPLE)
    set(v8eval-linklibs
        ${v8eval-linklibs}
        "-framework CoreFoundation"
    )
endif(APPLE)

target_link_libraries(v8eval-test
    ${v8eval-linklibs}
)
