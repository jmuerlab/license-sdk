# 原生运行时与开源绑定许可边界说明 / Native Runtime & Wrapper License Notice

**简体中文** | [English](#english)

## 1. MIT 开源许可适用范围

本仓库中的 [MIT License](./LICENSE) 适用于 `jmuerlab/license-sdk` 内公开发布的全部客户端绑定源码、头文件与文档，包括：

- C ABI v2 头文件（`abi/include/license.h`）、CMake 配置与纯 C 示例/测试；
- C++17（`cpp/`）、Python 3（`python/`）、Java JNI（`java/`）与 Go 0-CGO（`go/`）客户端封装源码、示例与测试；
- 配套接入文档（`docs/`、`README.md`）。

您可以在商业或闭源应用软件中自由引用、修改与分发上述 MIT 开源绑定代码。

## 2. 闭源原生动态库（GitHub Releases）

通过 [GitHub Releases](https://github.com/jmuerlab/license-sdk/releases) 分发的预编译原生共享库，包括：

- `liblicense.so`（Linux）
- `license_x64.dll`、`license_x86.dll`（及配套 MSVC `.lib` / `.def`）
- `liblicense.dylib`（macOS）

属于 JmuerLab 专有授权运行时二进制组件。允许在接入 JmuerLab 授权体系的合法宿主应用程序中随产品打包分发，但禁止对其进行反编译、逆向破解、绕过验签或去除防篡改校验机制。

---

<a id="english"></a>

## English

### 1. Scope of the MIT License

The [MIT License](./LICENSE) applies strictly to the open-source client wrapper source code, C header, build files, and documentation published in `jmuerlab/license-sdk` (`abi/`, `cpp/`, `python/`, `java/`, `go/`, `docs/`). You may freely embed and redistribute these wrappers in commercial or closed-source software.

### 2. Proprietary Native Runtime Binaries

Precompiled native shared libraries distributed via [GitHub Releases](https://github.com/jmuerlab/license-sdk/releases) (`liblicense.so`, `license_x64.dll`, `license_x86.dll`, `liblicense.dylib`, and corresponding `.lib`/`.def` files) are proprietary runtime binaries owned by JmuerLab. Redistribution alongside authorized host applications is permitted; reverse engineering, tampering, or bypassing cryptographic verification is prohibited.
