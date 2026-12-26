# License SDK C ABI v2 与多语言客户端接入指南

本文档定义 License SDK 面向外部客户端分发的 **C ABI v2** 冻结接口规范（24 个 `LICENSE_API` 符号），以及 **C99 / C++17 / Python 3 / Java (JNI) / Go (0-CGO)** 五语言客户端 SDK 的构建、验证与公开仓库导出流程。

## 1. 架构原则

- **唯一真源**：所有密码学验签（RSA-PSS / 3 级 & 4 级 OEM Sub-CA X.509 证书链）、硬件指纹 v4 采集、防回拨签名租约与策略引擎均保留在 Go Core，通过 `abi/` 编译为跨平台原生动态库（`liblicense.so` / `liblicense.dylib` / `license_x64.dll`）。
- **ABI 稳定性**：`LICENSE_ABI_VERSION = 2u`；公开结构体 `license_app_options_t` 强制携带 `abi_version` 与 `struct_size`，后续演进只允许尾部追加字段。
- **内存与 Panic 隔离**：绝不向外部语言暴露 Go 指针、slice 或 map；所有导出函数带 `defer recover()` 保护，绝不因 SDK 内部异常导致宿主进程崩溃；所有 SDK 分配的 UTF-8 字符串统一由调用方通过 `license_free()` 释放。
- **Fail-Closed**：当授权校验未通过（过期、吊销、签名无效等）时，所有功能开关与业务参数查询均返回未命中/默认值，仅通过 `summary_json` 中的 `claims_unverified` 提供只读续期展示字段。

## 2. C ABI v2 符号清单（24 符号）

### A. 版本、内存与诊断
- `uint32_t license_abi_version(void)` — 返回 `2`
- `void license_free(void* ptr)` — 释放 SDK 返回的堆字符串
- `char* license_last_error(uint64_t handle)` — 查询句柄最近一次错误（传 `0` 查询全局最近错误）

### B. 应用生命周期与设备指纹
- `int32_t license_app_create(const license_app_options_t* opts, uint64_t* out_app)`
- `int32_t license_app_destroy(uint64_t app)`
- `int32_t license_app_get_data_dir(uint64_t app, char** out_dir)`
- `int32_t license_app_get_fingerprint(uint64_t app, char** out_fingerprint_hex)`
- `int32_t license_app_has_saved_credential(uint64_t app, int32_t* out_exists)`

### C. 在线激活、离线申请、凭证导入与信任包热更新
- `int32_t license_app_activate(uint64_t app, const char* cdkey, char** out_credential)`
- `int32_t license_app_export_offline_request(uint64_t app, const char* cdkey_or_null, int32_t licensed_model, char** out_lcq2)`
- `int32_t license_app_import_credential(uint64_t app, const uint8_t* data, uint32_t data_len, uint64_t* out_result)`
- `int32_t license_app_import_trust_package(uint64_t app, const uint8_t* json_data, uint32_t json_len)`
- `int32_t license_app_sync_trust_package(uint64_t app, uint64_t* out_version)`

### D. 凭证验证
- `int32_t license_app_verify(uint64_t app, const uint8_t* credential, uint32_t credential_len, uint64_t* out_result)`
- `int32_t license_app_verify_file(uint64_t app, const char* path, uint64_t* out_result)`
- `int32_t license_app_verify_saved(uint64_t app, uint64_t* out_result)`

### E. 验证结果与 Fail-Closed 权益读取
- `int32_t license_result_destroy(uint64_t result)`
- `int32_t license_result_revalidate(uint64_t result, uint64_t* out_new_result)`
- `int32_t license_result_get_summary_json(uint64_t result, char** out_json)`
- `int32_t license_result_is_allowed(uint64_t result, int32_t* out_allowed)`
- `int32_t license_result_get_status(uint64_t result, uint16_t* out_status, uint8_t* out_action)`
- `int32_t license_result_has_feature(uint64_t result, const char* feature_code, int32_t* out_has)`
- `int32_t license_result_get_metadata(uint64_t result, const char* key, char** out_value)`
- `int32_t license_result_get_platform_metadata(uint64_t result, const char* key, char** out_value)`

## 3. 错误码约定

| 常量 | 数值 | 含义 |
| :--- | :---: | :--- |
| `LICENSE_OK` | `0` | 成功 |
| `LICENSE_ERR_INVALID_ARG` | `-1` | 参数为空或非法 |
| `LICENSE_ERR_INVALID_HANDLE` | `-2` | 句柄无效或已销毁 |
| `LICENSE_ERR_ABI_MISMATCH` | `-3` | `abi_version` 或 `struct_size` 不匹配 |
| `LICENSE_ERR_INVALID_PROFILE` | `-10` | `LCP2` 配置串无效 |
| `LICENSE_ERR_NO_CREDENTIAL` | `-11` | 本地尚无已保存凭证 |
| `LICENSE_ERR_INVALID_CREDENTIAL` | `-12` | 凭证损坏、产品不匹配或证书无效 |
| `LICENSE_ERR_INVALID_SIGNATURE` | `-13` | 签名验证失败 |
| `LICENSE_ERR_EXPIRED` | `-14` | 授权已过期 |
| `LICENSE_ERR_REVOKED` | `-15` | 单证或签发者已吊销 |
| `LICENSE_ERR_POLICY_DENIED` | `-16` | 策略拒绝（含防降级拦截） |
| `LICENSE_ERR_FINGERPRINT` | `-17` | 设备指纹采集失败 |
| `LICENSE_ERR_INVALID_CDKEY` | `-18` | CD-Key 格式或校验失败 |
| `LICENSE_ERR_NETWORK` | `-20` | 网络错误 |
| `LICENSE_ERR_PERSIST` | `-21` | 本地读写失败 |
| `LICENSE_ERR_NOT_FOUND` | `-40` | 元数据 Key 不存在或结果未授权 |
| `LICENSE_ERR_INTERNAL` | `-99` | 内部异常（含已捕获 panic） |

## 4. 本地构建与五语言 E2E 验收

```bash
# 构建当前平台 C ABI 动态库
make build-abi

# 运行 24 符号一致性门禁
make verify-parity

# 运行全套五语言真机 E2E（C99 / C++17 / Python 3 / Java JNI / Go 0-CGO）
make test-e2e

# 打包当前及已交叉编译平台的 Release 归档 + SHA256SUMS.txt
./scripts/package_sdk.sh v2.0.0
```

## 5. 发布与集成方式（GitHub 公开客户端 SDK）

客户端绑定与预编译原生库公开发布在 [https://github.com/jmuerlab/license-sdk](https://github.com/jmuerlab/license-sdk)：

- **源码绑定**：`abi/`（C99 头文件与 CMake）、`cpp/`（C++17 Header-only）、`python/`（Python 3 `ctypes`）、`java/`（Java 11+ JNI）、`go/`（Go 0-CGO 模块 `github.com/jmuerlab/license-sdk/go`）。
- **预编译原生动态库**：在 [GitHub Releases](https://github.com/jmuerlab/license-sdk/releases) 分发 `linux-amd64`、Windows `x64`/`x86`（含 MSVC `.def`/`.lib`）及 `SHA256SUMS.txt`；默认分支每次合入自动更新 `latest` 预发布版本，版本 Tag（`vX.Y.Z`）自动发布正式 Release。
- **手工同步命令**（维护者使用）：

```bash
./scripts/export_public_sdk.sh /path/to/license-sdk-github-checkout
```
