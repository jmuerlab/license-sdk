#ifndef LICENSE_SDK_HPP
#define LICENSE_SDK_HPP

#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "license.h"

namespace license_sdk {

enum class ErrorCode : int32_t {
    Ok                = LICENSE_OK,
    InvalidArg        = LICENSE_ERR_INVALID_ARG,
    InvalidHandle     = LICENSE_ERR_INVALID_HANDLE,
    AbiMismatch       = LICENSE_ERR_ABI_MISMATCH,
    InvalidProfile    = LICENSE_ERR_INVALID_PROFILE,
    NoCredential      = LICENSE_ERR_NO_CREDENTIAL,
    InvalidCredential = LICENSE_ERR_INVALID_CREDENTIAL,
    InvalidSignature  = LICENSE_ERR_INVALID_SIGNATURE,
    Expired           = LICENSE_ERR_EXPIRED,
    Revoked           = LICENSE_ERR_REVOKED,
    PolicyDenied      = LICENSE_ERR_POLICY_DENIED,
    Fingerprint       = LICENSE_ERR_FINGERPRINT,
    InvalidCdKey      = LICENSE_ERR_INVALID_CDKEY,
    Network           = LICENSE_ERR_NETWORK,
    Persist           = LICENSE_ERR_PERSIST,
    NotFound          = LICENSE_ERR_NOT_FOUND,
    Internal          = LICENSE_ERR_INTERNAL
};

enum class Status : uint16_t {
    Allowed             = LICENSE_STATUS_ALLOWED,
    AllowedWithLimit    = LICENSE_STATUS_ALLOWED_WITH_LIMIT,
    OnlineRequired      = LICENSE_STATUS_ONLINE_REQUIRED,
    GracePeriod         = LICENSE_STATUS_GRACE_PERIOD,
    ReadOnly            = LICENSE_STATUS_READ_ONLY,
    FeatureDegraded     = LICENSE_STATUS_FEATURE_DEGRADED,
    NotYetValid         = LICENSE_STATUS_NOT_YET_VALID,
    Expired             = LICENSE_STATUS_EXPIRED,
    Revoked             = LICENSE_STATUS_REVOKED,
    Suspended           = LICENSE_STATUS_SUSPENDED,
    EnvironmentMismatch = LICENSE_STATUS_ENVIRONMENT_MISMATCH,
    FeatureNotLicensed  = LICENSE_STATUS_FEATURE_NOT_LICENSED,
    InvalidCredential   = LICENSE_STATUS_INVALID_CREDENTIAL,
    InvalidSignature    = LICENSE_STATUS_INVALID_SIGNATURE,
    ClockInvalid        = LICENSE_STATUS_CLOCK_INVALID,
    Denied              = LICENSE_STATUS_DENIED
};

enum class ExpiredAction : uint8_t {
    DenyStart       = LICENSE_ACTION_DENY_START,
    ForceExit       = LICENSE_ACTION_FORCE_EXIT,
    ReadOnly        = LICENSE_ACTION_READ_ONLY,
    FeatureDegraded = LICENSE_ACTION_FEATURE_DEGRADED,
    OnlineRequired  = LICENSE_ACTION_ONLINE_REQUIRED,
    GracePeriod     = LICENSE_ACTION_GRACE_PERIOD
};

class LicenseError : public std::runtime_error {
public:
    LicenseError(ErrorCode code, const std::string& message)
        : std::runtime_error(message), code_(code), detail_(message) {}

    ErrorCode code() const noexcept { return code_; }
    const std::string& detail() const noexcept { return detail_; }

private:
    ErrorCode   code_;
    std::string detail_;
};

struct AppOptions {
    std::string                profile;
    std::string                data_dir;
    bool                       disable_persistence = false;
    std::optional<std::string> endpoint_override;
    std::string                app_id;
    std::string                app_version;
    std::string                environment;
    int32_t                    device_model = 0;
};

namespace detail {

struct FreeDeleter {
    void operator()(void* p) const noexcept {
        if (p != nullptr) {
            license_free(p);
        }
    }
};

inline std::string TakeCString(char* raw) {
    if (raw == nullptr) {
        return {};
    }
    std::unique_ptr<void, FreeDeleter> guard(raw);
    return std::string(raw);
}

inline std::string FetchLastError(uint64_t handle) {
    return TakeCString(license_last_error(handle));
}

inline void ThrowIfError(int32_t rc, uint64_t handle, const char* op) {
    if (rc == LICENSE_OK) {
        return;
    }
    std::string detail = FetchLastError(handle);
    std::string msg = std::string(op) + " failed (code=" + std::to_string(rc) + ")";
    if (!detail.empty()) {
        msg += ": " + detail;
    }
    throw LicenseError(static_cast<ErrorCode>(rc), msg);
}

inline const char* OptCStr(const std::string& s) noexcept {
    return s.empty() ? nullptr : s.c_str();
}

} // namespace detail

/**
 * RAII wrapper over a verified license result handle.
 * All entitlement getters fail closed when !Allowed().
 */
class LicenseResult {
public:
    LicenseResult() noexcept = default;
    explicit LicenseResult(uint64_t handle) noexcept : handle_(handle) {}

    LicenseResult(const LicenseResult&) = delete;
    LicenseResult& operator=(const LicenseResult&) = delete;

    LicenseResult(LicenseResult&& other) noexcept : handle_(other.handle_) {
        other.handle_ = 0;
    }

    LicenseResult& operator=(LicenseResult&& other) noexcept {
        if (this != &other) {
            Reset();
            handle_ = other.handle_;
            other.handle_ = 0;
        }
        return *this;
    }

    ~LicenseResult() noexcept { Reset(); }

    void Reset() noexcept {
        if (handle_ != 0) {
            license_result_destroy(handle_);
            handle_ = 0;
        }
    }

    bool Valid() const noexcept { return handle_ != 0; }
    uint64_t Handle() const noexcept { return handle_; }

    bool Allowed() const {
        int32_t v = 0;
        detail::ThrowIfError(license_result_is_allowed(handle_, &v), handle_, "license_result_is_allowed");
        return v != 0;
    }

    std::pair<Status, ExpiredAction> StatusAndAction() const {
        uint16_t st = 0;
        uint8_t act = 0;
        detail::ThrowIfError(license_result_get_status(handle_, &st, &act), handle_, "license_result_get_status");
        return {static_cast<Status>(st), static_cast<ExpiredAction>(act)};
    }

    Status GetStatus() const { return StatusAndAction().first; }
    ExpiredAction GetAction() const { return StatusAndAction().second; }

    bool HasFeature(const std::string& code) const {
        int32_t v = 0;
        detail::ThrowIfError(license_result_has_feature(handle_, code.c_str(), &v), handle_, "license_result_has_feature");
        return v != 0;
    }

    std::optional<std::string> GetMetadata(const std::string& key) const {
        char* raw = nullptr;
        int32_t rc = license_result_get_metadata(handle_, key.c_str(), &raw);
        if (rc == LICENSE_ERR_NOT_FOUND) {
            return std::nullopt;
        }
        detail::ThrowIfError(rc, handle_, "license_result_get_metadata");
        return detail::TakeCString(raw);
    }

    std::string GetString(const std::string& key, const std::string& default_value = "") const {
        auto val = GetMetadata(key);
        return val ? *val : default_value;
    }

    int64_t GetInt(const std::string& key, int64_t default_value = 0) const {
        auto val = GetMetadata(key);
        if (!val || val->empty()) return default_value;
        try {
            return std::stoll(*val);
        } catch (...) {
            return default_value;
        }
    }

    double GetDouble(const std::string& key, double default_value = 0.0) const {
        auto val = GetMetadata(key);
        if (!val || val->empty()) return default_value;
        try {
            return std::stod(*val);
        } catch (...) {
            return default_value;
        }
    }

    bool GetBool(const std::string& key, bool default_value = false) const {
        auto val = GetMetadata(key);
        if (!val || val->empty()) return default_value;
        if (*val == "true" || *val == "1" || *val == "yes" || *val == "TRUE") return true;
        if (*val == "false" || *val == "0" || *val == "no" || *val == "FALSE") return false;
        return default_value;
    }

    std::optional<std::string> GetPlatformMetadata(const std::string& key) const {
        char* raw = nullptr;
        int32_t rc = license_result_get_platform_metadata(handle_, key.c_str(), &raw);
        if (rc == LICENSE_ERR_NOT_FOUND) {
            return std::nullopt;
        }
        detail::ThrowIfError(rc, handle_, "license_result_get_platform_metadata");
        return detail::TakeCString(raw);
    }

    std::string GetPlatformString(const std::string& key, const std::string& default_value = "") const {
        auto val = GetPlatformMetadata(key);
        return val ? *val : default_value;
    }

    std::string SummaryJson() const {
        char* raw = nullptr;
        detail::ThrowIfError(license_result_get_summary_json(handle_, &raw), handle_, "license_result_get_summary_json");
        return detail::TakeCString(raw);
    }

    LicenseResult Revalidate() const {
        uint64_t next = 0;
        int32_t rc = license_result_revalidate(handle_, &next);
        LicenseResult wrapped(next);
        detail::ThrowIfError(rc, handle_, "license_result_revalidate");
        return wrapped;
    }

private:
    uint64_t handle_ = 0;
};

/**
 * RAII wrapper over a License SDK App instance initialized from an LCP2 profile.
 */
class LicenseApp {
public:
    static uint32_t AbiVersion() noexcept { return license_abi_version(); }

    explicit LicenseApp(const AppOptions& options) {
        license_app_options_t raw;
        std::memset(&raw, 0, sizeof(raw));
        raw.abi_version = LICENSE_ABI_VERSION;
        raw.struct_size = static_cast<uint32_t>(sizeof(license_app_options_t));
        raw.profile = detail::OptCStr(options.profile);
        raw.data_dir = detail::OptCStr(options.data_dir);
        raw.disable_persistence = options.disable_persistence ? 1 : 0;
        if (options.endpoint_override.has_value()) {
            raw.override_endpoint = 1;
            raw.endpoint_override = options.endpoint_override->c_str();
        }
        raw.app_id = detail::OptCStr(options.app_id);
        raw.app_version = detail::OptCStr(options.app_version);
        raw.environment = detail::OptCStr(options.environment);
        raw.device_model = options.device_model;

        uint64_t handle = 0;
        detail::ThrowIfError(license_app_create(&raw, &handle), 0, "license_app_create");
        handle_ = handle;
    }

    explicit LicenseApp(std::string profile)
        : LicenseApp(MakeProfileOptions(std::move(profile))) {}

    LicenseApp(const LicenseApp&) = delete;
    LicenseApp& operator=(const LicenseApp&) = delete;

    LicenseApp(LicenseApp&& other) noexcept : handle_(other.handle_) {
        other.handle_ = 0;
    }

    LicenseApp& operator=(LicenseApp&& other) noexcept {
        if (this != &other) {
            Close();
            handle_ = other.handle_;
            other.handle_ = 0;
        }
        return *this;
    }

    ~LicenseApp() noexcept { Close(); }

    void Close() noexcept {
        if (handle_ != 0) {
            license_app_destroy(handle_);
            handle_ = 0;
        }
    }

    uint64_t Handle() const noexcept { return handle_; }

    std::string DataDir() const {
        char* raw = nullptr;
        detail::ThrowIfError(license_app_get_data_dir(handle_, &raw), handle_, "license_app_get_data_dir");
        return detail::TakeCString(raw);
    }

    std::string DeviceFingerprint() const {
        char* raw = nullptr;
        detail::ThrowIfError(license_app_get_fingerprint(handle_, &raw), handle_, "license_app_get_fingerprint");
        return detail::TakeCString(raw);
    }

    bool HasSavedCredential() const {
        int32_t exists = 0;
        detail::ThrowIfError(license_app_has_saved_credential(handle_, &exists), handle_, "license_app_has_saved_credential");
        return exists != 0;
    }

    std::string Activate(const std::string& cdkey) const {
        char* raw = nullptr;
        detail::ThrowIfError(license_app_activate(handle_, cdkey.c_str(), &raw), handle_, "license_app_activate");
        return detail::TakeCString(raw);
    }

    std::string ExportOfflineRequest(const std::string& cdkey = "", int32_t licensed_model = 0) const {
        char* raw = nullptr;
        detail::ThrowIfError(
            license_app_export_offline_request(handle_, detail::OptCStr(cdkey), licensed_model, &raw),
            handle_,
            "license_app_export_offline_request");
        return detail::TakeCString(raw);
    }

    LicenseResult ImportCredential(std::string_view data) const {
        uint64_t res = 0;
        int32_t rc = license_app_import_credential(
            handle_,
            reinterpret_cast<const uint8_t*>(data.data()),
            static_cast<uint32_t>(data.size()),
            &res);
        LicenseResult wrapped(res);
        detail::ThrowIfError(rc, handle_, "license_app_import_credential");
        return wrapped;
    }

    void ImportTrustPackage(std::string_view json_data) const {
        detail::ThrowIfError(
            license_app_import_trust_package(
                handle_,
                reinterpret_cast<const uint8_t*>(json_data.data()),
                static_cast<uint32_t>(json_data.size())),
            handle_,
            "license_app_import_trust_package");
    }

    uint64_t SyncTrustPackage() const {
        uint64_t ver = 0;
        detail::ThrowIfError(license_app_sync_trust_package(handle_, &ver), handle_, "license_app_sync_trust_package");
        return ver;
    }

    LicenseResult Verify(std::string_view credential) const {
        uint64_t res = 0;
        int32_t rc = license_app_verify(
            handle_,
            reinterpret_cast<const uint8_t*>(credential.data()),
            static_cast<uint32_t>(credential.size()),
            &res);
        LicenseResult wrapped(res);
        detail::ThrowIfError(rc, handle_, "license_app_verify");
        return wrapped;
    }

    LicenseResult VerifyFile(const std::string& path) const {
        uint64_t res = 0;
        int32_t rc = license_app_verify_file(handle_, path.c_str(), &res);
        LicenseResult wrapped(res);
        detail::ThrowIfError(rc, handle_, "license_app_verify_file");
        return wrapped;
    }

    LicenseResult VerifySaved() const {
        uint64_t res = 0;
        int32_t rc = license_app_verify_saved(handle_, &res);
        LicenseResult wrapped(res);
        detail::ThrowIfError(rc, handle_, "license_app_verify_saved");
        return wrapped;
    }

private:
    static AppOptions MakeProfileOptions(std::string profile) {
        AppOptions opts;
        opts.profile = std::move(profile);
        return opts;
    }

    uint64_t handle_ = 0;
};

} // namespace license_sdk

#endif // LICENSE_SDK_HPP
