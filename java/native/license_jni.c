/*
 * Thin C99 JNI bridge for io.licensesdk.NativeBridge -> include/license.h (C ABI v2).
 * Zero third-party dependencies; compatible with Java 11 / 17 / 21+.
 */

#include <jni.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "license.h"

static void throw_license_exception(JNIEnv* env, int32_t code, uint64_t handle, const char* op) {
    jclass cls = (*env)->FindClass(env, "io/licensesdk/LicenseException");
    if (cls == NULL) {
        return;
    }
    jmethodID ctor = (*env)->GetMethodID(env, cls, "<init>", "(ILjava/lang/String;)V");
    if (ctor == NULL) {
        return;
    }
    char* err = license_last_error(handle);
    const char* msg_c = (err != NULL && err[0] != '\0') ? err : op;
    jstring jmsg = (*env)->NewStringUTF(env, msg_c ? msg_c : "license sdk error");
    if (err != NULL) {
        license_free(err);
    }
    jobject ex = (*env)->NewObject(env, cls, ctor, (jint)code, jmsg);
    if (ex != NULL) {
        (*env)->Throw(env, (jthrowable)ex);
    }
}

static jstring take_jstring(JNIEnv* env, char* raw) {
    if (raw == NULL) {
        return NULL;
    }
    jstring out = (*env)->NewStringUTF(env, raw);
    license_free(raw);
    return out;
}

static const char* get_opt_utf(JNIEnv* env, jstring s) {
    if (s == NULL) {
        return NULL;
    }
    return (*env)->GetStringUTFChars(env, s, NULL);
}

static void release_opt_utf(JNIEnv* env, jstring s, const char* c) {
    if (s != NULL && c != NULL) {
        (*env)->ReleaseStringUTFChars(env, s, c);
    }
}

JNIEXPORT jint JNICALL Java_io_licensesdk_NativeBridge_abiVersion(JNIEnv* env, jclass cls) {
    (void)env;
    (void)cls;
    return (jint)license_abi_version();
}

JNIEXPORT jlong JNICALL Java_io_licensesdk_NativeBridge_appCreate(
    JNIEnv* env,
    jclass cls,
    jstring profile,
    jstring dataDir,
    jboolean disablePersistence,
    jstring endpointOverride,
    jboolean overrideEndpoint,
    jstring appId,
    jstring appVersion,
    jstring environment,
    jint deviceModel
) {
    (void)cls;
    const char* c_profile = get_opt_utf(env, profile);
    const char* c_data_dir = get_opt_utf(env, dataDir);
    const char* c_endpoint = get_opt_utf(env, endpointOverride);
    const char* c_app_id = get_opt_utf(env, appId);
    const char* c_app_ver = get_opt_utf(env, appVersion);
    const char* c_env = get_opt_utf(env, environment);

    license_app_options_t opts;
    memset(&opts, 0, sizeof(opts));
    opts.abi_version = LICENSE_ABI_VERSION;
    opts.struct_size = (uint32_t)sizeof(license_app_options_t);
    opts.profile = c_profile;
    opts.data_dir = c_data_dir;
    opts.disable_persistence = disablePersistence ? 1 : 0;
    opts.endpoint_override = c_endpoint;
    opts.override_endpoint = overrideEndpoint ? 1 : 0;
    opts.app_id = c_app_id;
    opts.app_version = c_app_ver;
    opts.environment = c_env;
    opts.device_model = (int32_t)deviceModel;

    uint64_t handle = 0;
    int32_t rc = license_app_create(&opts, &handle);

    release_opt_utf(env, profile, c_profile);
    release_opt_utf(env, dataDir, c_data_dir);
    release_opt_utf(env, endpointOverride, c_endpoint);
    release_opt_utf(env, appId, c_app_id);
    release_opt_utf(env, appVersion, c_app_ver);
    release_opt_utf(env, environment, c_env);

    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, 0, "license_app_create failed");
        return 0;
    }
    return (jlong)handle;
}

JNIEXPORT void JNICALL Java_io_licensesdk_NativeBridge_appDestroy(JNIEnv* env, jclass cls, jlong app) {
    (void)cls;
    int32_t rc = license_app_destroy((uint64_t)app);
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, 0, "license_app_destroy failed");
    }
}

JNIEXPORT jstring JNICALL Java_io_licensesdk_NativeBridge_appGetDataDir(JNIEnv* env, jclass cls, jlong app) {
    (void)cls;
    char* out = NULL;
    int32_t rc = license_app_get_data_dir((uint64_t)app, &out);
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, (uint64_t)app, "license_app_get_data_dir failed");
        return NULL;
    }
    return take_jstring(env, out);
}

JNIEXPORT jstring JNICALL Java_io_licensesdk_NativeBridge_appGetFingerprint(JNIEnv* env, jclass cls, jlong app) {
    (void)cls;
    char* out = NULL;
    int32_t rc = license_app_get_fingerprint((uint64_t)app, &out);
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, (uint64_t)app, "license_app_get_fingerprint failed");
        return NULL;
    }
    return take_jstring(env, out);
}

JNIEXPORT jboolean JNICALL Java_io_licensesdk_NativeBridge_appHasSavedCredential(JNIEnv* env, jclass cls, jlong app) {
    (void)cls;
    int32_t exists = 0;
    int32_t rc = license_app_has_saved_credential((uint64_t)app, &exists);
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, (uint64_t)app, "license_app_has_saved_credential failed");
        return JNI_FALSE;
    }
    return exists != 0 ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jstring JNICALL Java_io_licensesdk_NativeBridge_appActivate(JNIEnv* env, jclass cls, jlong app, jstring cdkey) {
    (void)cls;
    const char* c_cdkey = get_opt_utf(env, cdkey);
    char* out = NULL;
    int32_t rc = license_app_activate((uint64_t)app, c_cdkey, &out);
    release_opt_utf(env, cdkey, c_cdkey);
    if (rc != LICENSE_OK) {
        if (out != NULL) license_free(out);
        throw_license_exception(env, rc, (uint64_t)app, "license_app_activate failed");
        return NULL;
    }
    return take_jstring(env, out);
}

JNIEXPORT jstring JNICALL Java_io_licensesdk_NativeBridge_appExportOfflineRequest(
    JNIEnv* env, jclass cls, jlong app, jstring cdkey, jint licensedModel
) {
    (void)cls;
    const char* c_cdkey = get_opt_utf(env, cdkey);
    char* out = NULL;
    int32_t rc = license_app_export_offline_request((uint64_t)app, c_cdkey, (int32_t)licensedModel, &out);
    release_opt_utf(env, cdkey, c_cdkey);
    if (rc != LICENSE_OK) {
        if (out != NULL) license_free(out);
        throw_license_exception(env, rc, (uint64_t)app, "license_app_export_offline_request failed");
        return NULL;
    }
    return take_jstring(env, out);
}

JNIEXPORT jlong JNICALL Java_io_licensesdk_NativeBridge_appImportCredential(
    JNIEnv* env, jclass cls, jlong app, jbyteArray data
) {
    (void)cls;
    if (data == NULL) {
        throw_license_exception(env, LICENSE_ERR_INVALID_ARG, (uint64_t)app, "credential bytes required");
        return 0;
    }
    jsize len = (*env)->GetArrayLength(env, data);
    jbyte* ptr = (*env)->GetByteArrayElements(env, data, NULL);
    uint64_t res = 0;
    int32_t rc = license_app_import_credential((uint64_t)app, (const uint8_t*)ptr, (uint32_t)len, &res);
    (*env)->ReleaseByteArrayElements(env, data, ptr, JNI_ABORT);
    if (rc != LICENSE_OK) {
        if (res != 0) license_result_destroy(res);
        throw_license_exception(env, rc, (uint64_t)app, "license_app_import_credential failed");
        return 0;
    }
    return (jlong)res;
}

JNIEXPORT void JNICALL Java_io_licensesdk_NativeBridge_appImportTrustPackage(
    JNIEnv* env, jclass cls, jlong app, jbyteArray jsonData
) {
    (void)cls;
    if (jsonData == NULL) {
        throw_license_exception(env, LICENSE_ERR_INVALID_ARG, (uint64_t)app, "trust package json required");
        return;
    }
    jsize len = (*env)->GetArrayLength(env, jsonData);
    jbyte* ptr = (*env)->GetByteArrayElements(env, jsonData, NULL);
    int32_t rc = license_app_import_trust_package((uint64_t)app, (const uint8_t*)ptr, (uint32_t)len);
    (*env)->ReleaseByteArrayElements(env, jsonData, ptr, JNI_ABORT);
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, (uint64_t)app, "license_app_import_trust_package failed");
    }
}

JNIEXPORT jlong JNICALL Java_io_licensesdk_NativeBridge_appSyncTrustPackage(JNIEnv* env, jclass cls, jlong app) {
    (void)cls;
    uint64_t ver = 0;
    int32_t rc = license_app_sync_trust_package((uint64_t)app, &ver);
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, (uint64_t)app, "license_app_sync_trust_package failed");
        return 0;
    }
    return (jlong)ver;
}

JNIEXPORT jlong JNICALL Java_io_licensesdk_NativeBridge_appVerify(
    JNIEnv* env, jclass cls, jlong app, jbyteArray credential
) {
    (void)cls;
    if (credential == NULL) {
        throw_license_exception(env, LICENSE_ERR_INVALID_ARG, (uint64_t)app, "credential bytes required");
        return 0;
    }
    jsize len = (*env)->GetArrayLength(env, credential);
    jbyte* ptr = (*env)->GetByteArrayElements(env, credential, NULL);
    uint64_t res = 0;
    int32_t rc = license_app_verify((uint64_t)app, (const uint8_t*)ptr, (uint32_t)len, &res);
    (*env)->ReleaseByteArrayElements(env, credential, ptr, JNI_ABORT);
    if (rc != LICENSE_OK) {
        if (res != 0) license_result_destroy(res);
        throw_license_exception(env, rc, (uint64_t)app, "license_app_verify failed");
        return 0;
    }
    return (jlong)res;
}

JNIEXPORT jlong JNICALL Java_io_licensesdk_NativeBridge_appVerifyFile(
    JNIEnv* env, jclass cls, jlong app, jstring path
) {
    (void)cls;
    const char* c_path = get_opt_utf(env, path);
    uint64_t res = 0;
    int32_t rc = license_app_verify_file((uint64_t)app, c_path, &res);
    release_opt_utf(env, path, c_path);
    if (rc != LICENSE_OK) {
        if (res != 0) license_result_destroy(res);
        throw_license_exception(env, rc, (uint64_t)app, "license_app_verify_file failed");
        return 0;
    }
    return (jlong)res;
}

JNIEXPORT jlong JNICALL Java_io_licensesdk_NativeBridge_appVerifySaved(JNIEnv* env, jclass cls, jlong app) {
    (void)cls;
    uint64_t res = 0;
    int32_t rc = license_app_verify_saved((uint64_t)app, &res);
    if (rc != LICENSE_OK) {
        if (res != 0) license_result_destroy(res);
        throw_license_exception(env, rc, (uint64_t)app, "license_app_verify_saved failed");
        return 0;
    }
    return (jlong)res;
}

JNIEXPORT void JNICALL Java_io_licensesdk_NativeBridge_resultDestroy(JNIEnv* env, jclass cls, jlong res) {
    (void)cls;
    int32_t rc = license_result_destroy((uint64_t)res);
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, 0, "license_result_destroy failed");
    }
}

JNIEXPORT jlong JNICALL Java_io_licensesdk_NativeBridge_resultRevalidate(JNIEnv* env, jclass cls, jlong res) {
    (void)cls;
    uint64_t next = 0;
    int32_t rc = license_result_revalidate((uint64_t)res, &next);
    if (rc != LICENSE_OK) {
        if (next != 0) license_result_destroy(next);
        throw_license_exception(env, rc, (uint64_t)res, "license_result_revalidate failed");
        return 0;
    }
    return (jlong)next;
}

JNIEXPORT jstring JNICALL Java_io_licensesdk_NativeBridge_resultGetSummaryJson(JNIEnv* env, jclass cls, jlong res) {
    (void)cls;
    char* out = NULL;
    int32_t rc = license_result_get_summary_json((uint64_t)res, &out);
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, (uint64_t)res, "license_result_get_summary_json failed");
        return NULL;
    }
    return take_jstring(env, out);
}

JNIEXPORT jboolean JNICALL Java_io_licensesdk_NativeBridge_resultIsAllowed(JNIEnv* env, jclass cls, jlong res) {
    (void)cls;
    int32_t allowed = 0;
    int32_t rc = license_result_is_allowed((uint64_t)res, &allowed);
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, (uint64_t)res, "license_result_is_allowed failed");
        return JNI_FALSE;
    }
    return allowed != 0 ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jint JNICALL Java_io_licensesdk_NativeBridge_resultGetStatusAndAction(JNIEnv* env, jclass cls, jlong res) {
    (void)cls;
    uint16_t status = 0;
    uint8_t action = 0;
    int32_t rc = license_result_get_status((uint64_t)res, &status, &action);
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, (uint64_t)res, "license_result_get_status failed");
        return 0;
    }
    return (jint)(((uint32_t)action << 16) | (uint32_t)status);
}

JNIEXPORT jboolean JNICALL Java_io_licensesdk_NativeBridge_resultHasFeature(
    JNIEnv* env, jclass cls, jlong res, jstring featureCode
) {
    (void)cls;
    const char* c_code = get_opt_utf(env, featureCode);
    int32_t has = 0;
    int32_t rc = license_result_has_feature((uint64_t)res, c_code, &has);
    release_opt_utf(env, featureCode, c_code);
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, (uint64_t)res, "license_result_has_feature failed");
        return JNI_FALSE;
    }
    return has != 0 ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jstring JNICALL Java_io_licensesdk_NativeBridge_resultGetMetadata(
    JNIEnv* env, jclass cls, jlong res, jstring key
) {
    (void)cls;
    const char* c_key = get_opt_utf(env, key);
    char* out = NULL;
    int32_t rc = license_result_get_metadata((uint64_t)res, c_key, &out);
    release_opt_utf(env, key, c_key);
    if (rc == LICENSE_ERR_NOT_FOUND) {
        return NULL;
    }
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, (uint64_t)res, "license_result_get_metadata failed");
        return NULL;
    }
    return take_jstring(env, out);
}

JNIEXPORT jstring JNICALL Java_io_licensesdk_NativeBridge_resultGetPlatformMetadata(
    JNIEnv* env, jclass cls, jlong res, jstring key
) {
    (void)cls;
    const char* c_key = get_opt_utf(env, key);
    char* out = NULL;
    int32_t rc = license_result_get_platform_metadata((uint64_t)res, c_key, &out);
    release_opt_utf(env, key, c_key);
    if (rc == LICENSE_ERR_NOT_FOUND) {
        return NULL;
    }
    if (rc != LICENSE_OK) {
        throw_license_exception(env, rc, (uint64_t)res, "license_result_get_platform_metadata failed");
        return NULL;
    }
    return take_jstring(env, out);
}
