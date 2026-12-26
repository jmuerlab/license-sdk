package io.licensesdk;

import java.nio.file.Files;
import java.nio.file.Path;

final class NativeBridge {
    static final int ABI_VERSION = 2;

    static {
        String explicit = System.getProperty("license.jni.lib");
        if (explicit == null || explicit.isBlank()) {
            explicit = System.getenv("LICENSE_JNI_LIB");
        }
        if (explicit != null && !explicit.isBlank()) {
            Path p = Path.of(explicit).toAbsolutePath();
            if (Files.isRegularFile(p)) {
                System.load(p.toString());
            } else {
                System.load(explicit);
            }
        } else {
            System.loadLibrary("license_jni");
        }
    }

    private NativeBridge() {}

    static native int abiVersion();

    static native long appCreate(
            String profile,
            String dataDir,
            boolean disablePersistence,
            String endpointOverride,
            boolean overrideEndpoint,
            String appId,
            String appVersion,
            String environment,
            int deviceModel);

    static native void appDestroy(long app);

    static native String appGetDataDir(long app);

    static native String appGetFingerprint(long app);

    static native boolean appHasSavedCredential(long app);

    static native String appActivate(long app, String cdkey);

    static native String appExportOfflineRequest(long app, String cdkey, int licensedModel);

    static native long appImportCredential(long app, byte[] data);

    static native void appImportTrustPackage(long app, byte[] jsonData);

    static native long appSyncTrustPackage(long app);

    static native long appVerify(long app, byte[] credential);

    static native long appVerifyFile(long app, String path);

    static native long appVerifySaved(long app);

    static native void resultDestroy(long res);

    static native long resultRevalidate(long res);

    static native String resultGetSummaryJson(long res);

    static native boolean resultIsAllowed(long res);

    static native int resultGetStatusAndAction(long res);

    static native boolean resultHasFeature(long res, String featureCode);

    static native String resultGetMetadata(long res, String key);

    static native String resultGetPlatformMetadata(long res, String key);
}
