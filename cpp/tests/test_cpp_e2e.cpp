#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "license_sdk.hpp"

static std::string ReadFixture(const std::string& dir, const std::string& name) {
    std::ifstream ifs(dir + "/" + name, std::ios::binary);
    assert(ifs.good());
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

int main() {
    const char* env_dir = std::getenv("LICENSE_E2E_DIR");
    assert(env_dir != nullptr && env_dir[0] != '\0');
    const std::string dir(env_dir);

    assert(license_sdk::LicenseApp::AbiVersion() == LICENSE_ABI_VERSION);

    // 1. Invalid profile throws LicenseError::InvalidProfile
    bool threw_invalid = false;
    try {
        license_sdk::LicenseApp bad("NOT_A_PROFILE");
    } catch (const license_sdk::LicenseError& e) {
        threw_invalid = (e.code() == license_sdk::ErrorCode::InvalidProfile);
    }
    assert(threw_invalid);

    // 2. Initialize app with isolated data dir
    license_sdk::AppOptions opts;
    opts.profile = ReadFixture(dir, "profile.lcp2");
    opts.data_dir = dir + "/cpp_data";
    opts.endpoint_override = "";
    opts.app_id = "cpp-e2e";
    opts.app_version = "2.0.0";
    opts.device_model = 101;

    license_sdk::LicenseApp app(opts);
    assert(app.DataDir().find("cpp_data") != std::string::npos);
    assert(app.DeviceFingerprint().size() == 64);
    assert(!app.HasSavedCredential());

    // 3. Export LCQ2 offline request
    std::string lcq2 = app.ExportOfflineRequest(ReadFixture(dir, "cdkey.txt"), 101);
    assert(lcq2.rfind("LCQ2.", 0) == 0);

    // 4. Verify Compact Base62 credential + typed metadata
    std::string compact = ReadFixture(dir, "license_compact.cred");
    auto res = app.Verify(compact);
    assert(res.Allowed());
    assert(res.GetStatus() == license_sdk::Status::Allowed);
    assert(res.HasFeature("modbus"));
    assert(!res.HasFeature("unknown"));
    assert(res.GetString("tier") == "enterprise");
    assert(res.GetInt("max_nodes") == 128);
    assert(res.GetDouble("ratio") > 0.8 && res.GetDouble("ratio") < 0.9);
    assert(res.GetBool("beta") == true);

    auto reval = res.Revalidate();
    assert(reval.Allowed());

    // 5. Import + VerifySaved
    auto imp = app.ImportCredential(compact);
    assert(imp.Allowed());
    assert(app.HasSavedCredential());
    auto saved = app.VerifySaved();
    assert(saved.Allowed());

    // 6. Verify 3-tier direct X.509 PEM
    auto direct = app.VerifyFile(dir + "/license_direct.pem");
    assert(direct.Allowed());
    assert(direct.SummaryJson().find("lic_x509_direct_001") != std::string::npos);

    // 7. Verify 4-tier OEM Sub-CA delegated X.509 PEM
    auto oem = app.VerifyFile(dir + "/license_oem.pem");
    assert(oem.Allowed());
    assert(oem.HasFeature("core"));
    assert(oem.HasFeature("modbus"));
    assert(oem.HasFeature("oem:cnc_5axis"));
    assert(!oem.HasFeature("opcua"));
    assert(oem.GetPlatformString("platform_edition") == "oem_pro");
    assert(oem.GetString("machine_sn") == "CNC-2026-001");
    assert(oem.SummaryJson().find("\"vendor-acme\"") != std::string::npos);

    // 8. Hot CRL update revokes compact credential
    app.ImportTrustPackage(ReadFixture(dir, "trust_revoked.json"));
    bool revoked = false;
    try {
        (void)app.Verify(compact);
    } catch (const license_sdk::LicenseError& e) {
        revoked = (e.code() == license_sdk::ErrorCode::Revoked);
    }
    assert(revoked);

    std::cout << "[C++17 E2E] ALL 8 CHECKS PASSED\n";
    return 0;
}
