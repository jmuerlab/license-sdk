"""Low-level ctypes bindings matching `include/license.h` (C ABI v2, 24 symbols)."""

from __future__ import annotations

import ctypes
import ctypes.util
import os
import platform
import struct
from enum import IntEnum
from pathlib import Path
from typing import Optional

LICENSE_ABI_VERSION = 2


class ErrorCode(IntEnum):
    OK = 0
    INVALID_ARG = -1
    INVALID_HANDLE = -2
    ABI_MISMATCH = -3

    INVALID_PROFILE = -10
    NO_CREDENTIAL = -11
    INVALID_CREDENTIAL = -12
    INVALID_SIGNATURE = -13
    EXPIRED = -14
    REVOKED = -15
    POLICY_DENIED = -16
    FINGERPRINT = -17
    INVALID_CDKEY = -18

    NETWORK = -20
    PERSIST = -21

    NOT_FOUND = -40
    INTERNAL = -99


class ActivationMode(IntEnum):
    ONLINE = 1
    OFFLINE = 2


class CredentialFormat(IntEnum):
    COMPACT = 1
    X509 = 2


class Status(IntEnum):
    ALLOWED = 1
    ALLOWED_WITH_LIMIT = 2
    ONLINE_REQUIRED = 3
    GRACE_PERIOD = 4
    READ_ONLY = 5
    FEATURE_DEGRADED = 6
    NOT_YET_VALID = 7
    EXPIRED = 8
    REVOKED = 9
    SUSPENDED = 10
    ENVIRONMENT_MISMATCH = 11
    FEATURE_NOT_LICENSED = 12
    INVALID_CREDENTIAL = 13
    INVALID_SIGNATURE = 14
    CLOCK_INVALID = 15
    DENIED = 16


class ExpiredAction(IntEnum):
    DENY_START = 1
    FORCE_EXIT = 2
    READ_ONLY = 3
    FEATURE_DEGRADED = 4
    ONLINE_REQUIRED = 5
    GRACE_PERIOD = 6


class NativeAppOptions(ctypes.Structure):
    _fields_ = [
        ("abi_version", ctypes.c_uint32),
        ("struct_size", ctypes.c_uint32),
        ("profile", ctypes.c_char_p),
        ("data_dir", ctypes.c_char_p),
        ("disable_persistence", ctypes.c_int32),
        ("endpoint_override", ctypes.c_char_p),
        ("override_endpoint", ctypes.c_int32),
        ("app_id", ctypes.c_char_p),
        ("app_version", ctypes.c_char_p),
        ("environment", ctypes.c_char_p),
        ("device_model", ctypes.c_int32),
    ]


def _candidate_library_names() -> list[str]:
    system = platform.system().lower()
    if system == "darwin":
        return ["liblicense.dylib"]
    if system == "windows":
        if struct.calcsize("P") == 8:
            return ["license_x64.dll", "license.dll"]
        return ["license_x86.dll", "license.dll"]
    return ["liblicense.so"]


def resolve_library_path(explicit_path: Optional[str | os.PathLike[str]] = None) -> str:
    if explicit_path:
        p = Path(explicit_path)
        return str(p.resolve()) if p.exists() else str(explicit_path)

    env_path = os.environ.get("LICENSE_SDK_LIB")
    if env_path:
        return env_path

    names = _candidate_library_names()
    pkg_dir = Path(__file__).resolve().parent
    search_dirs = [
        pkg_dir,
        pkg_dir / "lib",
        Path.cwd(),
        Path.cwd() / "native",
        Path.cwd() / "dist",
    ]
    if len(pkg_dir.parents) >= 2:
        search_dirs.append(pkg_dir.parents[1] / "native")
    if len(pkg_dir.parents) >= 3:
        search_dirs.append(pkg_dir.parents[2] / "dist")

    for directory in search_dirs:
        for name in names:
            cand = directory / name
            if cand.is_file():
                return str(cand)

    found = ctypes.util.find_library("license")
    if found:
        return found
    return names[0]


_LIB_CACHE: dict[str, ctypes.CDLL] = {}


def _configure_prototypes(lib: ctypes.CDLL) -> None:
    u64 = ctypes.c_uint64
    u32 = ctypes.c_uint32
    u16 = ctypes.c_uint16
    u8 = ctypes.c_uint8
    i32 = ctypes.c_int32
    c_void_p = ctypes.c_void_p
    c_char_p = ctypes.c_char_p

    # A. Version, Memory & Diagnostics
    lib.license_abi_version.argtypes = []
    lib.license_abi_version.restype = u32

    lib.license_free.argtypes = [c_void_p]
    lib.license_free.restype = None

    lib.license_last_error.argtypes = [u64]
    lib.license_last_error.restype = c_void_p

    # B. App Lifecycle & Device Identity
    lib.license_app_create.argtypes = [ctypes.POINTER(NativeAppOptions), ctypes.POINTER(u64)]
    lib.license_app_create.restype = i32

    lib.license_app_destroy.argtypes = [u64]
    lib.license_app_destroy.restype = i32

    lib.license_app_get_data_dir.argtypes = [u64, ctypes.POINTER(c_void_p)]
    lib.license_app_get_data_dir.restype = i32

    lib.license_app_get_fingerprint.argtypes = [u64, ctypes.POINTER(c_void_p)]
    lib.license_app_get_fingerprint.restype = i32

    lib.license_app_has_saved_credential.argtypes = [u64, ctypes.POINTER(i32)]
    lib.license_app_has_saved_credential.restype = i32

    # C. Online Activation, Offline Request, Credential Import & TrustPackage
    lib.license_app_activate.argtypes = [u64, c_char_p, ctypes.POINTER(c_void_p)]
    lib.license_app_activate.restype = i32

    lib.license_app_export_offline_request.argtypes = [u64, c_char_p, i32, ctypes.POINTER(c_void_p)]
    lib.license_app_export_offline_request.restype = i32

    lib.license_app_import_credential.argtypes = [u64, c_void_p, u32, ctypes.POINTER(u64)]
    lib.license_app_import_credential.restype = i32

    lib.license_app_import_trust_package.argtypes = [u64, c_void_p, u32]
    lib.license_app_import_trust_package.restype = i32

    lib.license_app_sync_trust_package.argtypes = [u64, ctypes.POINTER(u64)]
    lib.license_app_sync_trust_package.restype = i32

    # D. Verification
    lib.license_app_verify.argtypes = [u64, c_void_p, u32, ctypes.POINTER(u64)]
    lib.license_app_verify.restype = i32

    lib.license_app_verify_file.argtypes = [u64, c_char_p, ctypes.POINTER(u64)]
    lib.license_app_verify_file.restype = i32

    lib.license_app_verify_saved.argtypes = [u64, ctypes.POINTER(u64)]
    lib.license_app_verify_saved.restype = i32

    # E. Result Inspection & Fail-Closed Accessors
    lib.license_result_destroy.argtypes = [u64]
    lib.license_result_destroy.restype = i32

    lib.license_result_revalidate.argtypes = [u64, ctypes.POINTER(u64)]
    lib.license_result_revalidate.restype = i32

    lib.license_result_get_summary_json.argtypes = [u64, ctypes.POINTER(c_void_p)]
    lib.license_result_get_summary_json.restype = i32

    lib.license_result_is_allowed.argtypes = [u64, ctypes.POINTER(i32)]
    lib.license_result_is_allowed.restype = i32

    lib.license_result_get_status.argtypes = [u64, ctypes.POINTER(u16), ctypes.POINTER(u8)]
    lib.license_result_get_status.restype = i32

    lib.license_result_has_feature.argtypes = [u64, c_char_p, ctypes.POINTER(i32)]
    lib.license_result_has_feature.restype = i32

    lib.license_result_get_metadata.argtypes = [u64, c_char_p, ctypes.POINTER(c_void_p)]
    lib.license_result_get_metadata.restype = i32

    lib.license_result_get_platform_metadata.argtypes = [u64, c_char_p, ctypes.POINTER(c_void_p)]
    lib.license_result_get_platform_metadata.restype = i32


def load_library(explicit_path: Optional[str | os.PathLike[str]] = None) -> ctypes.CDLL:
    resolved = resolve_library_path(explicit_path)
    cached = _LIB_CACHE.get(resolved)
    if cached is not None:
        return cached
    lib = ctypes.CDLL(resolved)
    _configure_prototypes(lib)
    _LIB_CACHE[resolved] = lib
    return lib


def take_c_string(lib: ctypes.CDLL, ptr: int | ctypes.c_void_p | None) -> str:
    raw = ptr.value if isinstance(ptr, ctypes.c_void_p) else ptr
    if not raw:
        return ""
    try:
        return ctypes.string_at(raw).decode("utf-8", errors="replace")
    finally:
        lib.license_free(raw)


def last_error(lib: ctypes.CDLL, handle: int = 0) -> str:
    return take_c_string(lib, lib.license_last_error(handle))
