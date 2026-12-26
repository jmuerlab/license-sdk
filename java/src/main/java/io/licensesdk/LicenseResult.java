package io.licensesdk;

import java.util.Optional;

/**
 * AutoCloseable handle over a verified License SDK decision.
 * All entitlement getters fail closed when {@link #isAllowed()} is false.
 */
public final class LicenseResult implements AutoCloseable {
    private long handle;

    LicenseResult(long handle) {
        this.handle = handle;
    }

    private long ensureOpen() {
        if (handle == 0) {
            throw new LicenseException(LicenseException.ERR_INVALID_HANDLE, "LicenseResult is closed");
        }
        return handle;
    }

    public boolean isAllowed() {
        return NativeBridge.resultIsAllowed(ensureOpen());
    }

    public LicenseStatus status() {
        int packed = NativeBridge.resultGetStatusAndAction(ensureOpen());
        return LicenseStatus.fromCode(packed & 0xFFFF);
    }

    public int actionCode() {
        int packed = NativeBridge.resultGetStatusAndAction(ensureOpen());
        return (packed >>> 16) & 0xFF;
    }

    public boolean hasFeature(String featureCode) {
        return NativeBridge.resultHasFeature(ensureOpen(), featureCode);
    }

    public Optional<String> getMetadata(String key) {
        return Optional.ofNullable(NativeBridge.resultGetMetadata(ensureOpen(), key));
    }

    public String getString(String key, String defaultValue) {
        return getMetadata(key).orElse(defaultValue);
    }

    public long getLong(String key, long defaultValue) {
        Optional<String> v = getMetadata(key);
        if (v.isEmpty() || v.get().isBlank()) {
            return defaultValue;
        }
        try {
            return Long.parseLong(v.get().trim());
        } catch (NumberFormatException ignored) {
            return defaultValue;
        }
    }

    public double getDouble(String key, double defaultValue) {
        Optional<String> v = getMetadata(key);
        if (v.isEmpty() || v.get().isBlank()) {
            return defaultValue;
        }
        try {
            return Double.parseDouble(v.get().trim());
        } catch (NumberFormatException ignored) {
            return defaultValue;
        }
    }

    public boolean getBoolean(String key, boolean defaultValue) {
        Optional<String> v = getMetadata(key);
        if (v.isEmpty() || v.get().isBlank()) {
            return defaultValue;
        }
        String low = v.get().trim().toLowerCase();
        if ("true".equals(low) || "1".equals(low) || "yes".equals(low)) {
            return true;
        }
        if ("false".equals(low) || "0".equals(low) || "no".equals(low)) {
            return false;
        }
        return defaultValue;
    }

    public Optional<String> getPlatformMetadata(String key) {
        return Optional.ofNullable(NativeBridge.resultGetPlatformMetadata(ensureOpen(), key));
    }

    public String getPlatformString(String key, String defaultValue) {
        return getPlatformMetadata(key).orElse(defaultValue);
    }

    public String summaryJson() {
        return NativeBridge.resultGetSummaryJson(ensureOpen());
    }

    public LicenseResult revalidate() {
        return new LicenseResult(NativeBridge.resultRevalidate(ensureOpen()));
    }

    @Override
    public synchronized void close() {
        if (handle != 0) {
            long h = handle;
            handle = 0;
            NativeBridge.resultDestroy(h);
        }
    }
}
