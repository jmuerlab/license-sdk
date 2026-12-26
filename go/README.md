# License SDK — Go Client Binding (0-CGO via purego)

面向外部 Go 接入方的**零 CGO**客户端 SDK：
- **不需要开启 `CGO_ENABLED=1`**，无需安装 GCC / MinGW / Xcode；
- 正常支持跨平台编译（`CGO_ENABLED=0 GOOS=linux go build`）；
- 运行时通过操作系统原生动态加载（`dlopen` / `LoadLibrary`）调用 `liblicense.{so,dylib,dll}`，核心授权校验与硬件指纹实现保持闭源一致。

## 安装

```bash
go get github.com/jmuerlab/license-sdk/go@latest
```

同时从 [GitHub Releases](https://github.com/jmuerlab/license-sdk/releases) 下载对应平台的 `liblicense.{so,dylib,dll}`，放置于可执行文件同目录、`./native/` 目录，或通过 `LICENSE_SDK_LIB` / `licensesdk.WithLibraryPath(...)` 指定路径。

## 快速使用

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
        licensesdk.WithDataDir(""),
        licensesdk.WithEndpoint(""),
        licensesdk.WithAppMeta(licensesdk.AppMeta{AppID: "my-go-app", Version: "1.0.0"}),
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
        fmt.Println("Denied:", res.Status())
        return
    }
    fmt.Println("Tier:", res.String("tier", "standard"))
    fmt.Println("MaxNodes:", res.Int("max_nodes", 0))
    if del := res.Delegation(); del != nil {
        fmt.Println("OEM:", del.OEMID, "PlatformEdition:", res.PlatformString("platform_edition", ""))
    }
}
```
