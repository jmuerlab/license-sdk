# Changelog

All notable changes to the **JmuerLab License SDK** public multi-language bindings and C ABI v2 runtime will be documented in this file.

## [2.0.0] - 2026-12-26

### Added
- **C ABI v2 (`abi/include/license.h`)**: Frozen 24-symbol C99 ABI with `abi_version` + `struct_size` forward-compatible option struct, thread-safe opaque `uint64_t` handles, panic isolation, and Fail-Closed JSON summary diagnostics.
- **C++17 Binding (`cpp/`)**: Header-only RAII wrapper (`license_sdk.hpp`) with CMake support and zero external dependencies.
- **Python 3 Binding (`python/`)**: Zero-dependency `ctypes` package (`licensesdk`) for Python 3.9+ with full context-manager lifecycle and typed metadata accessors.
- **Java 11+ Binding (`java/`)**: Zero external JAR dependency JNI wrapper (`io.licensesdk` + C99 `license_jni.c`) compatible with Java 11 / 17 / 21 LTS.
- **Go 0-CGO Binding (`go/`)**: Pure-Go dynamic library client (`github.com/jmuerlab/license-sdk/go`) powered by `purego`, enabling `CGO_ENABLED=0` cross-compilation without any C toolchain.
- **Four-Tier OEM Sub-CA Support**: Single-bundle `[Leaf, OEM Sub-CA]` verification, automatic platform feature inheritance, quota/feature narrowing, and `PlatformString` inspection across all 5 languages.
- **Prebuilt Cross-Platform Releases**: Automated Linux amd64 (`.so`) and Windows x64/x86 (`.dll` + MSVC `.lib`/`.def`) builds with `SHA256SUMS.txt`.
