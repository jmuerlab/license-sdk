package licensesdk

import (
	"encoding/json"
	"fmt"
	"runtime"
	"strconv"
	"strings"
	"sync"
	"unsafe"
)

// ErrorCode matches `license_error_code_t` in include/license.h.
type ErrorCode int32

const (
	ErrOK                ErrorCode = 0
	ErrInvalidArg        ErrorCode = -1
	ErrInvalidHandle     ErrorCode = -2
	ErrABIMismatch       ErrorCode = -3
	ErrInvalidProfile    ErrorCode = -10
	ErrNoCredential      ErrorCode = -11
	ErrInvalidCredential ErrorCode = -12
	ErrInvalidSignature  ErrorCode = -13
	ErrExpired           ErrorCode = -14
	ErrRevoked           ErrorCode = -15
	ErrPolicyDenied      ErrorCode = -16
	ErrFingerprint       ErrorCode = -17
	ErrInvalidCDKey      ErrorCode = -18
	ErrNetwork           ErrorCode = -20
	ErrPersist           ErrorCode = -21
	ErrNotFound          ErrorCode = -40
	ErrInternal          ErrorCode = -99
)

// Status matches `license_status_t` in include/license.h.
type Status uint16

const (
	StatusAllowed             Status = 1
	StatusAllowedWithLimit    Status = 2
	StatusOnlineRequired      Status = 3
	StatusGracePeriod         Status = 4
	StatusReadOnly            Status = 5
	StatusFeatureDegraded     Status = 6
	StatusNotYetValid         Status = 7
	StatusExpired             Status = 8
	StatusRevoked             Status = 9
	StatusSuspended           Status = 10
	StatusEnvironmentMismatch Status = 11
	StatusFeatureNotLicensed  Status = 12
	StatusInvalidCredential   Status = 13
	StatusInvalidSignature    Status = 14
	StatusClockInvalid        Status = 15
	StatusDenied              Status = 16
)

// ExpiredAction matches `license_expired_action_t` in include/license.h.
type ExpiredAction uint8

const (
	ActionDenyStart       ExpiredAction = 1
	ActionForceExit       ExpiredAction = 2
	ActionReadOnly        ExpiredAction = 3
	ActionFeatureDegraded ExpiredAction = 4
	ActionOnlineRequired  ExpiredAction = 5
	ActionGracePeriod     ExpiredAction = 6
)

// Error wraps a non-zero C ABI v2 error code and its diagnostic message.
type Error struct {
	Code    ErrorCode
	Message string
}

func (e *Error) Error() string {
	if e.Message != "" {
		return fmt.Sprintf("licensesdk(code=%d): %s", e.Code, e.Message)
	}
	return fmt.Sprintf("licensesdk(code=%d)", e.Code)
}

// AppMeta carries optional host metadata.
type AppMeta struct {
	AppID       string
	Version     string
	Environment string
	DeviceModel int32
}

type appOptions struct {
	dataDir          string
	dataDirSet       bool
	endpoint         string
	endpointOverride bool
	meta             AppMeta
	libraryPath      string
}

// AppOption configures NewApp.
type AppOption func(*appOptions)

// WithDataDir sets the persistence directory; pass "" to disable disk I/O completely.
func WithDataDir(dir string) AppOption {
	return func(o *appOptions) {
		o.dataDir = dir
		o.dataDirSet = true
	}
}

// WithEndpoint overrides the LCP2 server endpoint; pass "" to force pure offline mode.
func WithEndpoint(endpoint string) AppOption {
	return func(o *appOptions) {
		o.endpoint = endpoint
		o.endpointOverride = true
	}
}

// WithAppMeta sets optional host diagnostic metadata.
func WithAppMeta(meta AppMeta) AppOption {
	return func(o *appOptions) { o.meta = meta }
}

// WithLibraryPath overrides the auto-discovered liblicense shared library path.
func WithLibraryPath(path string) AppOption {
	return func(o *appOptions) { o.libraryPath = path }
}

// DelegationInfo holds the verified L1 OEM Sub-CA delegation grant (nil for direct licenses).
type DelegationInfo struct {
	DelegationID           string            `json:"delegation_id"`
	ProductKey             string            `json:"product_key"`
	OEMID                  string            `json:"oem_id"`
	ValidFrom              string            `json:"valid_from,omitempty"`
	ValidTo                string            `json:"valid_to,omitempty"`
	Perpetual              bool              `json:"perpetual"`
	AllowedFeatures        []string          `json:"allowed_features"`
	AllowOEMCustomFeatures bool              `json:"allow_oem_custom_features"`
	PlatformMetadata       map[string]string `json:"platform_metadata"`
	MetadataQuotaCaps      map[string]int64  `json:"metadata_quota_caps,omitempty"`
	SubCASerialHex         string            `json:"sub_ca_serial_hex,omitempty"`
}

// ResultSummary is the parsed JSON snapshot returned by license_result_get_summary_json.
type ResultSummary struct {
	Allowed          bool              `json:"allowed"`
	Perpetual        bool              `json:"perpetual"`
	Status           Status            `json:"status"`
	StatusName       string            `json:"status_name"`
	Action           ExpiredAction     `json:"action"`
	ActionName       string            `json:"action_name"`
	LicenseID        string            `json:"license_id,omitempty"`
	ProductKey       string            `json:"product_key,omitempty"`
	Revision         uint64            `json:"revision,omitempty"`
	ValidFrom        string            `json:"valid_from,omitempty"`
	ValidTo          string            `json:"valid_to,omitempty"`
	RemainingSeconds int64             `json:"remaining_seconds"`
	Features         []string          `json:"features"`
	Metadata         map[string]string `json:"metadata"`
	Delegation       *DelegationInfo   `json:"delegation,omitempty"`
	Error            string            `json:"error,omitempty"`
}

// NativeABIVersion returns the loaded shared library's ABI version.
func NativeABIVersion(libraryPath ...string) (uint32, error) {
	p := ""
	if len(libraryPath) > 0 {
		p = libraryPath[0]
	}
	nl, err := loadNativeLib(p)
	if err != nil {
		return 0, err
	}
	return nl.abiVersion(), nil
}

// App represents an initialized 0-CGO License SDK instance backed by liblicense.
type App struct {
	nl     *nativeLib
	mu     sync.Mutex
	handle uint64
}

// NewApp initializes a License SDK App from a single LCP2 profile string (CGO_ENABLED=0 compatible).
func NewApp(profile string, opts ...AppOption) (*App, error) {
	var cfg appOptions
	for _, opt := range opts {
		if opt != nil {
			opt(&cfg)
		}
	}
	nl, err := loadNativeLib(cfg.libraryPath)
	if err != nil {
		return nil, err
	}

	bProfile, pProfile := makeOptCString(profile)
	bDataDir, pDataDir := makeOptCString(cfg.dataDir)
	bEndpoint, pEndpoint := makeCString(cfg.endpoint)
	bAppID, pAppID := makeOptCString(cfg.meta.AppID)
	bAppVer, pAppVer := makeOptCString(cfg.meta.Version)
	bEnv, pEnv := makeOptCString(cfg.meta.Environment)

	raw := cAppOptions{
		abiVersion:  ABIVersion,
		structSize:  uint32(unsafe.Sizeof(cAppOptions{})),
		profile:     pProfile,
		dataDir:     pDataDir,
		appID:       pAppID,
		appVersion:  pAppVer,
		environment: pEnv,
		deviceModel: cfg.meta.DeviceModel,
	}
	if cfg.dataDirSet && strings.TrimSpace(cfg.dataDir) == "" {
		raw.disablePersistence = 1
		raw.dataDir = nil
	}
	if cfg.endpointOverride {
		raw.overrideEndpoint = 1
		raw.endpointOverride = pEndpoint
	}

	var handle uint64
	rc := nl.appCreate(&raw, &handle)
	runtime.KeepAlive(bProfile)
	runtime.KeepAlive(bDataDir)
	runtime.KeepAlive(bEndpoint)
	runtime.KeepAlive(bAppID)
	runtime.KeepAlive(bAppVer)
	runtime.KeepAlive(bEnv)
	runtime.KeepAlive(&raw)

	if ErrorCode(rc) != ErrOK {
		return nil, &Error{Code: ErrorCode(rc), Message: nl.lastErrorString(0)}
	}
	return &App{nl: nl, handle: handle}, nil
}

func (a *App) ensureOpen() (uint64, error) {
	a.mu.Lock()
	defer a.mu.Unlock()
	if a.handle == 0 {
		return 0, &Error{Code: ErrInvalidHandle, Message: "app is closed"}
	}
	return a.handle, nil
}

func (a *App) Close() error {
	a.mu.Lock()
	h := a.handle
	a.handle = 0
	a.mu.Unlock()
	if h == 0 {
		return nil
	}
	if rc := a.nl.appDestroy(h); ErrorCode(rc) != ErrOK {
		return &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(0)}
	}
	return nil
}

func (a *App) DataDir() (string, error) {
	h, err := a.ensureOpen()
	if err != nil {
		return "", err
	}
	var out *byte
	if rc := a.nl.appGetDataDir(h, &out); ErrorCode(rc) != ErrOK {
		return "", &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(h)}
	}
	return a.nl.takeCString(out), nil
}

func (a *App) DeviceFingerprint() (string, error) {
	h, err := a.ensureOpen()
	if err != nil {
		return "", err
	}
	var out *byte
	if rc := a.nl.appGetFingerprint(h, &out); ErrorCode(rc) != ErrOK {
		return "", &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(h)}
	}
	return a.nl.takeCString(out), nil
}

func (a *App) HasSavedCredential() (bool, error) {
	h, err := a.ensureOpen()
	if err != nil {
		return false, err
	}
	var exists int32
	if rc := a.nl.appHasSavedCredential(h, &exists); ErrorCode(rc) != ErrOK {
		return false, &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(h)}
	}
	return exists != 0, nil
}

func (a *App) Activate(cdkey string) (string, error) {
	h, err := a.ensureOpen()
	if err != nil {
		return "", err
	}
	bKey, pKey := makeCString(cdkey)
	var out *byte
	rc := a.nl.appActivate(h, pKey, &out)
	runtime.KeepAlive(bKey)
	if ErrorCode(rc) != ErrOK {
		if out != nil {
			a.nl.free(out)
		}
		return "", &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(h)}
	}
	return a.nl.takeCString(out), nil
}

func (a *App) ExportOfflineRequest(cdkey string, licensedModel int32) (string, error) {
	h, err := a.ensureOpen()
	if err != nil {
		return "", err
	}
	bKey, pKey := makeOptCString(cdkey)
	var out *byte
	rc := a.nl.appExportOfflineReq(h, pKey, licensedModel, &out)
	runtime.KeepAlive(bKey)
	if ErrorCode(rc) != ErrOK {
		if out != nil {
			a.nl.free(out)
		}
		return "", &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(h)}
	}
	return a.nl.takeCString(out), nil
}

func (a *App) ImportCredential(data []byte) (*Result, error) {
	h, err := a.ensureOpen()
	if err != nil {
		return nil, err
	}
	if len(data) == 0 {
		return nil, &Error{Code: ErrInvalidArg, Message: "empty credential"}
	}
	var resHandle uint64
	rc := a.nl.appImportCredential(h, &data[0], uint32(len(data)), &resHandle)
	runtime.KeepAlive(data)
	if ErrorCode(rc) != ErrOK {
		if resHandle != 0 {
			a.nl.resultDestroy(resHandle)
		}
		return nil, &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(h)}
	}
	return &Result{nl: a.nl, handle: resHandle}, nil
}

func (a *App) ImportTrustPackage(jsonData []byte) error {
	h, err := a.ensureOpen()
	if err != nil {
		return err
	}
	if len(jsonData) == 0 {
		return &Error{Code: ErrInvalidArg, Message: "empty trust package json"}
	}
	rc := a.nl.appImportTrustPkg(h, &jsonData[0], uint32(len(jsonData)))
	runtime.KeepAlive(jsonData)
	if ErrorCode(rc) != ErrOK {
		return &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(h)}
	}
	return nil
}

func (a *App) SyncTrustPackage() (uint64, error) {
	h, err := a.ensureOpen()
	if err != nil {
		return 0, err
	}
	var ver uint64
	if rc := a.nl.appSyncTrustPkg(h, &ver); ErrorCode(rc) != ErrOK {
		return 0, &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(h)}
	}
	return ver, nil
}

func (a *App) Verify(credential string) (*Result, error) {
	return a.VerifyBytes([]byte(credential))
}

func (a *App) VerifyBytes(credential []byte) (*Result, error) {
	h, err := a.ensureOpen()
	if err != nil {
		return nil, err
	}
	if len(credential) == 0 {
		return nil, &Error{Code: ErrInvalidArg, Message: "empty credential"}
	}
	var resHandle uint64
	rc := a.nl.appVerify(h, &credential[0], uint32(len(credential)), &resHandle)
	runtime.KeepAlive(credential)
	if ErrorCode(rc) != ErrOK {
		if resHandle != 0 {
			a.nl.resultDestroy(resHandle)
		}
		return nil, &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(h)}
	}
	return &Result{nl: a.nl, handle: resHandle}, nil
}

func (a *App) VerifyFile(path string) (*Result, error) {
	h, err := a.ensureOpen()
	if err != nil {
		return nil, err
	}
	bPath, pPath := makeCString(path)
	var resHandle uint64
	rc := a.nl.appVerifyFile(h, pPath, &resHandle)
	runtime.KeepAlive(bPath)
	if ErrorCode(rc) != ErrOK {
		if resHandle != 0 {
			a.nl.resultDestroy(resHandle)
		}
		return nil, &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(h)}
	}
	return &Result{nl: a.nl, handle: resHandle}, nil
}

func (a *App) VerifySaved() (*Result, error) {
	h, err := a.ensureOpen()
	if err != nil {
		return nil, err
	}
	var resHandle uint64
	if rc := a.nl.appVerifySaved(h, &resHandle); ErrorCode(rc) != ErrOK {
		if resHandle != 0 {
			a.nl.resultDestroy(resHandle)
		}
		return nil, &Error{Code: ErrorCode(rc), Message: a.nl.lastErrorString(h)}
	}
	return &Result{nl: a.nl, handle: resHandle}, nil
}

// Result wraps a verified license result handle. Entitlement accessors fail closed when !Allowed().
type Result struct {
	nl           *nativeLib
	mu           sync.Mutex
	handle       uint64
	summaryCache *ResultSummary
}

func (r *Result) ensureOpen() (uint64, error) {
	r.mu.Lock()
	defer r.mu.Unlock()
	if r.handle == 0 {
		return 0, &Error{Code: ErrInvalidHandle, Message: "result is closed"}
	}
	return r.handle, nil
}

func (r *Result) Close() error {
	r.mu.Lock()
	h := r.handle
	r.handle = 0
	r.mu.Unlock()
	if h == 0 {
		return nil
	}
	if rc := r.nl.resultDestroy(h); ErrorCode(rc) != ErrOK {
		return &Error{Code: ErrorCode(rc), Message: r.nl.lastErrorString(0)}
	}
	return nil
}

func (r *Result) Allowed() bool {
	h, err := r.ensureOpen()
	if err != nil {
		return false
	}
	var allowed int32
	if rc := r.nl.resultIsAllowed(h, &allowed); ErrorCode(rc) != ErrOK {
		return false
	}
	return allowed != 0
}

func (r *Result) Status() Status {
	h, err := r.ensureOpen()
	if err != nil {
		return StatusInvalidCredential
	}
	var st uint16
	var act uint8
	if rc := r.nl.resultGetStatus(h, &st, &act); ErrorCode(rc) != ErrOK {
		return StatusInvalidCredential
	}
	return Status(st)
}

func (r *Result) Action() ExpiredAction {
	h, err := r.ensureOpen()
	if err != nil {
		return ActionDenyStart
	}
	var st uint16
	var act uint8
	if rc := r.nl.resultGetStatus(h, &st, &act); ErrorCode(rc) != ErrOK {
		return ActionDenyStart
	}
	return ExpiredAction(act)
}

func (r *Result) HasFeature(code string) bool {
	h, err := r.ensureOpen()
	if err != nil {
		return false
	}
	bCode, pCode := makeCString(code)
	var has int32
	rc := r.nl.resultHasFeature(h, pCode, &has)
	runtime.KeepAlive(bCode)
	return ErrorCode(rc) == ErrOK && has != 0
}

func (r *Result) Metadata(key string) (string, bool) {
	h, err := r.ensureOpen()
	if err != nil {
		return "", false
	}
	bKey, pKey := makeCString(key)
	var out *byte
	rc := r.nl.resultGetMetadata(h, pKey, &out)
	runtime.KeepAlive(bKey)
	if ErrorCode(rc) != ErrOK {
		return "", false
	}
	return r.nl.takeCString(out), true
}

func (r *Result) String(key, defaultValue string) string {
	if v, ok := r.Metadata(key); ok {
		return v
	}
	return defaultValue
}

func (r *Result) Int(key string, defaultValue int64) int64 {
	v, ok := r.Metadata(key)
	if !ok || strings.TrimSpace(v) == "" {
		return defaultValue
	}
	n, err := strconv.ParseInt(strings.TrimSpace(v), 10, 64)
	if err != nil {
		return defaultValue
	}
	return n
}

func (r *Result) Float(key string, defaultValue float64) float64 {
	v, ok := r.Metadata(key)
	if !ok || strings.TrimSpace(v) == "" {
		return defaultValue
	}
	f, err := strconv.ParseFloat(strings.TrimSpace(v), 64)
	if err != nil {
		return defaultValue
	}
	return f
}

func (r *Result) Bool(key string, defaultValue bool) bool {
	v, ok := r.Metadata(key)
	if !ok || strings.TrimSpace(v) == "" {
		return defaultValue
	}
	switch strings.ToLower(strings.TrimSpace(v)) {
	case "true", "1", "yes":
		return true
	case "false", "0", "no":
		return false
	default:
		return defaultValue
	}
}

func (r *Result) PlatformString(key, defaultValue string) string {
	h, err := r.ensureOpen()
	if err != nil {
		return defaultValue
	}
	bKey, pKey := makeCString(key)
	var out *byte
	rc := r.nl.resultGetPlatformMeta(h, pKey, &out)
	runtime.KeepAlive(bKey)
	if ErrorCode(rc) != ErrOK {
		return defaultValue
	}
	return r.nl.takeCString(out)
}

func (r *Result) SummaryJSON() (string, error) {
	h, err := r.ensureOpen()
	if err != nil {
		return "", err
	}
	var out *byte
	if rc := r.nl.resultGetSummaryJSON(h, &out); ErrorCode(rc) != ErrOK {
		return "", &Error{Code: ErrorCode(rc), Message: r.nl.lastErrorString(h)}
	}
	return r.nl.takeCString(out), nil
}

func (r *Result) Summary() (*ResultSummary, error) {
	r.mu.Lock()
	if r.summaryCache != nil {
		s := r.summaryCache
		r.mu.Unlock()
		return s, nil
	}
	r.mu.Unlock()

	raw, err := r.SummaryJSON()
	if err != nil {
		return nil, err
	}
	var parsed ResultSummary
	if err := json.Unmarshal([]byte(raw), &parsed); err != nil {
		return nil, err
	}
	r.mu.Lock()
	r.summaryCache = &parsed
	r.mu.Unlock()
	return &parsed, nil
}

func (r *Result) Delegation() *DelegationInfo {
	s, err := r.Summary()
	if err != nil || s == nil {
		return nil
	}
	return s.Delegation
}

func (r *Result) Perpetual() bool {
	s, err := r.Summary()
	return err == nil && s != nil && s.Perpetual
}

func (r *Result) Revalidate() (*Result, error) {
	h, err := r.ensureOpen()
	if err != nil {
		return nil, err
	}
	var next uint64
	if rc := r.nl.resultRevalidate(h, &next); ErrorCode(rc) != ErrOK {
		if next != 0 {
			r.nl.resultDestroy(next)
		}
		return nil, &Error{Code: ErrorCode(rc), Message: r.nl.lastErrorString(h)}
	}
	return &Result{nl: r.nl, handle: next}, nil
}
