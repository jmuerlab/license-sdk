package io.licensesdk;

import java.nio.charset.StandardCharsets;
import java.nio.file.Path;

/**
 * AutoCloseable License SDK App initialized from a single LCP2 profile string.
 */
public final class LicenseApp implements AutoCloseable {
    private long handle;

    public static final class Options {
        private final String profile;
        private String dataDir;
        private boolean disablePersistence;
        private String endpointOverride;
        private boolean overrideEndpoint;
        private String appId;
        private String appVersion;
        private String environment;
        private int deviceModel;

        public Options(String profile) {
            this.profile = profile;
        }

        public Options dataDir(String dir) {
            this.dataDir = dir;
            return this;
        }

        public Options disablePersistence(boolean disable) {
            this.disablePersistence = disable;
            return this;
        }

        public Options endpointOverride(String endpoint) {
            this.endpointOverride = endpoint == null ? "" : endpoint;
            this.overrideEndpoint = true;
            return this;
        }

        public Options appId(String appId) {
            this.appId = appId;
            return this;
        }

        public Options appVersion(String appVersion) {
            this.appVersion = appVersion;
            return this;
        }

        public Options environment(String environment) {
            this.environment = environment;
            return this;
        }

        public Options deviceModel(int deviceModel) {
            this.deviceModel = deviceModel;
            return this;
        }
    }

    public static int abiVersion() {
        return NativeBridge.abiVersion();
    }

    public LicenseApp(String profile) {
        this(new Options(profile));
    }

    public LicenseApp(Options opts) {
        if (opts == null) {
            throw new LicenseException(LicenseException.ERR_INVALID_ARG, "options required");
        }
        this.handle = NativeBridge.appCreate(
                opts.profile,
                opts.dataDir,
                opts.disablePersistence,
                opts.endpointOverride,
                opts.overrideEndpoint,
                opts.appId,
                opts.appVersion,
                opts.environment,
                opts.deviceModel);
    }

    private long ensureOpen() {
        if (handle == 0) {
            throw new LicenseException(LicenseException.ERR_INVALID_HANDLE, "LicenseApp is closed");
        }
        return handle;
    }

    public String dataDir() {
        return NativeBridge.appGetDataDir(ensureOpen());
    }

    public String deviceFingerprint() {
        return NativeBridge.appGetFingerprint(ensureOpen());
    }

    public boolean hasSavedCredential() {
        return NativeBridge.appHasSavedCredential(ensureOpen());
    }

    public String activate(String cdkey) {
        return NativeBridge.appActivate(ensureOpen(), cdkey);
    }

    public String exportOfflineRequest(String cdkey, int licensedModel) {
        return NativeBridge.appExportOfflineRequest(ensureOpen(), cdkey, licensedModel);
    }

    public LicenseResult importCredential(byte[] data) {
        return new LicenseResult(NativeBridge.appImportCredential(ensureOpen(), data));
    }

    public LicenseResult importCredential(String data) {
        return importCredential(data.getBytes(StandardCharsets.UTF_8));
    }

    public void importTrustPackage(byte[] jsonData) {
        NativeBridge.appImportTrustPackage(ensureOpen(), jsonData);
    }

    public long syncTrustPackage() {
        return NativeBridge.appSyncTrustPackage(ensureOpen());
    }

    public LicenseResult verify(byte[] credential) {
        return new LicenseResult(NativeBridge.appVerify(ensureOpen(), credential));
    }

    public LicenseResult verify(String credential) {
        return verify(credential.getBytes(StandardCharsets.UTF_8));
    }

    public LicenseResult verifyFile(String path) {
        return new LicenseResult(NativeBridge.appVerifyFile(ensureOpen(), path));
    }

    public LicenseResult verifyFile(Path path) {
        return verifyFile(path.toString());
    }

    public LicenseResult verifySaved() {
        return new LicenseResult(NativeBridge.appVerifySaved(ensureOpen()));
    }

    @Override
    public synchronized void close() {
        if (handle != 0) {
            long h = handle;
            handle = 0;
            NativeBridge.appDestroy(h);
        }
    }
}
