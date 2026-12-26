package main

import (
	"fmt"
	"os"
	"strings"

	licensesdk "github.com/jmuerlab/license-sdk/go"
)

func main() {
	if len(os.Args) < 3 {
		fmt.Fprintf(os.Stderr, "Usage: %s <profile.lcp2> <license_file>\n", os.Args[0])
		os.Exit(2)
	}
	profileBytes, err := os.ReadFile(os.Args[1])
	if err != nil {
		fmt.Fprintf(os.Stderr, "read profile: %v\n", err)
		os.Exit(1)
	}

	app, err := licensesdk.NewApp(
		strings.TrimSpace(string(profileBytes)),
		// 默认使用 <可执行文件同目录>/.license 保存已激活凭证与租约；只读环境可用 WithDataDir("") 强制零落盘
		licensesdk.WithAppMeta(licensesdk.AppMeta{AppID: "go-purego-example", Version: "1.0.0"}),
	)
	if err != nil {
		fmt.Fprintf(os.Stderr, "NewApp: %v\n", err)
		os.Exit(1)
	}
	defer app.Close()

	if fp, err := app.DeviceFingerprint(); err == nil {
		fmt.Println("Device Fingerprint:", fp)
	}

	res, err := app.VerifyFile(os.Args[2])
	if err != nil {
		fmt.Fprintf(os.Stderr, "VerifyFile: %v\n", err)
		os.Exit(1)
	}
	defer res.Close()

	fmt.Printf("Allowed=%v Status=%d Tier=%s MaxNodes=%d\n",
		res.Allowed(), res.Status(), res.String("tier", "standard"), res.Int("max_nodes", 0))
	if del := res.Delegation(); del != nil {
		fmt.Printf("OEM=%s Perpetual=%v PlatformEdition=%s\n",
			del.OEMID, del.Perpetual, res.PlatformString("platform_edition", ""))
	}
}
