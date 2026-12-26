# JmuerLab License SDK

[![C ABI](https://img.shields.io/badge/C%20ABI-v2%20(24%20Symbols)-blue)](#支持语言矩阵)
[![Wrapper License](https://img.shields.io/badge/SDK%20Wrappers-MIT-green)](./LICENSE)
[![Releases](https://img.shields.io/github/v/release/jmuerlab/license-sdk?include_prereleases&label=Native%20Binaries)](https://github.com/jmuerlab/license-sdk/releases)

**JmuerLab License SDK** 是面向桌面应用、工业上位机、边缘网关与企业软件的跨平台多语言客户端授权 SDK。

底层由高性能 Go 授权引擎编译为原生 **C ABI v2 动态库**（Linux `.so`、Windows x64/x86 `.dll` + MSVC `.lib`/`.def`、macOS `.dylib`），本仓库公开发布 **24 符号冻结 C ABI v2 头文件** 及 **C99 / C++17 / Python 3 / Java 11+ / Go (0-CGO)** 官方客户端绑定、完整接入示例与验收测试。

> 关于开源绑定代码与预编译原生动态库的许可边界，请参阅 [LICENSE](./LICENSE) 与 [LICENSE-RUNTIME.md](./LICENSE-RUNTIME.md)。

---

## 核心特性

- **单串极简接入（`LCP2`）**：只需在代码中配置从授权控制台导出的单条 `LCP2.` 字符串（仅含产品级 App CA 公钥与基础策略，不含平台根 CA 与任何私钥），进程启动时仅在内存解析、不落盘。
- **在线激活 & 纯离线验签统一入口**：支持在线 CD-Key 激活、离线加密申请（`LCQ2`）导出、Compact Base62（`LCL2`）与 X.509 证书链验签。
- **四级 OEM Sub-CA 单证合一**：支持 `Platform Root CA → App CA → OEM Sub-CA → End-User Leaf` 四级证书链自动验权、平台功能自动继承、权限/配额防越权收窄，以及 `PlatformString` 平台元数据查询。
- **跨平台硬件指纹 v4**：内置零外部命令行调用的硬件指纹采集，客户端直接展示供离线绑定签发。
- **单证热吊销（CRL）与严格 Fail-Closed**：支持离线导入或在线同步新版签名信任包（TrustPackage），单证吊销即时生效；授权拒绝状态下所有权益查询自动降级为 `false` / 默认值，且 SDK 永不因内部异常崩溃宿主进程。
- **Go 接入方零 CGO 依赖**：`go/` 模块基于 `purego` 动态加载原生库，外部 Go 项目在 `CGO_ENABLED=0` 下即可跨平台编译，无需安装 GCC / MinGW / Xcode。

---

## 支持语言矩阵

| 语言 | 目录 | 目标运行时 / 工具链 | 第三方依赖 |
| :--- | :--- | :--- | :---: |
| **C99 原生 ABI** | [`abi/`](./abi/) | GCC / Clang / MSVC（24 符号冻结头文件 `abi/include/license.h`） | 零依赖 |
| **C++17** | [`cpp/`](./cpp/) | Header-only RAII（`cpp/include/license_sdk.hpp` + CMake） | 零依赖 |
| **Python 3** | [`python/`](./python/) | Python 3.9+（标准库 `ctypes`） | 零依赖 |
| **Java** | [`java/`](./java/) | Java 11 / 17 / 21 LTS（零外部 JAR，轻量 C99 JNI 桥接） | 零依赖 |
| **Go (0-CGO)** | [`go/`](./go/) | Go 1.25+（`CGO_ENABLED=0` 跨平台编译，`purego` 动态加载） | 仅 `purego` |

---

## 第一步：下载预编译原生动态库

从 [GitHub Releases](https://github.com/jmuerlab/license-sdk/releases) 下载对应平台的原生压缩包并解压到项目根目录的 `native/` 目录（或可执行文件同目录），也可通过环境变量 `LICENSE_SDK_LIB` 指定动态库绝对路径：

| 平台 | Release 产物 | 包含文件 |
| :--- | :--- | :--- |
| **Linux x86_64** | `license-sdk-<tag>-linux-amd64.tar.gz` | `liblicense.so`、`license.h` |
| **Windows x64** | `license-sdk-<tag>-windows-amd64.zip` | `license_x64.dll`、`license_x64.lib`、`license_x64.def`、`license.h` |
| **Windows x86** | `license-sdk-<tag>-windows-386.zip` | `license_x86.dll`、`license_x86.lib`、`license_x86.def`、`license.h` |
| **macOS arm64** | `license-sdk-<tag>-darwin-arm64.tar.gz` | `liblicense.dylib`、`license.h`（如有发布） |

每个 Release 均附带 `SHA256SUMS.txt` 供校验完整性。详细部署说明见 [native/README.md](./native/README.md)。

---

## 第二步：5 分钟快速接入

### Go（0-CGO，`CGO_ENABLED=0`）

```bash
go get github.com/jmuerlab/license-sdk/go@latest
```

```go
package main

import (
    "fmt"
    "os"

    licensesdk "github.com/jmuerlab/license-sdk/go"
)

func main() {
    profile, _ := os.ReadFile("profile.lcp2")
    app, err := licensesdk.NewApp(
        string(profile),
        licensesdk.WithEndpoint(""), // 纯离线模式；如需在线激活/同步可移除此项
        licensesdk.WithAppMeta(licensesdk.AppMeta{AppID: "my-app", Version: "1.0.0"}),
    )
    if err != nil {
        panic(err)
    }
    defer app.Close()

    fp, _ := app.DeviceFingerprint()
    fmt.Println("Device Fingerprint:", fp)

    res, err := app.VerifyFile("license.pem")
    if err != nil {
        panic(err)
    }
    defer res.Close()

    if !res.Allowed() {
        fmt.Println("License denied:", res.Status(), res.Action())
        return
    }
    fmt.Println("Allowed! Tier:", res.String("tier", "standard"), "MaxNodes:", res.Int("max_nodes", 0))
    if del := res.Delegation(); del != nil {
        fmt.Println("OEM:", del.OEMID, "PlatformEdition:", res.PlatformString("platform_edition", ""))
    }
}
```

### Python 3（零依赖 `ctypes`）

```bash
pip install "git+https://github.com/jmuerlab/license-sdk.git#subdirectory=python"
```

```python
from pathlib import Path
from licensesdk import LicenseApp

profile = Path("profile.lcp2").read_text(encoding="utf-8").strip()

with LicenseApp(profile) as app:
    print("Device Fingerprint:", app.device_fingerprint())
    with app.verify_file("license.pem") as res:
        if not res.allowed:
            raise SystemExit(f"Denied: {res.status.name}")
        print("Tier:", res.get_str("tier", "standard"))
        print("MaxNodes:", res.get_int("max_nodes", 0))
        if res.delegation:
            print("OEM:", res.delegation.oem_id, "Edition:", res.get_platform_str("platform_edition"))
```

> 默认仅在需要持久化已激活凭证或防回拨租约时使用 `<可执行文件同目录>/.license`（`LCP2.` 应用配置本身永远只在内存解析、不落盘）；在只读容器等场景可传 `disable_persistence=True`（Go 为 `WithDataDir("")`）强制完全零落盘。

### C++17（Header-only RAII）

直接引入 [`abi/include/license.h`](./abi/include/license.h) 与 [`cpp/include/license_sdk.hpp`](./cpp/include/license_sdk.hpp) 并链接 `liblicense`：

```cpp
#include "license_sdk.hpp"
#include <iostream>

int main() {
    license_sdk::AppOptions opts;
    opts.profile = "LCP2....";

    license_sdk::LicenseApp app(opts);
    std::cout << "Fingerprint: " << app.DeviceFingerprint() << "\n";

    auto res = app.VerifyFile("license.pem");
    if (!res.Allowed()) {
        std::cerr << "Denied status=" << static_cast<int>(res.Status()) << "\n";
        return 1;
    }
    std::cout << "Tier=" << res.GetString("tier", "standard")
              << " MaxNodes=" << res.GetInt("max_nodes", 0) << "\n";
}
```

### C99（原生 C ABI v2）

参考 [`abi/examples/basic_verify.c`](./abi/examples/basic_verify.c) 与 [`abi/CMakeLists.txt`](./abi/CMakeLists.txt)。

### Java 11+（零依赖 JNI）

参考 [`java/README.md`](./java/README.md) 与 [`java/src/main/java/io/licensesdk/examples/BasicVerifyExample.java`](./java/src/main/java/io/licensesdk/examples/BasicVerifyExample.java)。

---

## 仓库目录结构

```text
license-sdk/
├── abi/            # C ABI v2 冻结头文件 (include/license.h)、CMake、C99 示例与 E2E
├── cpp/            # C++17 Header-only RAII SDK (include/license_sdk.hpp)、CMake 与 E2E
├── python/         # Python 3 零依赖 ctypes SDK (pyproject.toml + licensesdk/)
├── java/           # Java 11+ 零依赖 JNI SDK (pom.xml + native/license_jni.c + io.licensesdk)
├── go/             # Go 0-CGO purego 客户端 SDK (github.com/jmuerlab/license-sdk/go)
├── native/         # 预编译原生动态库放置说明 (从 GitHub Releases 下载)
├── docs/           # C ABI v2 契约、数据结构与全语言接入指南 (C_ABI_AND_BINDINGS.md)
├── LICENSE         # MIT 开源许可（适用于本仓库绑定源码与文档）
├── LICENSE-RUNTIME.md  # 原生动态库许可边界说明
└── CHANGELOG.md    # 版本变更记录
```

## 文档索引

- 完整 C ABI v2 符号契约、JSON 摘要结构、错误处理与发布集成指南：[docs/C_ABI_AND_BINDINGS.md](./docs/C_ABI_AND_BINDINGS.md)
- 各语言详细说明：[Python](./python/README.md) · [Java](./java/README.md) · [Go (0-CGO)](./go/README.md) · [原生库部署](./native/README.md)
- 版本发布日志：[CHANGELOG.md](./CHANGELOG.md)
