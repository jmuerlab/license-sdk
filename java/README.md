# License SDK — Java Binding (JNI, Zero External Dependencies)

零第三方 JAR 依赖，兼容 Java 11 / 17 / 21 LTS（无需 `--enable-preview`），通过轻量 C99 JNI 桥接（`liblicense_jni`）调用 `liblicense`（C ABI v2）。

## 准备原生库

1. 从 [GitHub Releases](https://github.com/jmuerlab/license-sdk/releases) 下载对应平台的 `liblicense.{so,dylib,dll}` 与 `license.h` 并解压到 `../native/`；
2. 使用本地 JDK 编译轻量 JNI 桥接库（Linux 示例）：

```bash
cc -std=c99 -O2 -shared -fPIC \
  -I../abi/include -I"$JAVA_HOME/include" -I"$JAVA_HOME/include/linux" \
  native/license_jni.c -L../native -llicense -Wl,-rpath,'$ORIGIN' \
  -o ../native/liblicense_jni.so
```

## 快速使用

```java
import io.licensesdk.LicenseApp;
import io.licensesdk.LicenseResult;
import java.nio.file.Files;
import java.nio.file.Path;

String profile = Files.readString(Path.of("profile.lcp2")).trim();
LicenseApp.Options opts = new LicenseApp.Options(profile)
        .appId("java-demo")
        .appVersion("1.0.0");

try (LicenseApp app = new LicenseApp(opts)) {
    System.out.println("Fingerprint: " + app.deviceFingerprint());
    try (LicenseResult res = app.verifyFile("license.pem")) {
        if (!res.isAllowed()) {
            throw new IllegalStateException("Denied: " + res.status());
        }
        System.out.println("Tier: " + res.getString("tier", "standard"));
        System.out.println("MaxNodes: " + res.getLong("max_nodes", 0));
        System.out.println("Platform Edition: " + res.getPlatformString("platform_edition", ""));
    }
}
```

> 默认仅在内存解析 `LCP2.` 配置，已激活凭证与租约默认保存在 `<可执行文件同目录>/.license`；只读环境可调用 `.disablePersistence(true)` 强制完全零落盘。

## 动态库加载顺序

1. 系统属性 `-Dlicense.jni.lib=/path/to/liblicense_jni.{so,dylib,dll}`
2. 环境变量 `LICENSE_JNI_LIB`
3. `System.loadLibrary("license_jni")`（通过 `-Djava.library.path=...` 指定）
