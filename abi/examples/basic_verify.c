/*
 * C99 Quickstart Example — License SDK C ABI v2
 *
 * Usage:
 *   ./basic_verify_c <profile.lcp2> <license.pem|license.cred>
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "license.h"

static char* read_text_file(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    long sz = ftell(f);
    if (sz <= 0) {
        fclose(f);
        return NULL;
    }
    rewind(f);
    char* buf = (char*)malloc((size_t)sz + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    buf[n] = '\0';
    return buf;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <profile.lcp2> <license_file>\n", argv[0]);
        return 2;
    }

    char* profile = read_text_file(argv[1]);
    if (!profile) {
        fprintf(stderr, "Failed to read profile: %s\n", argv[1]);
        return 1;
    }

    license_app_options_t opts;
    memset(&opts, 0, sizeof(opts));
    opts.abi_version = LICENSE_ABI_VERSION;
    opts.struct_size = (uint32_t)sizeof(license_app_options_t);
    opts.profile = profile;
    opts.disable_persistence = 1; /* pure in-memory verification */
    opts.override_endpoint = 1;
    opts.endpoint_override = "";  /* pure offline */
    opts.app_id = "c-example";
    opts.app_version = "1.0.0";

    uint64_t app = 0;
    int32_t rc = license_app_create(&opts, &app);
    free(profile);
    if (rc != LICENSE_OK) {
        char* err = license_last_error(0);
        fprintf(stderr, "license_app_create failed (rc=%d): %s\n", rc, err ? err : "");
        license_free(err);
        return 1;
    }

    char* fp = NULL;
    if (license_app_get_fingerprint(app, &fp) == LICENSE_OK && fp != NULL) {
        printf("Device Fingerprint: %s\n", fp);
        license_free(fp);
    }

    uint64_t res = 0;
    rc = license_app_verify_file(app, argv[2], &res);
    int32_t allowed = 0;
    if (res != 0) {
        license_result_is_allowed(res, &allowed);
        char* summary = NULL;
        if (license_result_get_summary_json(res, &summary) == LICENSE_OK && summary != NULL) {
            printf("Verification Summary:\n%s\n", summary);
            license_free(summary);
        }
        license_result_destroy(res);
    }
    license_app_destroy(app);

    if (rc != LICENSE_OK || !allowed) {
        fprintf(stderr, "License DENIED (rc=%d)\n", rc);
        return 1;
    }
    printf("License ALLOWED.\n");
    return 0;
}
