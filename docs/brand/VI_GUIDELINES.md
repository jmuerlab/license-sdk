# FUXI LICENSE（商业软件授权中心 / License SDK）品牌视觉识别与交付规范（v1.0）

> **文档状态**：Release v1.0（方案定稿 · 晴空护盾密钥 L · 伏犀 2.0 同步明亮光谱基线）  
> **适用范围**：伏犀云授权中心（Fuxi License Center）、`license-sdk` Go 核心与 C ABI v2 动态库、GitHub 开源多语言客户端 SDK（[`jmuerlab/license-sdk`](https://github.com/jmuerlab/license-sdk)）及 CLI / 商业授权交付件  
> **总谱系依据**：家睦科技 JMuer · 伏犀 2.0 × LINKVERO × GONGMAI **C1 冰云白瓷砖家族**

---

## 一、产品定位与视觉基因

**FUXI LICENSE** 是家睦科技（JMuer）面向工业上位机、边缘网关、AI 本地软件、桌面应用与私有化企业软件的商业授权底座与多语言 SDK，在视觉体系上与 **FUXI 2.0 / LINKVERO / GONGMAI / GONGMAI SECS** 严格保持 C1 冰云白瓷砖家族同源。

| 产品触点 | 官方英文标准署名 | 中文标准署名 | 核心视觉承载体 |
| --- | --- | --- | --- |
| **伏犀云授权中心** | `FUXI LICENSE` | 伏犀云 · 商业软件授权中心 | `logo-mark.svg`、控制台侧边栏与文档页眉 |
| **多语言客户端 SDK** | `FUXI LICENSE SDK` | 伏犀授权多语言客户端 SDK | GitHub 亮/暗自适应横版锁合标、`avatar-circle-512.png` |
| **CLI 与 Windows 交付件** | `licensectl` / `oem-pack` | 授权与 OEM 打包工具 | `license-sdk.ico`（6 帧透明 ICO）、凭证证书页眉 |

---

## 二、图形标志解构 —— 「晴空护盾密钥 L」（Trust Shield × Key L）

主标志在 `512 × 512` 绝对数学网格与 `444 × 444 u`（`rx = 96u`）C1 冰云白瓷砖内精密构建：

1. **C1 冰云白瓷砖底座**：斜向渐变 `#FFFFFF → #F4F9FF → #E6F2FF` + `3u` `#BFDBFE` 精密外框 + `1.5u` 纯白内高光环 + `#2574FF @ 14%` 轻透环境投影。
2. **晴空密码学护盾**：主体圆润建筑感盾形，采用伏犀同步晴空蓝至晶圆亮青光谱 **`#2574FF → #389BFF → #0EA5E9 → #22D3EE`**，叠加左上洁净室光学高光与精密内框线，表达离线非对称验签、硬件指纹锁定与 Fail-Closed 安全边界。
3. **纯白内嵌密钥 `L`**：圆形密钥环 + 垂直密钥柄 + 上下双精密切齿，同时呈现 **加密密钥（Key）** 与 **License 首字母 `L`** 双重辨识度；`16px–32px` 专版 `favicon.svg` 经过像素网格加粗优化，小尺寸依然锐利清晰。
4. **右上角灵犀薄荷翡翠验签核 `(362, 148)`**：`r = 36u`（`#5EEAD4 → #2DD4BF → #10B981` + `5u` 纯白环 + 柔和光晕），延续 JMuer C1 家族统一生态点睛核，象征授权验签通过（`Allowed / Verified`）。
5. **100% 纯 `<path>` 矢量组合字标**：`FUXI` 采用主墨色（亮底 `#0F172A` / 暗底 `#F8FAFC`），经 `3u` 垂直分隔线接科技蓝 `LICENSE`（亮底 `#2574FF` / 暗底 `#38BDF8`），下配副标 **`COMMERCIAL LICENSE CENTER · C ABI V2 SDK`**。

---

## 三、色彩与授权状态语义规范

| 语义场景 | 亮色模式 HEX | 暗色模式 HEX | 对应授权运行状态 |
| --- | --- | --- | --- |
| **晴空智蓝（护盾起笔）** | `#2574FF` | `#60A5FA` | 主品牌色、`LICENSE` 亮底字标强调色 |
| **伏犀澄蓝（护盾中段）** | `#389BFF` | `#60A5FA` | 文档主链、控制台主按钮 |
| **冰天青 / 晶圆亮青（护盾收笔）** | `#0EA5E9` / `#22D3EE` | `#38BDF8` | 离线证书链、硬件指纹特征高亮 |
| **灵犀薄荷翡翠（验签核）** | `#2DD4BF` / `#10B981` | `#5EEAD4` / `#4ADE80` | `Allowed`、验签通过、永久买断生效 |
| **工业琥珀（宽限/临期）** | `#D97706` | `#FBBF24` | `GracePeriod`、30 日内即将到期提醒 |
| **高危红（拒绝/吊销）** | `#DC2626` | `#F87171` | `Revoked`、`Expired`、`InvalidSignature`、Fail-Closed 拦截 |

---

## 四、GitHub / 文档顶栏标准用法

在 GitHub `README.md` 与文档顶部统一使用亮/暗自适应 `<picture>` 横版锁合标：

```html
<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="./docs/brand/icons/logo-horizontal-dark.svg" />
    <img alt="FUXI LICENSE — Commercial License Center & Multi-Language SDK" src="./docs/brand/icons/logo-horizontal-light.svg" width="520" />
  </picture>
</p>
```

---

## 五、资产清单索引（`docs/brand/`）

| 文件路径 | 规格 | 核心用途 |
| --- | --- | --- |
| `docs/brand/VI_GUIDELINES.md` | Markdown | FUXI LICENSE 品牌视觉与交付规范（本文档） |
| `docs/brand/icons/logo-mark.svg` | SVG (`512×512`) | 正式 C1 彩色主图形标 |
| `docs/brand/icons/logo-horizontal-light.svg` | SVG (`960×180`) | 浅底横版纯路径矢量组合标（`FUXI \| LICENSE`） |
| `docs/brand/icons/logo-horizontal-dark.svg` | SVG (`960×180`) | 深底横版纯路径矢量组合标（`FUXI \| LICENSE`） |
| `docs/brand/icons/logo-stacked-light/dark.svg` | SVG (`560×440`) | 亮/暗竖版居中组合标 |
| `docs/brand/icons/logo-mark-mono-dark/light.svg` | SVG (`512×512`) | `#0F172A` / `#FFFFFF` `evenodd` 真透明镂空标 |
| `docs/brand/icons/app-icon-squircle.svg` | SVG (`1024×1024`) | 桌面客户端 / 商店高清圆角母版 |
| `docs/brand/icons/app-icon-circle.svg` | SVG (`512×512`) | GitHub / 企微 / 社媒圆形头像标 |
| `docs/brand/icons/favicon.svg` | SVG (`32×32`) | 16–32px 像素网格加粗优化 Favicon |
| `docs/brand/icons/icon-showcase.png` | PNG (`3200×3160`) | 9 宫格全平台视觉验收与 JMuer C1 家族阵列展板 |
| `docs/brand/icons/png/license-sdk.ico` | 6 帧 ICO | Windows `.exe`/`.dll`/安装器多分辨率图标（16–256px） |
| `docs/brand/icons/png/favicon.ico` | 3 帧 ICO | Web 文档与控制台三帧图标（16/32/48px） |
| `docs/brand/icons/png/github-social-preview-1280x640.png` | PNG (`1280×640`) | GitHub 仓库 Social Preview 社交分享卡片（Settings → Social preview 上传） |
| `docs/brand/icons/png/*.png` | 16px–1600px PNG | 全尺寸透明背景 PNG 交付包 |
