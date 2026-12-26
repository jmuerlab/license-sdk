"""Python 3 Quickstart Example — License SDK C ABI v2."""

from __future__ import annotations

import json
import sys
from pathlib import Path

from licensesdk import LicenseApp, LicenseError


def main() -> int:
    if len(sys.argv) < 3:
        print(f"Usage: {sys.argv[0]} <profile.lcp2> <license_file>", file=sys.stderr)
        return 2

    profile = Path(sys.argv[1]).read_text(encoding="utf-8").strip()
    license_path = Path(sys.argv[2])

    try:
        with LicenseApp(
            profile,
            disable_persistence=True,
            endpoint_override="",
            app_id="python-example",
            app_version="1.0.0",
        ) as app:
            print("Device Fingerprint:", app.device_fingerprint())
            with app.verify_file(license_path) as res:
                print("Allowed:", res.allowed, "Status:", res.status.name)
                print("Tier:", res.get_str("tier", "standard"))
                print("MaxNodes:", res.get_int("max_nodes", 0))
                if res.delegation:
                    print(
                        "OEM Delegation:",
                        res.delegation.oem_id,
                        "platform_edition=",
                        res.get_platform_str("platform_edition"),
                    )
                print("Summary:\n" + json.dumps(res.summary, indent=2, ensure_ascii=False))
                return 0 if res.allowed else 1
    except LicenseError as exc:
        print(f"License verification failed: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
