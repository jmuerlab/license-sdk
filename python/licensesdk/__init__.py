"""Zero-dependency Python 3 bindings for License SDK (C ABI v2)."""

from ._native import (
    LICENSE_ABI_VERSION,
    ActivationMode,
    CredentialFormat,
    ErrorCode,
    ExpiredAction,
    Status,
)
from .app import (
    AppOptions,
    DelegationInfo,
    LicenseApp,
    LicenseError,
    LicenseResult,
)

__all__ = [
    "LICENSE_ABI_VERSION",
    "ActivationMode",
    "CredentialFormat",
    "ErrorCode",
    "ExpiredAction",
    "Status",
    "AppOptions",
    "DelegationInfo",
    "LicenseApp",
    "LicenseError",
    "LicenseResult",
]
