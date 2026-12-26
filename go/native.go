package licensesdk

import (
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"sync"
	"unsafe"

	"github.com/ebitengine/purego"
)

const ABIVersion uint32 = 2

// cAppOptions mirrors `license_app_options_t` in include/license.h exactly.
type cAppOptions struct {
	abiVersion         uint32
	structSize         uint32
	profile            *byte
	dataDir            *byte
	disablePersistence int32
	endpointOverride   *byte
	overrideEndpoint   int32
	appID              *byte
	appVersion         *byte
	environment        *byte
	deviceModel        int32
}

type nativeLib struct {
	abiVersion            func() uint32
	free                  func(*byte)
	lastError             func(uint64) *byte
	appCreate             func(*cAppOptions, *uint64) int32
	appDestroy            func(uint64) int32
	appGetDataDir         func(uint64, **byte) int32
	appGetFingerprint     func(uint64, **byte) int32
	appHasSavedCredential func(uint64, *int32) int32
	appActivate           func(uint64, *byte, **byte) int32
	appExportOfflineReq   func(uint64, *byte, int32, **byte) int32
	appImportCredential   func(uint64, *byte, uint32, *uint64) int32
	appImportTrustPkg     func(uint64, *byte, uint32) int32
	appSyncTrustPkg       func(uint64, *uint64) int32
	appVerify             func(uint64, *byte, uint32, *uint64) int32
	appVerifyFile         func(uint64, *byte, *uint64) int32
	appVerifySaved        func(uint64, *uint64) int32
	resultDestroy         func(uint64) int32
	resultRevalidate      func(uint64, *uint64) int32
	resultGetSummaryJSON  func(uint64, **byte) int32
	resultIsAllowed       func(uint64, *int32) int32
	resultGetStatus       func(uint64, *uint16, *uint8) int32
	resultHasFeature      func(uint64, *byte, *int32) int32
	resultGetMetadata     func(uint64, *byte, **byte) int32
	resultGetPlatformMeta func(uint64, *byte, **byte) int32
}

var (
	libCacheMu sync.Mutex
	libCache   = map[string]*nativeLib{}
)

func candidateLibraryNames() []string {
	switch runtime.GOOS {
	case "darwin":
		return []string{"liblicense.dylib"}
	case "windows":
		if unsafe.Sizeof(uintptr(0)) == 8 {
			return []string{"license_x64.dll", "license.dll"}
		}
		return []string{"license_x86.dll", "license.dll"}
	default:
		return []string{"liblicense.so"}
	}
}

func resolveLibraryPath(explicit string) string {
	if explicit != "" {
		if abs, err := filepath.Abs(explicit); err == nil {
			if _, statErr := os.Stat(abs); statErr == nil {
				return abs
			}
		}
		return explicit
	}
	if env := os.Getenv("LICENSE_SDK_LIB"); env != "" {
		return env
	}

	names := candidateLibraryNames()
	var dirs []string
	if exe, err := os.Executable(); err == nil {
		exeDir := filepath.Dir(exe)
		dirs = append(dirs, exeDir, filepath.Join(exeDir, "native"), filepath.Join(exeDir, "lib"))
	}
	if cwd, err := os.Getwd(); err == nil {
		dirs = append(dirs, cwd, filepath.Join(cwd, "native"), filepath.Join(cwd, "dist"))
	}
	for _, d := range dirs {
		for _, n := range names {
			cand := filepath.Join(d, n)
			if info, err := os.Stat(cand); err == nil && !info.IsDir() {
				return cand
			}
		}
	}
	return names[0]
}

func loadNativeLib(explicitPath string) (*nativeLib, error) {
	resolved := resolveLibraryPath(explicitPath)

	libCacheMu.Lock()
	defer libCacheMu.Unlock()
	if cached, ok := libCache[resolved]; ok {
		return cached, nil
	}

	handle, err := openSharedLibrary(resolved)
	if err != nil {
		return nil, fmt.Errorf("licensesdk: load native library %q: %w", resolved, err)
	}

	nl := &nativeLib{}
	purego.RegisterLibFunc(&nl.abiVersion, handle, "license_abi_version")
	purego.RegisterLibFunc(&nl.free, handle, "license_free")
	purego.RegisterLibFunc(&nl.lastError, handle, "license_last_error")
	purego.RegisterLibFunc(&nl.appCreate, handle, "license_app_create")
	purego.RegisterLibFunc(&nl.appDestroy, handle, "license_app_destroy")
	purego.RegisterLibFunc(&nl.appGetDataDir, handle, "license_app_get_data_dir")
	purego.RegisterLibFunc(&nl.appGetFingerprint, handle, "license_app_get_fingerprint")
	purego.RegisterLibFunc(&nl.appHasSavedCredential, handle, "license_app_has_saved_credential")
	purego.RegisterLibFunc(&nl.appActivate, handle, "license_app_activate")
	purego.RegisterLibFunc(&nl.appExportOfflineReq, handle, "license_app_export_offline_request")
	purego.RegisterLibFunc(&nl.appImportCredential, handle, "license_app_import_credential")
	purego.RegisterLibFunc(&nl.appImportTrustPkg, handle, "license_app_import_trust_package")
	purego.RegisterLibFunc(&nl.appSyncTrustPkg, handle, "license_app_sync_trust_package")
	purego.RegisterLibFunc(&nl.appVerify, handle, "license_app_verify")
	purego.RegisterLibFunc(&nl.appVerifyFile, handle, "license_app_verify_file")
	purego.RegisterLibFunc(&nl.appVerifySaved, handle, "license_app_verify_saved")
	purego.RegisterLibFunc(&nl.resultDestroy, handle, "license_result_destroy")
	purego.RegisterLibFunc(&nl.resultRevalidate, handle, "license_result_revalidate")
	purego.RegisterLibFunc(&nl.resultGetSummaryJSON, handle, "license_result_get_summary_json")
	purego.RegisterLibFunc(&nl.resultIsAllowed, handle, "license_result_is_allowed")
	purego.RegisterLibFunc(&nl.resultGetStatus, handle, "license_result_get_status")
	purego.RegisterLibFunc(&nl.resultHasFeature, handle, "license_result_has_feature")
	purego.RegisterLibFunc(&nl.resultGetMetadata, handle, "license_result_get_metadata")
	purego.RegisterLibFunc(&nl.resultGetPlatformMeta, handle, "license_result_get_platform_metadata")

	libCache[resolved] = nl
	return nl, nil
}

func makeCString(s string) ([]byte, *byte) {
	b := make([]byte, len(s)+1)
	copy(b, s)
	return b, &b[0]
}

func makeOptCString(s string) ([]byte, *byte) {
	if s == "" {
		return nil, nil
	}
	return makeCString(s)
}

func goStringFromPtr(p *byte) string {
	if p == nil {
		return ""
	}
	// Read NUL-terminated UTF-8 bytes up to a defensive 16 MiB bound.
	const maxLen = 16 << 20
	var out []byte
	for i := uintptr(0); i < maxLen; i++ {
		b := *(*byte)(unsafe.Add(unsafe.Pointer(p), i))
		if b == 0 {
			break
		}
		out = append(out, b)
	}
	return string(out)
}

func (nl *nativeLib) takeCString(ptr *byte) string {
	if ptr == nil {
		return ""
	}
	s := goStringFromPtr(ptr)
	nl.free(ptr)
	return s
}

func (nl *nativeLib) lastErrorString(handle uint64) string {
	return nl.takeCString(nl.lastError(handle))
}
