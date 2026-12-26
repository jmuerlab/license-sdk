"""Python 3 E2E Verification Suite for License SDK C ABI v2."""

from __future__ import annotations

import os
from pathlib import Path

from licensesdk import (
    LICENSE_ABI_VERSION,
    ErrorCode,
    LicenseApp,
    LicenseError,
    Status,
)


def main() -> None:
    e2e_dir = Path(os.environ["LICENSE_E2E_DIR"])
    profile = (e2e_dir / "profile.lcp2").read_text(encoding="utf-8").strip()
    compact = (e2e_dir / "license_compact.cred").read_text(encoding="utf-8").strip()
    cdkey = (e2e_dir / "cdkey.txt").read_text(encoding="utf-8").strip()

    assert LicenseApp.abi_version() == LICENSE_ABI_VERSION

    # 1. Invalid profile fails cleanly
    try:
        LicenseApp("INVALID")
        raise AssertionError("expected LicenseError for invalid profile")
    except LicenseError as exc:
        assert exc.code == ErrorCode.INVALID_PROFILE

    with LicenseApp(
        profile,
        data_dir=str(e2e_dir / "py_data"),
        endpoint_override="",
        app_id="py-e2e",
        app_version="2.0.0",
        environment="test",
        device_model=101,
    ) as app:
        assert "py_data" in app.data_dir
        fp = app.device_fingerprint()
        assert len(fp) == 64
        assert not app.has_saved_credential()

        # 2. Export LCQ2 offline request
        lcq2 = app.export_offline_request(cdkey, licensed_model=101)
        assert lcq2.startswith("LCQ2.")

        # 3. Verify Compact Base62 credential + typed metadata + revalidate
        with app.verify(compact) as res:
            assert res.allowed
            assert res.status == Status.ALLOWED
            assert res.license_id == "lic_compact_001"
            assert res.has_feature("modbus")
            assert not res.has_feature("missing")
            assert res.get_str("tier") == "enterprise"
            assert res.get_int("max_nodes") == 128
            assert abs(res.get_float("ratio") - 0.85) < 1e-6
            assert res.get_bool("beta") is True
            assert res.delegation is None

            with res.revalidate() as res2:
                assert res2.allowed

        # 4. Import + VerifySaved
        with app.import_credential(compact) as imp:
            assert imp.allowed
        assert app.has_saved_credential()
        with app.verify_saved() as saved:
            assert saved.allowed

        # 5. Verify 3-tier direct X.509 PEM
        with app.verify_file(e2e_dir / "license_direct.pem") as direct:
            assert direct.allowed
            assert direct.license_id == "lic_x509_direct_001"

        # 6. Verify 4-tier OEM Sub-CA delegated X.509 PEM
        with app.verify_file(e2e_dir / "license_oem.pem") as oem:
            assert oem.allowed
            assert oem.perpetual
            assert oem.has_feature("core")
            assert oem.has_feature("modbus")
            assert oem.has_feature("oem:cnc_5axis")
            assert not oem.has_feature("opcua")
            assert oem.get_platform_str("platform_edition") == "oem_pro"
            assert oem.get_str("machine_sn") == "CNC-2026-001"
            assert oem.delegation is not None
            assert oem.delegation.oem_id == "vendor-acme"
            assert oem.delegation.perpetual is True

        # 7. Tampered credential rejected
        tampered = (e2e_dir / "license_tampered.cred").read_text(encoding="utf-8").strip()
        try:
            app.verify(tampered)
            raise AssertionError("expected tampered credential to fail")
        except LicenseError:
            pass

        # 8. Hot TrustPackage v2 CRL revokes compact credential
        app.import_trust_package((e2e_dir / "trust_revoked.json").read_bytes())
        try:
            app.verify(compact)
            raise AssertionError("expected revoked credential to fail")
        except LicenseError as exc:
            assert exc.code == ErrorCode.REVOKED

    print("[Python 3 E2E] ALL 8 CHECKS PASSED")


if __name__ == "__main__":
    main()
