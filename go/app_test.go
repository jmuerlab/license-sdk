package licensesdk_test

import (
	"errors"
	"math"
	"os"
	"path/filepath"
	"strings"
	"testing"

	licensesdk "github.com/jmuerlab/license-sdk/go"
)

func TestZeroCGOGoBindingE2E(t *testing.T) {
	dir := os.Getenv("LICENSE_E2E_DIR")
	if dir == "" {
		t.Skip("LICENSE_E2E_DIR not set; run via 'make test-go-e2e'")
	}

	ver, err := licensesdk.NativeABIVersion()
	if err != nil || ver != licensesdk.ABIVersion {
		t.Fatalf("NativeABIVersion() = %d, %v", ver, err)
	}

	// 1. Invalid profile returns typed ErrInvalidProfile
	if _, err := licensesdk.NewApp("BAD_PROFILE"); err == nil {
		t.Fatal("expected error for invalid profile")
	} else {
		var lerr *licensesdk.Error
		if !errors.As(err, &lerr) || lerr.Code != licensesdk.ErrInvalidProfile {
			t.Fatalf("expected ErrInvalidProfile, got %v", err)
		}
	}

	readStr := func(name string) string {
		b, err := os.ReadFile(filepath.Join(dir, name))
		if err != nil {
			t.Fatalf("read %s: %v", name, err)
		}
		return strings.TrimSpace(string(b))
	}

	app, err := licensesdk.NewApp(
		readStr("profile.lcp2"),
		licensesdk.WithDataDir(filepath.Join(dir, "go_data")),
		licensesdk.WithEndpoint(""),
		licensesdk.WithAppMeta(licensesdk.AppMeta{
			AppID:       "go-purego-e2e",
			Version:     "2.0.0",
			Environment: "test",
			DeviceModel: 101,
		}),
	)
	if err != nil {
		t.Fatalf("NewApp: %v", err)
	}
	defer app.Close()

	dataDir, err := app.DataDir()
	if err != nil || !strings.Contains(dataDir, "go_data") {
		t.Fatalf("DataDir = %q, %v", dataDir, err)
	}
	fp, err := app.DeviceFingerprint()
	if err != nil || len(fp) != 64 {
		t.Fatalf("DeviceFingerprint = %q, %v", fp, err)
	}
	if has, err := app.HasSavedCredential(); err != nil || has {
		t.Fatalf("expected no saved credential initially, got has=%v err=%v", has, err)
	}

	// 2. Export LCQ2 offline request
	lcq2, err := app.ExportOfflineRequest(readStr("cdkey.txt"), 101)
	if err != nil || !strings.HasPrefix(lcq2, "LCQ2.") {
		t.Fatalf("ExportOfflineRequest = %q, %v", lcq2, err)
	}

	// 3. Verify Compact Base62 credential + typed metadata + revalidate
	compact := readStr("license_compact.cred")
	res, err := app.Verify(compact)
	if err != nil {
		t.Fatalf("Verify(compact): %v", err)
	}
	defer res.Close()
	if !res.Allowed() || res.Status() != licensesdk.StatusAllowed {
		t.Fatalf("expected allowed, got status=%d", res.Status())
	}
	if !res.HasFeature("modbus") || res.HasFeature("missing") {
		t.Fatal("feature check mismatch")
	}
	if res.String("tier", "") != "enterprise" || res.Int("max_nodes", 0) != 128 ||
		math.Abs(res.Float("ratio", 0)-0.85) > 1e-6 || !res.Bool("beta", false) {
		t.Fatal("typed metadata check failed")
	}
	res2, err := res.Revalidate()
	if err != nil || !res2.Allowed() {
		t.Fatalf("Revalidate failed: err=%v", err)
	}
	_ = res2.Close()

	// 4. ImportCredential + VerifySaved
	imp, err := app.ImportCredential([]byte(compact))
	if err != nil || !imp.Allowed() {
		t.Fatalf("ImportCredential: %v", err)
	}
	_ = imp.Close()
	if has, err := app.HasSavedCredential(); err != nil || !has {
		t.Fatalf("expected saved credential after import, got has=%v err=%v", has, err)
	}
	saved, err := app.VerifySaved()
	if err != nil || !saved.Allowed() {
		t.Fatalf("VerifySaved: %v", err)
	}
	_ = saved.Close()

	// 5. Verify 3-tier direct X.509 PEM
	direct, err := app.VerifyFile(filepath.Join(dir, "license_direct.pem"))
	if err != nil || !direct.Allowed() {
		t.Fatalf("VerifyFile(direct): %v", err)
	}
	_ = direct.Close()

	// 6. Verify 4-tier OEM Sub-CA delegated X.509 PEM
	oem, err := app.VerifyFile(filepath.Join(dir, "license_oem.pem"))
	if err != nil || !oem.Allowed() {
		t.Fatalf("VerifyFile(oem): %v", err)
	}
	if !oem.Perpetual() || !oem.HasFeature("core") || !oem.HasFeature("modbus") ||
		!oem.HasFeature("oem:cnc_5axis") || oem.HasFeature("opcua") {
		t.Fatal("OEM feature / perpetual mismatch")
	}
	if oem.PlatformString("platform_edition", "") != "oem_pro" || oem.String("machine_sn", "") != "CNC-2026-001" {
		t.Fatal("OEM metadata mismatch")
	}
	if del := oem.Delegation(); del == nil || del.OEMID != "vendor-acme" || !del.Perpetual {
		t.Fatalf("OEM delegation mismatch: %+v", del)
	}
	_ = oem.Close()

	// 7. Hot TrustPackage v2 CRL revokes compact credential
	tpBytes, err := os.ReadFile(filepath.Join(dir, "trust_revoked.json"))
	if err != nil {
		t.Fatal(err)
	}
	if err := app.ImportTrustPackage(tpBytes); err != nil {
		t.Fatalf("ImportTrustPackage: %v", err)
	}
	if _, err := app.Verify(compact); err == nil {
		t.Fatal("expected revoked credential to fail")
	} else {
		var lerr *licensesdk.Error
		if !errors.As(err, &lerr) || lerr.Code != licensesdk.ErrRevoked {
			t.Fatalf("expected ErrRevoked, got %v", err)
		}
	}
}
