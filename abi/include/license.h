#ifndef LICENSE_SDK_H
#define LICENSE_SDK_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
  #if defined(LICENSE_SDK_EXPORTS)
    #define LICENSE_API __declspec(dllexport)
  #else
    #define LICENSE_API __declspec(dllimport)
  #endif
#elif defined(__GNUC__) && __GNUC__ >= 4
  #define LICENSE_API __attribute__((visibility("default")))
#else
  #define LICENSE_API
#endif

/* ============================================================================
 * ABI Version, Error Codes & Enumerations
 * ========================================================================== */

#define LICENSE_ABI_VERSION 2u

typedef enum license_error_code {
    LICENSE_OK                      = 0,
    LICENSE_ERR_INVALID_ARG         = -1,
    LICENSE_ERR_INVALID_HANDLE      = -2,
    LICENSE_ERR_ABI_MISMATCH        = -3,

    /* Profile, Credential & Verification */
    LICENSE_ERR_INVALID_PROFILE     = -10,
    LICENSE_ERR_NO_CREDENTIAL       = -11,
    LICENSE_ERR_INVALID_CREDENTIAL  = -12,
    LICENSE_ERR_INVALID_SIGNATURE   = -13,
    LICENSE_ERR_EXPIRED             = -14,
    LICENSE_ERR_REVOKED             = -15,
    LICENSE_ERR_POLICY_DENIED       = -16,
    LICENSE_ERR_FINGERPRINT         = -17,
    LICENSE_ERR_INVALID_CDKEY       = -18,

    /* Network & Storage */
    LICENSE_ERR_NETWORK             = -20,
    LICENSE_ERR_PERSIST             = -21,

    /* Lookup & Internal */
    LICENSE_ERR_NOT_FOUND           = -40,
    LICENSE_ERR_INTERNAL            = -99
} license_error_code_t;

typedef enum license_activation_mode {
    LICENSE_ACTIVATION_ONLINE  = 1,
    LICENSE_ACTIVATION_OFFLINE = 2
} license_activation_mode_t;

typedef enum license_credential_format {
    LICENSE_FORMAT_COMPACT = 1,
    LICENSE_FORMAT_X509    = 2
} license_credential_format_t;

typedef enum license_status {
    LICENSE_STATUS_ALLOWED              = 1,
    LICENSE_STATUS_ALLOWED_WITH_LIMIT   = 2,
    LICENSE_STATUS_ONLINE_REQUIRED      = 3,
    LICENSE_STATUS_GRACE_PERIOD         = 4,
    LICENSE_STATUS_READ_ONLY            = 5,
    LICENSE_STATUS_FEATURE_DEGRADED     = 6,
    LICENSE_STATUS_NOT_YET_VALID        = 7,
    LICENSE_STATUS_EXPIRED              = 8,
    LICENSE_STATUS_REVOKED              = 9,
    LICENSE_STATUS_SUSPENDED            = 10,
    LICENSE_STATUS_ENVIRONMENT_MISMATCH = 11,
    LICENSE_STATUS_FEATURE_NOT_LICENSED = 12,
    LICENSE_STATUS_INVALID_CREDENTIAL   = 13,
    LICENSE_STATUS_INVALID_SIGNATURE    = 14,
    LICENSE_STATUS_CLOCK_INVALID        = 15,
    LICENSE_STATUS_DENIED               = 16
} license_status_t;

typedef enum license_expired_action {
    LICENSE_ACTION_DENY_START       = 1,
    LICENSE_ACTION_FORCE_EXIT       = 2,
    LICENSE_ACTION_READ_ONLY        = 3,
    LICENSE_ACTION_FEATURE_DEGRADED = 4,
    LICENSE_ACTION_ONLINE_REQUIRED  = 5,
    LICENSE_ACTION_GRACE_PERIOD     = 6
} license_expired_action_t;

/* ============================================================================
 * App Initialization Options (append-only; versioned by abi_version + struct_size)
 * ========================================================================== */

typedef struct license_app_options {
    uint32_t    abi_version;         /* Must equal LICENSE_ABI_VERSION (2) */
    uint32_t    struct_size;         /* Must equal sizeof(license_app_options_t) */

    /* Required: LCP2.<base64url> single-string product profile exported from console. */
    const char* profile;

    /*
     * Optional persistence root directory:
     *   - disable_persistence != 0: disables all disk I/O (strict in-memory mode).
     *   - disable_persistence == 0 && data_dir == NULL (or ""): defaults to
     *     "<executable_dir>/.license" (auto-falls back to user config/cache/temp dir).
     *   - disable_persistence == 0 && non-empty data_dir: stores under "<data_dir>/p_<hash>".
     */
    const char* data_dir;
    int32_t     disable_persistence;

    /*
     * Optional online endpoint override:
     *   - override_endpoint == 0: uses endpoint embedded in LCP2 profile.
     *   - override_endpoint != 0 && (endpoint_override == NULL || ""): forces pure offline mode.
     *   - override_endpoint != 0 && non-empty endpoint_override: overrides online endpoint.
     */
    const char* endpoint_override;
    int32_t     override_endpoint;

    /* Optional host metadata for telemetry, diagnostics, and optional model checks. */
    const char* app_id;
    const char* app_version;
    const char* environment;
    int32_t     device_model;        /* 0 = unspecified */
} license_app_options_t;

/* ============================================================================
 * Exported C ABI v2 Functions (24 Symbols)
 *
 * Ownership rules:
 *   - All char* returned via return value or char** out-parameters are heap-allocated
 *     UTF-8 NUL-terminated strings; callers MUST release them via license_free().
 *   - All app/result uint64_t handles MUST be released via license_app_destroy()
 *     and license_result_destroy() respectively.
 * ========================================================================== */

#ifndef LICENSE_SDK_CGO_INTERNAL

/* A. Version, Memory & Diagnostics */
LICENSE_API uint32_t license_abi_version(void);
LICENSE_API void     license_free(void* ptr);
LICENSE_API char*    license_last_error(uint64_t handle);

/* B. App Lifecycle & Device Identity */
LICENSE_API int32_t  license_app_create(const license_app_options_t* opts, uint64_t* out_app);
LICENSE_API int32_t  license_app_destroy(uint64_t app);
LICENSE_API int32_t  license_app_get_data_dir(uint64_t app, char** out_dir);
LICENSE_API int32_t  license_app_get_fingerprint(uint64_t app, char** out_fingerprint_hex);
LICENSE_API int32_t  license_app_has_saved_credential(uint64_t app, int32_t* out_exists);

/* C. Online Activation, Offline Request, Credential Import & TrustPackage */
LICENSE_API int32_t  license_app_activate(uint64_t app, const char* cdkey, char** out_credential);
LICENSE_API int32_t  license_app_export_offline_request(uint64_t app, const char* cdkey_or_null,
                                                        int32_t licensed_model, char** out_lcq2);
LICENSE_API int32_t  license_app_import_credential(uint64_t app, const uint8_t* data,
                                                   uint32_t data_len, uint64_t* out_result);
LICENSE_API int32_t  license_app_import_trust_package(uint64_t app, const uint8_t* json_data,
                                                      uint32_t json_len);
LICENSE_API int32_t  license_app_sync_trust_package(uint64_t app, uint64_t* out_version);

/* D. Verification (returns opaque result handle; caller frees with license_result_destroy) */
LICENSE_API int32_t  license_app_verify(uint64_t app, const uint8_t* credential,
                                        uint32_t credential_len, uint64_t* out_result);
LICENSE_API int32_t  license_app_verify_file(uint64_t app, const char* path, uint64_t* out_result);
LICENSE_API int32_t  license_app_verify_saved(uint64_t app, uint64_t* out_result);

/* E. Result Inspection & Fail-Closed Entitlement Accessors */
LICENSE_API int32_t  license_result_destroy(uint64_t result);
LICENSE_API int32_t  license_result_revalidate(uint64_t result, uint64_t* out_new_result);
LICENSE_API int32_t  license_result_get_summary_json(uint64_t result, char** out_json);
LICENSE_API int32_t  license_result_is_allowed(uint64_t result, int32_t* out_allowed);
LICENSE_API int32_t  license_result_get_status(uint64_t result, uint16_t* out_status,
                                               uint8_t* out_action);
LICENSE_API int32_t  license_result_has_feature(uint64_t result, const char* feature_code,
                                                int32_t* out_has);
LICENSE_API int32_t  license_result_get_metadata(uint64_t result, const char* key, char** out_value);
LICENSE_API int32_t  license_result_get_platform_metadata(uint64_t result, const char* key,
                                                          char** out_value);

#endif /* LICENSE_SDK_CGO_INTERNAL */

#ifdef __cplusplus
}
#endif

#endif /* LICENSE_SDK_H */
