package io.licensesdk.examples;

import io.licensesdk.LicenseApp;
import io.licensesdk.LicenseResult;
import java.nio.file.Files;
import java.nio.file.Path;

public final class BasicVerifyExample {
    public static void main(String[] args) throws Exception {
        if (args.length < 2) {
            System.err.println("Usage: BasicVerifyExample <profile.lcp2> <license_file>");
            System.exit(2);
        }
        String profile = Files.readString(Path.of(args[0])).trim();
        LicenseApp.Options opts = new LicenseApp.Options(profile)
                .disablePersistence(true)
                .endpointOverride("")
                .appId("java-example")
                .appVersion("1.0.0");

        try (LicenseApp app = new LicenseApp(opts)) {
            System.out.println("Device Fingerprint: " + app.deviceFingerprint());
            try (LicenseResult res = app.verifyFile(args[1])) {
                System.out.println("Allowed: " + res.isAllowed() + ", Status: " + res.status());
                System.out.println("Tier: " + res.getString("tier", "standard"));
                System.out.println("Summary:\n" + res.summaryJson());
                if (!res.isAllowed()) {
                    System.exit(1);
                }
            }
        }
    }
}
