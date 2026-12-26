/*
 * C99 E2E Verification Suite for License SDK C ABI v2 (all 24 symbols).
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "license.h"

static char* read_file_all(const char* dir, const char* name, size_t* out_len) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    FILE* f = fopen(path, "rb");
    assert(f != NULL);
    assert(fseek(f, 0, SEEK_END) == 0);
    long sz = ftell(f);
    assert(sz > 0);
    rewind(f);
    char* buf = (char*)malloc((size_t)sz + 1);
    assert(buf != NULL);
    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    assert(n == (size_t)sz);
    buf[n] = '\0';
    if (out_len) *out_len = n;
    return buf;
}

int main(void) {
    const char* dir = getenv("LICENSE_E2E_DIR");
    assert(dir != NULL && dir[0] != '\0');

    /* 1. ABI version & invalid arg / mismatch safety */
    assert(license_abi_version() == LICENSE_ABI_VERSION);

    uint64_t bad_app = 0;
    license_app_options_t bad_opts;
    memset(&bad_opts, 0, sizeof(bad_opts));
    bad_opts.abi_version = 999;
    bad_opts.struct_size = (uint32_t)sizeof(bad_opts);
    assert(license_app_create(&bad_opts, &bad_app) == LICENSE_ERR_ABI_MISMATCH);
    char* err_msg = license_last_error(0);
    assert(err_msg != NULL && strstr(err_msg, "abi_version") != NULL);
    license_free(err_msg);

    assert(license_app_destroy(987654321ULL) == LICENSE_ERR_INVALID_HANDLE);
    assert(license_result_destroy(987654321ULL) == LICENSE_ERR_INVALID_HANDLE);

    /* 2. Create App with isolated persistence directory */
    char data_dir[1024];
    snprintf(data_dir, sizeof(data_dir), "%s/c_data", dir);
    char* profile = read_file_all(dir, "profile.lcp2", NULL);

    license_app_options_t opts;
    memset(&opts, 0, sizeof(opts));
    opts.abi_version = LICENSE_ABI_VERSION;
    opts.struct_size = (uint32_t)sizeof(license_app_options_t);
    opts.profile = profile;
    opts.data_dir = data_dir;
    opts.override_endpoint = 1;
    opts.endpoint_override = "";
    opts.app_id = "c-e2e-app";
    opts.app_version = "2.0.0";
    opts.environment = "test";
    opts.device_model = 101;

    uint64_t app = 0;
    int32_t rc = license_app_create(&opts, &app);
    assert(rc == LICENSE_OK && app != 0);

    /* 3. DataDir, Fingerprint v4, HasSavedCredential, ExportOfflineRequest */
    char* resolved_dir = NULL;
    assert(license_app_get_data_dir(app, &resolved_dir) == LICENSE_OK);
    assert(resolved_dir != NULL && strstr(resolved_dir, "c_data") != NULL);
    license_free(resolved_dir);

    char* fp = NULL;
    assert(license_app_get_fingerprint(app, &fp) == LICENSE_OK);
    assert(fp != NULL && strlen(fp) == 64);
    license_free(fp);

    int32_t has_saved = -1;
    assert(license_app_has_saved_credential(app, &has_saved) == LICENSE_OK);
    assert(has_saved == 0);

    char* cdkey = read_file_all(dir, "cdkey.txt", NULL);
    char* lcq2 = NULL;
    assert(license_app_export_offline_request(app, cdkey, 101, &lcq2) == LICENSE_OK);
    assert(lcq2 != NULL && strncmp(lcq2, "LCQ2.", 5) == 0);
    license_free(lcq2);
    free(cdkey);

    /* 4. Online-only calls fail cleanly in pure offline mode */
    assert(license_app_activate(app, "LC-DUMMY", NULL) != LICENSE_OK);
    uint64_t sync_ver = 0;
    assert(license_app_sync_trust_package(app, &sync_ver) != LICENSE_OK);

    /* 5. Verify Compact Base62 (LCL2) credential + metadata + features + revalidate */
    size_t compact_len = 0;
    char* compact_cred = read_file_all(dir, "license_compact.cred", &compact_len);
    uint64_t res = 0;
    assert(license_app_verify(app, (const uint8_t*)compact_cred, (uint32_t)compact_len, &res) == LICENSE_OK);
    assert(res != 0);

    int32_t allowed = 0;
    assert(license_result_is_allowed(res, &allowed) == LICENSE_OK && allowed == 1);

    uint16_t status = 0;
    uint8_t action = 0;
    assert(license_result_get_status(res, &status, &action) == LICENSE_OK);
    assert(status == LICENSE_STATUS_ALLOWED);

    int32_t has_feat = 0;
    assert(license_result_has_feature(res, "modbus", &has_feat) == LICENSE_OK && has_feat == 1);
    assert(license_result_has_feature(res, "nonexistent", &has_feat) == LICENSE_OK && has_feat == 0);

    char* tier = NULL;
    assert(license_result_get_metadata(res, "tier", &tier) == LICENSE_OK);
    assert(tier != NULL && strcmp(tier, "enterprise") == 0);
    license_free(tier);

    char* missing = NULL;
    assert(license_result_get_metadata(res, "no_such_key", &missing) == LICENSE_ERR_NOT_FOUND);
    assert(missing == NULL);

    uint64_t res2 = 0;
    assert(license_result_revalidate(res, &res2) == LICENSE_OK && res2 != 0);
    int32_t allowed2 = 0;
    assert(license_result_is_allowed(res2, &allowed2) == LICENSE_OK && allowed2 == 1);
    assert(license_result_destroy(res2) == LICENSE_OK);
    assert(license_result_destroy(res) == LICENSE_OK);

    /* 6. ImportCredential -> HasSavedCredential == 1 -> VerifySaved */
    uint64_t imp_res = 0;
    assert(license_app_import_credential(app, (const uint8_t*)compact_cred, (uint32_t)compact_len, &imp_res) == LICENSE_OK);
    assert(license_result_destroy(imp_res) == LICENSE_OK);
    assert(license_app_has_saved_credential(app, &has_saved) == LICENSE_OK && has_saved == 1);

    uint64_t saved_res = 0;
    assert(license_app_verify_saved(app, &saved_res) == LICENSE_OK && saved_res != 0);
    assert(license_result_destroy(saved_res) == LICENSE_OK);

    /* 7. Verify 3-tier direct X.509 PEM file */
    char direct_path[1024];
    snprintf(direct_path, sizeof(direct_path), "%s/license_direct.pem", dir);
    uint64_t x509_res = 0;
    assert(license_app_verify_file(app, direct_path, &x509_res) == LICENSE_OK && x509_res != 0);
    char* summary = NULL;
    assert(license_result_get_summary_json(x509_res, &summary) == LICENSE_OK);
    assert(summary != NULL && strstr(summary, "lic_x509_direct_001") != NULL);
    license_free(summary);
    assert(license_result_destroy(x509_res) == LICENSE_OK);

    /* 8. Verify 4-tier OEM Sub-CA delegated X.509 PEM (single-cert, platform metadata, default feature inherit) */
    char oem_path[1024];
    snprintf(oem_path, sizeof(oem_path), "%s/license_oem.pem", dir);
    uint64_t oem_res = 0;
    assert(license_app_verify_file(app, oem_path, &oem_res) == LICENSE_OK && oem_res != 0);
    assert(license_result_has_feature(oem_res, "core", &has_feat) == LICENSE_OK && has_feat == 1);
    assert(license_result_has_feature(oem_res, "modbus", &has_feat) == LICENSE_OK && has_feat == 1);
    assert(license_result_has_feature(oem_res, "oem:cnc_5axis", &has_feat) == LICENSE_OK && has_feat == 1);
    assert(license_result_has_feature(oem_res, "opcua", &has_feat) == LICENSE_OK && has_feat == 0);

    char* plat_ed = NULL;
    assert(license_result_get_platform_metadata(oem_res, "platform_edition", &plat_ed) == LICENSE_OK);
    assert(plat_ed != NULL && strcmp(plat_ed, "oem_pro") == 0);
    license_free(plat_ed);

    char* oem_summary = NULL;
    assert(license_result_get_summary_json(oem_res, &oem_summary) == LICENSE_OK);
    assert(oem_summary != NULL && strstr(oem_summary, "\"vendor-acme\"") != NULL);
    assert(strstr(oem_summary, "\"perpetual\":true") != NULL);
    license_free(oem_summary);
    assert(license_result_destroy(oem_res) == LICENSE_OK);

    /* 9. Tampered credential rejected */
    size_t bad_len = 0;
    char* bad_cred = read_file_all(dir, "license_tampered.cred", &bad_len);
    uint64_t bad_res = 0;
    assert(license_app_verify(app, (const uint8_t*)bad_cred, (uint32_t)bad_len, &bad_res) != LICENSE_OK);
    if (bad_res != 0) license_result_destroy(bad_res);
    free(bad_cred);

    /* 10. Hot-import TrustPackage v2 CRL -> compact credential becomes REVOKED & fail-closed */
    size_t tp_len = 0;
    char* tp_json = read_file_all(dir, "trust_revoked.json", &tp_len);
    assert(license_app_import_trust_package(app, (const uint8_t*)tp_json, (uint32_t)tp_len) == LICENSE_OK);
    free(tp_json);

    uint64_t rev_res = 0;
    rc = license_app_verify(app, (const uint8_t*)compact_cred, (uint32_t)compact_len, &rev_res);
    assert(rc == LICENSE_ERR_REVOKED);
    if (rev_res != 0) {
        int32_t rev_allowed = 1;
        assert(license_result_is_allowed(rev_res, &rev_allowed) == LICENSE_OK && rev_allowed == 0);
        char* leaked = NULL;
        assert(license_result_get_metadata(rev_res, "tier", &leaked) == LICENSE_ERR_NOT_FOUND);
        license_result_destroy(rev_res);
    }

    free(compact_cred);
    free(profile);
    assert(license_app_destroy(app) == LICENSE_OK);

    printf("[C99 E2E] ALL 10 CHECKS PASSED\n");
    return 0;
}
