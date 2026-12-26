<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="./docs/brand/icons/logo-horizontal-dark.svg" />
    <img alt="FUXI LICENSE — 伏犀云商业软件授权客户端 SDK" src="./docs/brand/icons/logo-horizontal-light.svg" width="520" />
  </picture>
</p>

<p align="center">
  <a href="#支持语言矩阵"><img alt="C ABI v2" src="https://img.shields.io/badge/C%20ABI-v2%20%2824%20Symbols%29-2574FF" /></a>
  <a href="./LICENSE"><img alt="SDK Wrappers MIT" src="https://img.shields.io/badge/SDK%20Wrappers-MIT-10B981" /></a>
  <a href="https://fuxi.jmuer.cn/#/licensecenter/overview"><img alt="伏犀云控制台" src="https://img.shields.io/badge/控制台-伏犀云%20Fuxi%20Cloud-0EA5E9" /></a>
  <a href="https://github.com/jmuerlab/license-sdk/releases"><img alt="Native Binaries" src="https://img.shields.io/github/v/release/jmuerlab/license-sdk?include_prereleases&label=Native%20Binaries&color=0F172A" /></a>
</p>

# FUXI LICENSE SDK — 伏犀云商业软件授权客户端 SDK

**[伏犀云 · 授权中心（Fuxi License Center）](https://fuxi.jmuer.cn/#/licensecenter/overview)** 是面向工业软件、设备上位机、边缘网关、AI 本地应用与私有化企业软件的一站式商业授权管理平台。

本仓库是伏犀云授权中心的官方 **多语言客户端 SDK**，底层由高安全 Go 授权核心编译为跨平台原生 **C ABI v2 动态库**（Linux `.so`、Windows x64/x86 `.dll` + MSVC `.lib`/`.def`、macOS `.dylib`），对外开源 **24 符号冻结 C ABI 头文件** 与 **C99 / C++17 / Python 3 / Java 11+ / Go (0-CGO)** 官方客户端绑定，帮助研发团队 **15 分钟为商业软件装上工业级、防破解、支持纯离线与 OEM 二次分销的完整授权体系**。

> **立即体验控制台**：访问 **[伏犀云授权中心（https://fuxi.jmuer.cn）](https://fuxi.jmuer.cn/#/licensecenter/overview)** 创建应用、配置授权策略与一键复制 `LCP2.` 接入串。
>
> 关于开源绑定代码与预编译原生动态库的许可边界，请参阅 [LICENSE](./LICENSE) 与 [LICENSE-RUNTIME.md](./LICENSE-RUNTIME.md)。

---

## 我们解决什么问题？

软件产品走向商业化交付（尤其是 **工业现场 / 私有化部署 / 设备随硬件出货 / OEM 渠道分销**）时，研发团队往往会踩进以下 5 类典型深坑：

| 业务痛点 | 传统土办法的问题 | JmuerLab License SDK 的解决方案 |
| :--- | :--- | :--- |
| **1. 涉密/断网现场无法联网验权** | 强依赖 SaaS 在线校验，进入晶圆厂、能源、军工、政企纯内网后直接不可用 | **原生纯离线非对称验签**（RSA-PSS-SHA256）：支持紧凑 Base62 密钥（`LCL2`）与标准 X.509 证书链，零外联即可完整校验有效期、功能点与业务配额 |
| **2. 授权文件被复制漂移、改系统时间破解** | 明文 JSON / 简单哈希一改就过；换一台机器直接拷走继续用；调慢系统时钟永久白嫖 | **跨平台硬件指纹 v4**（纯底层采集、零外部命令）锁定设备 + **防回拨签名租约（`LCR1`）** 拦截系统时钟回拨 + **严格 Fail-Closed** 防绕过 |
| **3. 多语言研发团队各自造轮子** | C++ 上位机、Python 算法服务、Java 业务后台、Go 边缘网关各自写一套验签，规则不统一、漏洞百出 | **一套原生 C ABI v2 内核驱动 5 种语言**：核心密码学与策略 100% 统一在闭源原生库内，Go 接入方通过 `purego` 做到 **0-CGO 跨平台编译** |
| **4. OEM 二次开发与渠道转授权失控** | 平台软件买断给设备厂商后，厂商二开打包再卖给终端客户；既无法限制厂商超配额/越权开功能，又没法让厂商自主发证 | **四级 OEM Sub-CA 单证合一证书链**（`Platform Root → App CA → OEM Sub-CA → Leaf`）：厂商可独立向终端发证，SDK 自动执行平台功能继承与配额防越权收窄 |
| **5. 私钥管理危险、接入繁琐、单证泄露无法吊销** | 手动维护多套 PEM 公私钥极易把签发私钥误打包进客户端；凭证泄露后只能等过期 | **控制台托管全部私钥，单条 `LCP2.` 配置串即插即用**（进程启动仅内存解析、不落盘，不含根 CA/私钥）；支持离线/在线导入 **CRL 信任包** 即时吊销单证 |

---

## 产品工作原理与协同闭环

```mermaid
flowchart LR
    subgraph Fuxi["伏犀云授权中心 (fuxi.jmuer.cn)"]
        A["1. 创建应用与授权策略\n在线/离线 · 绑定规则 · 功能与参数"] --> B["2. 一键复制 LCP2 配置串\n仅含应用级 CA 公钥与策略 (零私钥)"]
        A --> C["3. 签发授权凭证 / 激活码\nLCL2 密钥 · X.509 证书 · 永久买断(2100)"]
    end

    subgraph App["您的商业软件 (C / C++ / Python / Java / Go)"]
        D["嵌入 LCP2 字符串\n启动仅内存解析 · 绝不落盘"] --> E["调用 License SDK\n设备指纹 v4 · 在线激活 · 离线验签"]
        E --> F["获取可信授权结果\nAllowed · HasFeature · String/Int/Bool · OEM PlatformMeta"]
    end

    B -- "复制 1 行配置串写入代码" --> D
    C -- "在线激活 或 离线交付凭证文件" --> E
    E -. "可选：在线启动上报 / CRL 热更新" .-> Fuxi
```

---

## 伏犀云授权中心实景一览

登录 **[伏犀云控制台（https://fuxi.jmuer.cn）](https://fuxi.jmuer.cn/#/licensecenter/overview)** 即可在可视化界面完成从应用建模、策略配置、SDK 接入到客户发证与运营监控的全生命周期管理：

### 1. 应用授权策略配置（[前往授权产品](https://fuxi.jmuer.cn/#/licensecenter/products)）

按产品维度灵活配置激活方式（在线 / 离线）、凭证形态（紧凑密钥 / X.509 证书）、设备指纹 / 型号 / 企业绑定策略、离线宽限期与超期降级动作，并支持配置自定义功能目录、业务参数 Schema、交付消息触达与 **OEM 委托授权**。

![伏犀云授权中心 - 应用授权模式与策略配置](./docs/images/fuxi-product-policy.png)

### 2. 密钥托管与单串 SDK 一键接入

所有签发私钥完全在伏犀云服务端加密托管；开发者只需在「**密钥与 SDK 接入**」页一键复制单条 `LCP2.` 配置串（并可随时轮换密钥、查看 CRL 吊销状态或直接复制按当前产品参数自动生成的接入代码），绝不暴露平台根 CA 或任何私钥。

![伏犀云授权中心 - 密钥托管与 LCP2 单串 SDK 接入](./docs/images/fuxi-sdk-integration.png)

### 3. 动态授权签发与实时声明预览

面向不同客户按需签发 **30 天 / 90 天 / 1 年 / 3 年 / 永久买断（2100）** 授权，支持导入客户导出的加密离线申请文件（`LCQ2`），自动适配当前产品的绑定规则、功能点与业务参数，并在右侧实时预览即将签名的权威授权声明。

![伏犀云授权中心 - 新建授权与声明预览](./docs/images/fuxi-issue-license.png)

### 4. 全局授权运营看板（[前往概览看板](https://fuxi.jmuer.cn/#/licensecenter/overview)）

实时掌握多应用授权总量、生效授权数、每日启动/激活趋势、异常拦截记录与 30 日内即将到期清单，帮助产品与交付团队及时跟进续费与风控治理。

![伏犀云授权中心 - 概览看板与异常趋势监控](./docs/images/fuxi-overview.png)

---

## 支持语言矩阵

所有语言均共享同一套 **24 符号 C ABI v2 原生动态库**，确保验签行为、错误码、Fail-Closed 策略与 OEM 代理语义 100% 一致：

| 语言 | 目录 | 目标运行时 / 工具链 | 第三方依赖 |
| :--- | :--- | :--- | :---: |
| **C99 原生 ABI** | [`abi/`](./abi/) | GCC / Clang / MSVC（24 符号冻结头文件 `abi/include/license.h`） | 零依赖 |
| **C++17** | [`cpp/`](./cpp/) | Header-only RAII（`cpp/include/license_sdk.hpp` + CMake） | 零依赖 |
| **Python 3** | [`python/`](./python/) | Python 3.9+（标准库 `ctypes`） | 零依赖 |
| **Java** | [`java/`](./java/) | Java 11 / 17 / 21 LTS（零外部 JAR，轻量 C99 JNI 桥接） | 零依赖 |
| **Go (0-CGO)** | [`go/`](./go/) | Go 1.25+（`CGO_ENABLED=0` 跨平台编译，`purego` 动态加载） | 仅 `purego` |

---

## 3 步快速接入（15 分钟跑通）

### 第 1 步：在伏犀云控制台获取 `LCP2.` 配置串

1. 打开 **[伏犀云授权中心 → 授权产品](https://fuxi.jmuer.cn/#/licensecenter/products)**，新建或选择一个应用；
2. 进入「**密钥与 SDK 接入**」标签页，点击「**复制配置串 (LCP2)**」；
3. 在「**新建授权**」中为测试环境签发一张凭证（`.cred` 或 `.pem`）。

### 第 2 步：下载对应平台预编译原生动态库

从 **[GitHub Releases](https://github.com/jmuerlab/license-sdk/releases)** 下载对应平台的原生压缩包并解压至 `./native/`（或可执行文件同目录），也可通过环境变量 `LICENSE_SDK_LIB` 指定动态库绝对路径：

| 平台 | Release 产物 | 包含文件 |
| :--- | :--- | :--- |
| **Linux x86_64** | `license-sdk-<tag>-linux-amd64.tar.gz` | `liblicense.so`、`license.h` |
| **Windows x64** | `license-sdk-<tag>-windows-amd64.zip` | `license_x64.dll`、`license_x64.lib`、`license_x64.def`、`license.h` |
| **Windows x86** | `license-sdk-<tag>-windows-386.zip` | `license_x86.dll`、`license_x86.lib`、`license_x86.def`、`license.h` |
| **macOS arm64** | `license-sdk-<tag>-darwin-arm64.tar.gz` | `liblicense.dylib`、`license.h`（如有发布） |

每个 Release 均附带 `SHA256SUMS.txt` 供校验完整性。详细下载脚本与库查找顺序见 [native/README.md](./native/README.md)。

### 第 3 步：在宿主代码中引入 SDK 并完成验权

#### Go（0-CGO，`CGO_ENABLED=0`，无需 C 编译器）

```bash
go get github.com/jmuerlab/license-sdk/go@latest
```

```go
package main

import (
    "fmt"

    licensesdk "github.com/jmuerlab/license-sdk/go"
)

// 从伏犀云控制台「密钥与 SDK 接入」复制的单条配置串（仅含应用公钥与策略，启动仅内存解析、绝不落盘）
const appProfile = "LCP2.<YOUR_APP_PROFILE_FROM_FUXI_CONSOLE>"

func main() {
    app, err := licensesdk.NewApp(
        appProfile,
        licensesdk.WithAppMeta(licensesdk.AppMeta{AppID: "my-app", Version: "1.0.0"}),
    )
    if err != nil {
        panic(err)
    }
    defer app.Close()

    // 1. 采集本机硬件指纹 v4（可在软件“关于/授权”页展示给客户，用于绑定签发）
    fp, _ := app.DeviceFingerprint()
    fmt.Println("Device Fingerprint:", fp)

    // 2. 验权（离线模式可用 VerifyFile / Verify；在线模式可用 Activate + VerifySaved）
    res, err := app.VerifyFile("license.pem")
    if err != nil {
        panic(err)
    }
    defer res.Close()

    if !res.Allowed() {
        fmt.Println("License denied:", res.Status(), res.Action())
        return
    }

    // 3. 读取签名保护的功能开关、业务配额与 OEM 平台元数据
    fmt.Println("Allowed! Tier:", res.String("tier", "standard"), "MaxNodes:", res.Int("max_nodes", 0))
    if res.HasFeature("pro_analytics") {
        fmt.Println("Pro analytics module enabled")
    }
    if del := res.Delegation(); del != nil {
        fmt.Println("OEM:", del.OEMID, "PlatformEdition:", res.PlatformString("platform_edition", ""))
    }
}
```

#### Python 3（零依赖 `ctypes`）

```bash
pip install "git+https://github.com/jmuerlab/license-sdk.git#subdirectory=python"
```

```python
from licensesdk import LicenseApp

APP_PROFILE = "LCP2.<YOUR_APP_PROFILE_FROM_FUXI_CONSOLE>"

with LicenseApp(APP_PROFILE) as app:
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

#### C++17（Header-only RAII）

直接引入 [`abi/include/license.h`](./abi/include/license.h) 与 [`cpp/include/license_sdk.hpp`](./cpp/include/license_sdk.hpp) 并链接 `liblicense`：

```cpp
#include "license_sdk.hpp"
#include <iostream>

int main() {
    license_sdk::AppOptions opts;
    opts.profile = "LCP2.<YOUR_APP_PROFILE_FROM_FUXI_CONSOLE>";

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

#### C99 与 Java 11+

- **C99**：参考 [`abi/examples/basic_verify.c`](./abi/examples/basic_verify.c) 与 [`abi/CMakeLists.txt`](./abi/CMakeLists.txt)。
- **Java 11+ (JNI)**：参考 [`java/README.md`](./java/README.md) 与 [`java/src/main/java/io/licensesdk/examples/BasicVerifyExample.java`](./java/src/main/java/io/licensesdk/examples/BasicVerifyExample.java)。

---

## 接入后达成的核心效果

| 维度 | 达成效果 |
| :--- | :--- |
| **安全防破解** | 非对称 RSA-PSS-SHA256 验签 + 硬件指纹 v4 + 防时钟回拨租约 + 单证 CRL 热吊销 + 拒绝态严格 Fail-Closed，杜绝明文改配置与复制漂移 |
| **宿主进程零风险** | 所有 C ABI 导出函数带 `recover` 异常隔离与不透明句柄设计，SDK 内部绝不引发宿主进程崩溃或 `os.Exit`，降级/只读/提示动作完全交由宿主平滑控制 |
| **交付灵活性** | 同一套接入代码无缝覆盖 **在线 CD-Key 激活**、**涉密断网纯离线签发**、**永久买断（2100）**、**按设备/型号/企业组合绑定** 以及 **OEM 四级渠道转授权** |
| **商业化变现能力** | 在控制台直接定义功能开关（`HasFeature`）与阶梯配额参数（`Int`/`Float`/`String`/`Bool`），无需发新包即可按客户合同灵活售卖基础版 / 专业版 / 企业版 |
| **全生命周期可视** | 配合 [伏犀云授权中心](https://fuxi.jmuer.cn/#/licensecenter/overview) 实时掌控客户激活、异常拦截与临期提醒，形成“发证 → 验权 → 续费 → 吊销”商业闭环 |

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
├── docs/           # C ABI v2 契约文档 (C_ABI_AND_BINDINGS.md) 与控制台截图 (images/)
├── LICENSE         # MIT 开源许可（适用于本仓库绑定源码与文档）
├── LICENSE-RUNTIME.md  # 原生动态库许可边界说明
└── CHANGELOG.md    # 版本变更记录
```

## 文档与链接

- **在线控制台**：[伏犀云授权中心（https://fuxi.jmuer.cn）](https://fuxi.jmuer.cn/#/licensecenter/overview)
- **原生库下载**：[GitHub Releases](https://github.com/jmuerlab/license-sdk/releases)
- **技术参考**：[C ABI v2 完整契约与多语言接入指南](./docs/C_ABI_AND_BINDINGS.md)
- **各语言手册**：[Python](./python/README.md) · [Java](./java/README.md) · [Go (0-CGO)](./go/README.md) · [原生库部署](./native/README.md) · [版本日志](./CHANGELOG.md)
