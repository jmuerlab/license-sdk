# Native Shared Libraries (`native/`)

本目录用于放置从 [GitHub Releases](https://github.com/jmuerlab/license-sdk/releases) 下载的预编译原生动态库，Git 仓库本身不直接提交大体积二进制文件。

## 快速下载（示例）

### Linux x86_64

```bash
TAG="latest" # 或指定正式版本如 v2.0.0
curl -fL "https://github.com/jmuerlab/license-sdk/releases/download/${TAG}/license-sdk-${TAG}-linux-amd64.tar.gz" \
  | tar -xz -C native/
```

### Windows x64 (PowerShell)

```powershell
$Tag = "latest"
Invoke-WebRequest -Uri "https://github.com/jmuerlab/license-sdk/releases/download/$Tag/license-sdk-$Tag-windows-amd64.zip" -OutFile "license-sdk-win64.zip"
Expand-Archive -Path "license-sdk-win64.zip" -DestinationPath "native" -Force
```

## 运行时查找顺序

各语言客户端绑定（Python / Go 0-CGO）默认按以下优先级自动定位动态库：

1. 代码显式传入路径（如 Python `lib_path=...`、Go `licensesdk.WithLibraryPath(...)`）
2. 环境变量 `LICENSE_SDK_LIB`
3. 可执行文件同目录、`./native/`、`./lib/`、`./dist/`
4. 操作系统默认动态库搜索路径（`LD_LIBRARY_PATH` / `DYLD_LIBRARY_PATH` / `PATH`）
