package io.licensesdk;

/**
 * Authorization evaluation status codes matching include/license.h (license_status_t).
 */
public enum LicenseStatus {
    ALLOWED(1),
    ALLOWED_WITH_LIMIT(2),
    ONLINE_REQUIRED(3),
    GRACE_PERIOD(4),
    READ_ONLY(5),
    FEATURE_DEGRADED(6),
    NOT_YET_VALID(7),
    EXPIRED(8),
    REVOKED(9),
    SUSPENDED(10),
    ENVIRONMENT_MISMATCH(11),
    FEATURE_NOT_LICENSED(12),
    INVALID_CREDENTIAL(13),
    INVALID_SIGNATURE(14),
    CLOCK_INVALID(15),
    DENIED(16),
    UNKNOWN(0);

    private final int code;

    LicenseStatus(int code) {
        this.code = code;
    }

    public int getCode() {
        return code;
    }

    public static LicenseStatus fromCode(int code) {
        for (LicenseStatus s : values()) {
            if (s.code == code) {
                return s;
            }
        }
        return UNKNOWN;
    }
}
