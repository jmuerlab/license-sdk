#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "license_sdk.hpp"

static std::string ReadFile(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) {
        throw std::runtime_error("failed to open: " + path);
    }
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <profile.lcp2> <license_file>\n";
        return 2;
    }
    try {
        license_sdk::AppOptions opts;
        opts.profile = ReadFile(argv[1]);
        opts.disable_persistence = true;
        opts.endpoint_override = "";
        opts.app_id = "cpp-example";
        opts.app_version = "1.0.0";

        license_sdk::LicenseApp app(opts);
        std::cout << "Device Fingerprint: " << app.DeviceFingerprint() << "\n";

        auto res = app.VerifyFile(argv[2]);
        std::cout << "Allowed: " << (res.Allowed() ? "true" : "false") << "\n";
        std::cout << "Tier: " << res.GetString("tier", "standard") << "\n";
        std::cout << "MaxNodes: " << res.GetInt("max_nodes", 0) << "\n";
        std::cout << "Summary:\n" << res.SummaryJson() << "\n";
        return res.Allowed() ? 0 : 1;
    } catch (const license_sdk::LicenseError& ex) {
        std::cerr << "LicenseError(code=" << static_cast<int>(ex.code()) << "): " << ex.what() << "\n";
        return 1;
    }
}
