package io.licensesdk;

import java.nio.file.Files;
import java.nio.file.Path;

/**
 * Self-contained Java E2E test suite (zero external test framework jars required).
 */
public final class LicenseSdkE2ETest {
    private static void check(boolean cond, String msg) {
        if (!cond) {
            throw new AssertionError("FAILED: " + msg);
        }
    }

    public static void main(String[] args) throws Exception {
        String envDir = System.getenv("LICENSE_E2E_DIR");
        check(envDir != null && !envDir.isBlank(), "LICENSE_E2E_DIR must be set");
        Path dir = Path.of(envDir);

        check(LicenseApp.abiVersion() == 2, "ABI version must be 2");

        // 1. Invalid profile throws LicenseException(ERR_INVALID_PROFILE)
        boolean threwInvalid = false;
        try (LicenseApp ignored = new LicenseApp("BAD_PROFILE")) {
            // unreachable
        } catch (LicenseException ex) {
            threwInvalid = ex.getErrorCode() == LicenseException.ERR_INVALID_PROFILE;
        }
        check(threwInvalid, "expected ERR_INVALID_PROFILE");

        String profile = Files.readString(dir.resolve("profile.lcp2")).trim();
        String compact = Files.readString(dir.resolve("license_compact.cred")).trim();
        String cdkey = Files.readString(dir.resolve("cdkey.txt")).trim();

        LicenseApp.Options opts = new LicenseApp.Options(profile)
                .dataDir(dir.resolve("java_data").toString())
                .endpointOverride("")
                .appId("java-e2e")
                .appVersion("2.0.0")
                .environment("test")
                .deviceModel(101);

        try (LicenseApp app = new LicenseApp(opts)) {
            check(app.dataDir().contains("java_data"), "dataDir should contain java_data");
            check(app.deviceFingerprint().length() == 64, "fingerprint must be 64 hex chars");
            check(!app.hasSavedCredential(), "expected no saved credential initially");

            // 2. Export LCQ2 offline request
            String lcq2 = app.exportOfflineRequest(cdkey, 101);
            check(lcq2.startsWith("LCQ2."), "expected LCQ2 prefix");

            // 3. Verify Compact Base62 credential + typed getters + revalidate
            try (LicenseResult res = app.verify(compact)) {
                check(res.isAllowed(), "compact credential must be allowed");
                check(res.status() == LicenseStatus.ALLOWED, "status must be ALLOWED");
                check(res.hasFeature("modbus"), "expected modbus feature");
                check(!res.hasFeature("missing"), "unexpected missing feature");
                check("enterprise".equals(res.getString("tier", "")), "tier mismatch");
                check(res.getLong("max_nodes", 0) == 128L, "max_nodes mismatch");
                check(Math.abs(res.getDouble("ratio", 0.0) - 0.85) < 1e-6, "ratio mismatch");
                check(res.getBoolean("beta", false), "beta flag mismatch");

                try (LicenseResult res2 = res.revalidate()) {
                    check(res2.isAllowed(), "revalidated result must be allowed");
                }
            }

            // 4. ImportCredential + VerifySaved
            try (LicenseResult imp = app.importCredential(compact)) {
                check(imp.isAllowed(), "import must succeed");
            }
            check(app.hasSavedCredential(), "expected saved credential after import");
            try (LicenseResult saved = app.verifySaved()) {
                check(saved.isAllowed(), "verifySaved must be allowed");
            }

            // 5. Verify 3-tier direct X.509 PEM
            try (LicenseResult direct = app.verifyFile(dir.resolve("license_direct.pem"))) {
                check(direct.isAllowed(), "direct X.509 must be allowed");
                check(direct.summaryJson().contains("lic_x509_direct_001"), "direct license_id missing");
            }

            // 6. Verify 4-tier OEM Sub-CA delegated X.509 PEM
            try (LicenseResult oem = app.verifyFile(dir.resolve("license_oem.pem"))) {
                check(oem.isAllowed(), "OEM X.509 must be allowed");
                check(oem.hasFeature("core"), "inherited core feature missing");
                check(oem.hasFeature("modbus"), "inherited modbus feature missing");
                check(oem.hasFeature("oem:cnc_5axis"), "oem custom feature missing");
                check(!oem.hasFeature("opcua"), "unauthorized platform feature must not be present");
                check("oem_pro".equals(oem.getPlatformString("platform_edition", "")), "platform_edition mismatch");
                check("CNC-2026-001".equals(oem.getString("machine_sn", "")), "machine_sn mismatch");
                String oemSummary = oem.summaryJson();
                check(oemSummary.contains("\"vendor-acme\""), "delegation oem_id missing");
                check(oemSummary.contains("\"perpetual\":true"), "perpetual flag missing");
            }

            // 7. Hot TrustPackage v2 CRL revokes compact credential
            app.importTrustPackage(Files.readAllBytes(dir.resolve("trust_revoked.json")));
            boolean revoked = false;
            try (LicenseResult ignored = app.verify(compact)) {
                // unreachable
            } catch (LicenseException ex) {
                revoked = ex.getErrorCode() == LicenseException.ERR_REVOKED;
            }
            check(revoked, "expected ERR_REVOKED after CRL import");
        }

        System.out.println("[Java JNI E2E] ALL 7 CHECKS PASSED");
    }
}
