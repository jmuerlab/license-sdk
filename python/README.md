# License SDK — Python 3 Binding

零第三方依赖（仅使用 Python 标准库 `ctypes`），支持 Python 3.9+（Linux / macOS / Windows x64 & x86）。

## 安装

```bash
pip install "git+https://github.com/jmuerlab/license-sdk.git#subdirectory=python"
```

并从 [GitHub Releases](https://github.com/jmuerlab/license-sdk/releases) 下载对应平台的原生库（`liblicense.so` / `liblicense.dylib` / `license_x64.dll`）放到 `./native/` 或通过 `LICENSE_SDK_LIB` 指定路径。

## 快速使用

```python
from pathlib import Path
from licensesdk import LicenseApp

profile = Path("profile.lcp2").read_text(encoding="utf-8").strip()

with LicenseApp(profile) as app:
    print("Device Fingerprint:", app.device_fingerprint())
    with app.verify_file("license.pem") as res:
        if not res.allowed:
            raise SystemExit(f"License denied: {res.status.name}")
        print("Tier:", res.get_str("tier", "standard"))
        print("MaxNodes:", res.get_int("max_nodes", 0))
        if res.delegation:
            print("OEM:", res.delegation.oem_id, "Platform Edition:", res.get_platform_str("platform_edition"))
```

> 默认仅在内存解析 `LCP2.` 配置，已激活凭证与租约默认保存在 `<可执行文件同目录>/.license`；只读环境可传 `disable_persistence=True` 强制完全零落盘。

## 动态库发现顺序

1. 显式传入 `lib_path=...`
2. 环境变量 `LICENSE_SDK_LIB`
3. 包目录、`./native`、`./dist`、当前工作目录
4. 系统库路径（`ctypes.util.find_library("license")`）
