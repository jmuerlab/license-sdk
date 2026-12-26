cmake_minimum_required(VERSION 3.16)
project(license_sdk_cpp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(LICENSE_ABI_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../abi/include" CACHE PATH "Path to license.h")
set(LICENSE_ABI_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../native" CACHE PATH "Path to liblicense shared library")

find_library(LICENSE_ABI_LIB
    NAMES license license_x64 license_x86
    PATHS "${LICENSE_ABI_LIB_DIR}"
    NO_DEFAULT_PATH
)

if(NOT LICENSE_ABI_LIB)
    message(FATAL_ERROR "liblicense shared library not found in ${LICENSE_ABI_LIB_DIR}. Run 'make build-abi' first.")
endif()

add_library(license_sdk_cpp INTERFACE)
target_include_directories(license_sdk_cpp INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${LICENSE_ABI_INCLUDE_DIR}"
)
target_link_libraries(license_sdk_cpp INTERFACE "${LICENSE_ABI_LIB}")

add_executable(basic_verify_cpp examples/basic_verify.cpp)
target_link_libraries(basic_verify_cpp PRIVATE license_sdk_cpp)
if(UNIX)
    set_target_properties(basic_verify_cpp PROPERTIES BUILD_RPATH "${LICENSE_ABI_LIB_DIR}")
endif()
