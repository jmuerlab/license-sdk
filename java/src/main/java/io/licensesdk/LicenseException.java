package io.licensesdk;

/**
 * Unchecked exception thrown when the native License SDK C ABI v2 returns a non-zero error code.
 */
public class LicenseException extends RuntimeException {
    public static final int OK = 0;
    public static final int ERR_INVALID_ARG = -1;
    public static final int ERR_INVALID_HANDLE = -2;
    public static final int ERR_ABI_MISMATCH = -3;
    public static final int ERR_INVALID_PROFILE = -10;
    public static final int ERR_NO_CREDENTIAL = -11;
    public static final int ERR_INVALID_CREDENTIAL = -12;
    public static final int ERR_INVALID_SIGNATURE = -13;
    public static final int ERR_EXPIRED = -14;
    public static final int ERR_REVOKED = -15;
    public static final int ERR_POLICY_DENIED = -16;
    public static final int ERR_FINGERPRINT = -17;
    public static final int ERR_INVALID_CDKEY = -18;
    public static final int ERR_NETWORK = -20;
    public static final int ERR_PERSIST = -21;
    public static final int ERR_NOT_FOUND = -40;
    public static final int ERR_INTERNAL = -99;

    private final int errorCode;

    public LicenseException(int errorCode, String message) {
        super("LicenseException(code=" + errorCode + "): " + (message == null ? "" : message));
        this.errorCode = errorCode;
    }

    public int getErrorCode() {
        return errorCode;
    }
}
