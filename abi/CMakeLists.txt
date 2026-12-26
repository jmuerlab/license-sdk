cmake_minimum_required(VERSION 3.16)
project(license_sdk_c C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(LICENSE_ABI_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include" CACHE PATH "Path to license.h")
set(LICENSE_ABI_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../native" CACHE PATH "Path to liblicense shared library")

find_library(LICENSE_ABI_LIB
    NAMES license license_x64 license_x86
    PATHS "${LICENSE_ABI_LIB_DIR}"
    NO_DEFAULT_PATH
)

if(NOT LICENSE_ABI_LIB)
    message(FATAL_ERROR "liblicense shared library not found in ${LICENSE_ABI_LIB_DIR}. Run 'make build-abi' first.")
endif()

add_executable(basic_verify_c examples/basic_verify.c)
target_include_directories(basic_verify_c PRIVATE "${LICENSE_ABI_INCLUDE_DIR}")
target_link_libraries(basic_verify_c PRIVATE "${LICENSE_ABI_LIB}")

if(UNIX AND NOT APPLE)
    set_target_properties(basic_verify_c PROPERTIES BUILD_RPATH "${LICENSE_ABI_LIB_DIR}")
elseif(APPLE)
    set_target_properties(basic_verify_c PROPERTIES BUILD_RPATH "${LICENSE_ABI_LIB_DIR}")
endif()
