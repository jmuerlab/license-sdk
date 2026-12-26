"""High-level Pythonic License SDK wrapper over C ABI v2."""

from __future__ import annotations

import ctypes
import json
import os
from dataclasses import dataclass, field
from typing import Any, Optional

from ._native import (
    LICENSE_ABI_VERSION,
    ErrorCode,
    ExpiredAction,
    NativeAppOptions,
    Status,
    last_error,
    load_library,
    take_c_string,
)


class LicenseError(Exception):
    """Exception raised when a License SDK C ABI call returns a non-zero error code."""

    def __init__(self, code: ErrorCode | int, detail: str = "") -> None:
        try:
            self.code: ErrorCode | int = ErrorCode(code)
        except ValueError:
            self.code = int(code)
        self.detail = detail
        msg = f"LicenseError(code={int(code)})"
        if detail:
            msg = f"{msg}: {detail}"
        super().__init__(msg)


@dataclass
class AppOptions:
    profile: str
    data_dir: Optional[str] = None
    disable_persistence: bool = False
    endpoint_override: Optional[str] = None
    app_id: Optional[str] = None
    app_version: Optional[str] = None
    environment: Optional[str] = None
    device_model: int = 0


@dataclass
class DelegationInfo:
    delegation_id: str = ""
    product_key: str = ""
    oem_id: str = ""
    valid_from: str = ""
    valid_to: str = ""
    perpetual: bool = False
    allowed_features: list[str] = field(default_factory=list)
    allow_oem_custom_features: bool = False
    platform_metadata: dict[str, str] = field(default_factory=dict)
    metadata_quota_caps: dict[str, int] = field(default_factory=dict)
    sub_ca_serial_hex: str = ""

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> "DelegationInfo":
        return cls(
            delegation_id=str(data.get("delegation_id", "")),
            product_key=str(data.get("product_key", "")),
            oem_id=str(data.get("oem_id", "")),
            valid_from=str(data.get("valid_from", "")),
            valid_to=str(data.get("valid_to", "")),
            perpetual=bool(data.get("perpetual", False)),
            allowed_features=list(data.get("allowed_features") or []),
            allow_oem_custom_features=bool(data.get("allow_oem_custom_features", False)),
            platform_metadata=dict(data.get("platform_metadata") or {}),
            metadata_quota_caps={k: int(v) for k, v in (data.get("metadata_quota_caps") or {}).items()},
            sub_ca_serial_hex=str(data.get("sub_ca_serial_hex", "")),
        )


def _opt_bytes(val: Optional[str]) -> Optional[bytes]:
    if not val:
        return None
    return val.encode("utf-8")


class LicenseResult:
    """Context-managed handle over a verified license decision.

    All entitlement accessors fail closed when ``allowed`` is False.
    """

    def __init__(self, lib: ctypes.CDLL, handle: int) -> None:
        self._lib = lib
        self._handle = int(handle)
        self._summary_cache: Optional[dict[str, Any]] = None

    def __enter__(self) -> "LicenseResult":
        return self

    def __exit__(self, exc_type, exc_val, exc_tb) -> None:
        self.close()

    def __del__(self) -> None:
        try:
            self.close()
        except Exception:
            pass

    def close(self) -> None:
        if self._handle:
            handle = self._handle
            self._handle = 0
            self._lib.license_result_destroy(handle)

    def _ensure_open(self) -> int:
        if not self._handle:
            raise LicenseError(ErrorCode.INVALID_HANDLE, "LicenseResult handle is closed")
        return self._handle

    def _check(self, rc: int, op: str) -> None:
        if rc != ErrorCode.OK:
            raise LicenseError(rc, last_error(self._lib, self._handle) or f"{op} failed")

    @property
    def allowed(self) -> bool:
        h = self._ensure_open()
        out = ctypes.c_int32(0)
        self._check(self._lib.license_result_is_allowed(h, ctypes.byref(out)), "is_allowed")
        return out.value != 0

    @property
    def status(self) -> Status:
        h = self._ensure_open()
        st = ctypes.c_uint16(0)
        act = ctypes.c_uint8(0)
        self._check(self._lib.license_result_get_status(h, ctypes.byref(st), ctypes.byref(act)), "get_status")
        return Status(st.value)

    @property
    def action(self) -> ExpiredAction:
        h = self._ensure_open()
        st = ctypes.c_uint16(0)
        act = ctypes.c_uint8(0)
        self._check(self._lib.license_result_get_status(h, ctypes.byref(st), ctypes.byref(act)), "get_status")
        return ExpiredAction(act.value)

    def summary_json(self) -> str:
        h = self._ensure_open()
        out = ctypes.c_void_p(0)
        self._check(self._lib.license_result_get_summary_json(h, ctypes.byref(out)), "get_summary_json")
        return take_c_string(self._lib, out)

    @property
    def summary(self) -> dict[str, Any]:
        if self._summary_cache is None:
            self._summary_cache = json.loads(self.summary_json())
        return self._summary_cache

    @property
    def perpetual(self) -> bool:
        return bool(self.summary.get("perpetual", False))

    @property
    def license_id(self) -> str:
        return str(self.summary.get("license_id", ""))

    @property
    def features(self) -> list[str]:
        return list(self.summary.get("features") or [])

    @property
    def delegation(self) -> Optional[DelegationInfo]:
        raw = self.summary.get("delegation")
        if not raw:
            return None
        return DelegationInfo.from_dict(raw)

    def has_feature(self, code: str) -> bool:
        h = self._ensure_open()
        out = ctypes.c_int32(0)
        self._check(
            self._lib.license_result_has_feature(h, code.encode("utf-8"), ctypes.byref(out)),
            "has_feature",
        )
        return out.value != 0

    def get_metadata(self, key: str) -> Optional[str]:
        h = self._ensure_open()
        out = ctypes.c_void_p(0)
        rc = self._lib.license_result_get_metadata(h, key.encode("utf-8"), ctypes.byref(out))
        if rc == ErrorCode.NOT_FOUND:
            return None
        self._check(rc, "get_metadata")
        return take_c_string(self._lib, out)

    def get_str(self, key: str, default: str = "") -> str:
        val = self.get_metadata(key)
        return default if val is None else val

    def get_int(self, key: str, default: int = 0) -> int:
        val = self.get_metadata(key)
        if val is None or val == "":
            return default
        try:
            return int(val)
        except ValueError:
            return default

    def get_float(self, key: str, default: float = 0.0) -> float:
        val = self.get_metadata(key)
        if val is None or val == "":
            return default
        try:
            return float(val)
        except ValueError:
            return default

    def get_bool(self, key: str, default: bool = False) -> bool:
        val = self.get_metadata(key)
        if val is None or val == "":
            return default
        low = val.strip().lower()
        if low in ("true", "1", "yes"):
            return True
        if low in ("false", "0", "no"):
            return False
        return default

    def get_platform_metadata(self, key: str) -> Optional[str]:
        h = self._ensure_open()
        out = ctypes.c_void_p(0)
        rc = self._lib.license_result_get_platform_metadata(h, key.encode("utf-8"), ctypes.byref(out))
        if rc == ErrorCode.NOT_FOUND:
            return None
        self._check(rc, "get_platform_metadata")
        return take_c_string(self._lib, out)

    def get_platform_str(self, key: str, default: str = "") -> str:
        val = self.get_platform_metadata(key)
        return default if val is None else val

    def revalidate(self) -> "LicenseResult":
        h = self._ensure_open()
        out_handle = ctypes.c_uint64(0)
        rc = self._lib.license_result_revalidate(h, ctypes.byref(out_handle))
        if rc != ErrorCode.OK:
            if out_handle.value:
                self._lib.license_result_destroy(out_handle.value)
            self._check(rc, "revalidate")
        return LicenseResult(self._lib, int(out_handle.value))


class LicenseApp:
    """Context-managed License SDK App initialized from a single LCP2 profile string."""

    def __init__(
        self,
        profile: str | AppOptions,
        *,
        data_dir: Optional[str] = None,
        disable_persistence: bool = False,
        endpoint_override: Optional[str] = None,
        app_id: Optional[str] = None,
        app_version: Optional[str] = None,
        environment: Optional[str] = None,
        device_model: int = 0,
        lib_path: Optional[str | os.PathLike[str]] = None,
    ) -> None:
        self._lib = load_library(lib_path)
        self._handle = 0

        if isinstance(profile, AppOptions):
            opts = profile
        else:
            opts = AppOptions(
                profile=profile,
                data_dir=data_dir,
                disable_persistence=disable_persistence,
                endpoint_override=endpoint_override,
                app_id=app_id,
                app_version=app_version,
                environment=environment,
                device_model=device_model,
            )

        raw = NativeAppOptions()
        raw.abi_version = LICENSE_ABI_VERSION
        raw.struct_size = ctypes.sizeof(NativeAppOptions)
        raw.profile = _opt_bytes(opts.profile)
        raw.data_dir = _opt_bytes(opts.data_dir)
        raw.disable_persistence = 1 if opts.disable_persistence else 0
        if opts.endpoint_override is not None:
            raw.override_endpoint = 1
            raw.endpoint_override = opts.endpoint_override.encode("utf-8")
        else:
            raw.override_endpoint = 0
            raw.endpoint_override = None
        raw.app_id = _opt_bytes(opts.app_id)
        raw.app_version = _opt_bytes(opts.app_version)
        raw.environment = _opt_bytes(opts.environment)
        raw.device_model = int(opts.device_model)

        out_handle = ctypes.c_uint64(0)
        rc = self._lib.license_app_create(ctypes.byref(raw), ctypes.byref(out_handle))
        if rc != ErrorCode.OK:
            raise LicenseError(rc, last_error(self._lib, 0))
        self._handle = int(out_handle.value)

    def __enter__(self) -> "LicenseApp":
        return self

    def __exit__(self, exc_type, exc_val, exc_tb) -> None:
        self.close()

    def __del__(self) -> None:
        try:
            self.close()
        except Exception:
            pass

    def close(self) -> None:
        if self._handle:
            handle = self._handle
            self._handle = 0
            self._lib.license_app_destroy(handle)

    def _ensure_open(self) -> int:
        if not self._handle:
            raise LicenseError(ErrorCode.INVALID_HANDLE, "LicenseApp handle is closed")
        return self._handle

    def _check(self, rc: int, op: str) -> None:
        if rc != ErrorCode.OK:
            raise LicenseError(rc, last_error(self._lib, self._handle) or f"{op} failed")

    @staticmethod
    def abi_version(lib_path: Optional[str | os.PathLike[str]] = None) -> int:
        return int(load_library(lib_path).license_abi_version())

    @property
    def data_dir(self) -> str:
        h = self._ensure_open()
        out = ctypes.c_void_p(0)
        self._check(self._lib.license_app_get_data_dir(h, ctypes.byref(out)), "get_data_dir")
        return take_c_string(self._lib, out)

    def device_fingerprint(self) -> str:
        h = self._ensure_open()
        out = ctypes.c_void_p(0)
        self._check(self._lib.license_app_get_fingerprint(h, ctypes.byref(out)), "get_fingerprint")
        return take_c_string(self._lib, out)

    def has_saved_credential(self) -> bool:
        h = self._ensure_open()
        out = ctypes.c_int32(0)
        self._check(self._lib.license_app_has_saved_credential(h, ctypes.byref(out)), "has_saved_credential")
        return out.value != 0

    def activate(self, cdkey: str) -> str:
        h = self._ensure_open()
        out = ctypes.c_void_p(0)
        self._check(self._lib.license_app_activate(h, cdkey.encode("utf-8"), ctypes.byref(out)), "activate")
        return take_c_string(self._lib, out)

    def export_offline_request(self, cdkey: str = "", licensed_model: int = 0) -> str:
        h = self._ensure_open()
        out = ctypes.c_void_p(0)
        self._check(
            self._lib.license_app_export_offline_request(
                h, _opt_bytes(cdkey), int(licensed_model), ctypes.byref(out)
            ),
            "export_offline_request",
        )
        return take_c_string(self._lib, out)

    def import_credential(self, data: str | bytes) -> LicenseResult:
        h = self._ensure_open()
        raw = data.encode("utf-8") if isinstance(data, str) else data
        buf = ctypes.create_string_buffer(raw, len(raw))
        out_res = ctypes.c_uint64(0)
        rc = self._lib.license_app_import_credential(h, buf, len(raw), ctypes.byref(out_res))
        if rc != ErrorCode.OK:
            if out_res.value:
                self._lib.license_result_destroy(out_res.value)
            self._check(rc, "import_credential")
        return LicenseResult(self._lib, int(out_res.value))

    def import_trust_package(self, json_data: str | bytes) -> None:
        h = self._ensure_open()
        raw = json_data.encode("utf-8") if isinstance(json_data, str) else json_data
        buf = ctypes.create_string_buffer(raw, len(raw))
        self._check(self._lib.license_app_import_trust_package(h, buf, len(raw)), "import_trust_package")

    def sync_trust_package(self) -> int:
        h = self._ensure_open()
        ver = ctypes.c_uint64(0)
        self._check(self._lib.license_app_sync_trust_package(h, ctypes.byref(ver)), "sync_trust_package")
        return int(ver.value)

    def verify(self, credential: str | bytes) -> LicenseResult:
        h = self._ensure_open()
        raw = credential.encode("utf-8") if isinstance(credential, str) else credential
        buf = ctypes.create_string_buffer(raw, len(raw))
        out_res = ctypes.c_uint64(0)
        rc = self._lib.license_app_verify(h, buf, len(raw), ctypes.byref(out_res))
        if rc != ErrorCode.OK:
            if out_res.value:
                self._lib.license_result_destroy(out_res.value)
            self._check(rc, "verify")
        return LicenseResult(self._lib, int(out_res.value))

    def verify_file(self, path: str | os.PathLike[str]) -> LicenseResult:
        h = self._ensure_open()
        out_res = ctypes.c_uint64(0)
        rc = self._lib.license_app_verify_file(h, str(path).encode("utf-8"), ctypes.byref(out_res))
        if rc != ErrorCode.OK:
            if out_res.value:
                self._lib.license_result_destroy(out_res.value)
            self._check(rc, "verify_file")
        return LicenseResult(self._lib, int(out_res.value))

    def verify_saved(self) -> LicenseResult:
        h = self._ensure_open()
        out_res = ctypes.c_uint64(0)
        rc = self._lib.license_app_verify_saved(h, ctypes.byref(out_res))
        if rc != ErrorCode.OK:
            if out_res.value:
                self._lib.license_result_destroy(out_res.value)
            self._check(rc, "verify_saved")
        return LicenseResult(self._lib, int(out_res.value))
