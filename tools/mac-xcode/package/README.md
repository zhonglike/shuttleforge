# Mac .app 打包（X5）

Shuttleforge 第九十九刀 B 组，计划见
`docs/design/MAC_XCODE_METAL_PLAN.md` 的 X5。
把已构建的 editor / game `.app`（或裸可执行文件）组装/校验为
标准 bundle，ad-hoc 签名并校验；公证路径只做评估清单，
凭据归所有者。

**口径**：真打包、签名、双击打开只能在 Mac 真机上验。VM 无
Mac / Xcode，本目录一切 Mac 侧行为在所有者 Mac 跑通回数前
一律 **NOT_VERIFIED**；`--check` / `--dry-run` /
`--notarize-plan` 只是静态自检与清单打印，不冒充 Mac 运行。
真实 GPU NOT_VERIFIED、carrier 0/4、template 0/7、
READY NONE 口径不因本刀变动；A3 未授权。

## 用法（Mac 上）

前置：先构建出 editor / game（X1：
`tools/mac-xcode/gen_xcode_project.sh` 生成 Xcode 工程后在
Xcode 里构建，或 CMake Ninja 构建出裸可执行文件）。

```sh
# 打包 editor（输入为 Xcode 构建出的 .app）
tools/mac-xcode/package/package_app.sh \
  --app editor \
  --input build-xcode/Release/weftforge_editor.app

# 打包 game（输入也可以是裸可执行文件）
tools/mac-xcode/package/package_app.sh \
  --app game --input build-xcode/Release/weftforge_game

# 自定义输出 / 版本 / 追加资源 / 正式图标（有才给）
tools/mac-xcode/package/package_app.sh --app editor \
  --input <built .app> --output dist-app/"Shuttleforge Editor.app" \
  --version 0.6.0 --resource <extra file> --icon <file.icns>
```

默认输出 `<仓库>/dist-app/Shuttleforge Editor.app` /
`Shuttleforge Game.app`（`dist-app/`、`*.app/` 已进
`.gitignore`，打包产物不入库）。版本默认读 CMakeLists.txt
的 project VERSION（当前 0.6.0），deployment target 钉版
macOS **13.0**，与 X1 / `native/macos-beach-loop` 一致。

任何系统可跑的静态模式：

```sh
tools/mac-xcode/package/package_app.sh --check          # 模板/bundle id/资源清单校验 + 打印计划
tools/mac-xcode/package/package_app.sh --app game --dry-run
tools/mac-xcode/package/package_app.sh --notarize-plan  # 只打印公证评估清单，不执行
tools/mac-xcode/package/package_app.sh --help
```

具名拒绝（不静默降级、不静默覆盖、永不删文件）：
非 Darwin 真打包 `WF_PKG_E_NOT_DARWIN`、输入不存在
`WF_PKG_E_INPUT_MISSING`、输入形态不对
`WF_PKG_E_INPUT_INVALID` / `WF_PKG_E_BUNDLE_STRUCTURE`、
Info.plist 模板缺失/缺键 `WF_PKG_E_TEMPLATE_MISSING`、
bundle id 与 CMake 不一致 `WF_PKG_E_BUNDLE_ID_DRIFT`、
资源清单缺项 `WF_PKG_E_RESOURCE_MISSING`、图标缺失
`WF_PKG_E_ICON_MISSING`、输出已存在未加 `--force`
`WF_PKG_E_OUTPUT_EXISTS`（`--force` 只是原地覆盖文件，
旧 bundle 的残留文件不删、会在输出里明说）、签名失败
`WF_PKG_E_SIGN_FAILED`、签名校验失败
`WF_PKG_E_VERIFY_FAILED`。全部前置校验在创建任何目录之前
完成，拒绝不留半成品 bundle。

## Bundle 结构

```
Shuttleforge Editor.app/
  Contents/
    MacOS/
      weftforge_editor        # 输入可执行文件（chmod +x）
    Info.plist                # 由 tools/mac-xcode/Info.plist.in 展开
    Resources/
      Shader.metal            # 默认资源清单（beach-loop 先例同款）
      LICENSE                 # 默认资源清单
      ICON_PLACEHOLDER.txt    # 无正式图标时的占位说明（见下）
```

- Info.plist 由共用模板 `tools/mac-xcode/Info.plist.in`
  展开（与 CMake `MACOSX_BUNDLE_*` 同一组变量）：
  `CFBundleName` / `CFBundleDisplayName`、
  `CFBundleIdentifier`（editor
  `tech.zhonglike.shuttleforge.editor`、game
  `tech.zhonglike.shuttleforge.game`，与 CMake APPLE 段
  逐字一致、脚本与校验器双 grep 核对）、
  `CFBundleExecutable`、`CFBundleShortVersionString` /
  `CFBundleVersion`、`LSMinimumSystemVersion` 13.0。
  展开后仍有未替换变量即具名失败
  `WF_PKG_E_PLIST_UNEXPANDED`，Mac 上另跑 `plutil -lint`。
- 资源清单逐项核对存在才拷贝，缺一项整包拒绝
  （`WF_PKG_E_RESOURCE_MISSING`），不悄悄打薄包。
  `--resource` 可追加，`--no-default-resources` 可跳过默认
  清单。先例：`native/macos-beach-loop/build.command`
  同样把 `Shader.metal` 拷进 `Contents/Resources/` 并
  ad-hoc 签名。
- 输入若已是 CMake 产出的 `.app`，本脚本取其
  `Contents/MacOS/` 可执行文件重新组装到 `dist-app/`
  并重展开 Info.plist / 重拷资源 / 重签名，等于一次
  可复现的发布组装；Xcode 构建目录里的原 bundle 不动。

## 图标占位（明标）

**当前没有正式应用图标，formal_assets=0。** 不给 `--icon`
时 bundle 内放 `Contents/Resources/ICON_PLACEHOLDER.txt`
明写占位状态，macOS 显示系统通用默认图标；脚本输出与本
README 同步明标。占位不是正式图标，不得在任何宣传/截图
口径里冒充。正式图标产出后用 `--icon <file.icns>` 打包，
脚本拷为 `Resources/AppIcon.icns` 并用 PlistBuddy 写
`CFBundleIconFile`。

## ad-hoc 签名 vs Developer ID / 公证

| | ad-hoc（本脚本做） | Developer ID + 公证（所有者做） |
|---|---|---|
| 命令 | `codesign --force --deep --sign -` | `codesign --options runtime --timestamp --sign "Developer ID Application: …"` + `notarytool submit` + `stapler staple` |
| 凭据 | 无 | 所有者 Apple ID、Developer ID 证书、app-specific password |
| Gatekeeper | **过不了公证**：下载/带隔离属性的副本会被拦，`spctl --assess` 预期拒绝 | 公证+staple 后 `spctl` 接受，可分发 |
| 适用 | 所有者自用：被拦时右键 `.app` →「打开」一次 | 对外分发 |
| 费用 | 免费 | Apple Developer Program 年费（所有者决定、所有者付款；零预算口径下不假设已开通） |

脚本签名后跑 `codesign --verify --deep --strict
--verbose=2`（失败具名硬停）与 `spctl --assess --type
execute --verbose`（ad-hoc 预期被拒，只报告不致命，
输出里明写原因与右键打开口径）。

公证路径评估：`package_app.sh --notarize-plan` 打印完整
清单（开通 Developer Program → Developer ID Application
证书 → hardened runtime 重签 → `ditto` 打 zip →
`xcrun notarytool store-credentials` 由所有者本人输入
app-specific password 存钥匙串 → `notarytool submit
--wait` → `stapler staple` → `spctl` 复评）。**脚本绝不
索取、不读取、不存储任何 Apple ID / 证书 / 密码**，
清单里的凭据步骤全部由所有者在自己 Mac 上亲手执行；
未做完并回数前，公证状态是未做 / NOT_VERIFIED，
不得宣称已公证。hardened runtime 下是否需要
entitlements 调整未评估，属公证实做时的核查项。

## 所有者 Mac 验收步骤（X5 回数）

1. X1 生成工程并在 Xcode 构建 editor target（或已有
   构建产物），记下 `.app` 路径。
2. 仓库根执行：
   `tools/mac-xcode/package/package_app.sh --app editor --input <构建出的 .app 路径>`
3. 回数三样：①脚本完整输出（尤其
   `codesign --verify` 段与 `spctl` 段原文）；
   ②`dist-app/Shuttleforge Editor.app` 双击打开的截图
   （被 Gatekeeper 拦就右键→打开，并把拦截弹窗也截回）；
   ③Finder 里 bundle 图标截图（预期通用默认图标 +
   占位口径，验证占位明标无误）。
4. game 同法可选做一遍。回数前 X5 全部 NOT_VERIFIED；
   回数后按证据更新计划文件与本 README 口径。

## 静态校验

```sh
python3 tools/mac-xcode/package/verify_package_x5.py
```

校验脚本存在/可执行、`bash -n`、具名错误齐全、无凭据
索取模式、无危险删除、Info.plist 模板键齐全、bundle id
与 CMake 一致、`--check`/`--dry-run`/`--notarize-plan`
Linux 实跑、具名拒绝实跑、`.gitignore` 覆盖。静态校验
不冒充 Mac 打包证据。

## 红线

- 签名 / 公证 / Apple ID 凭据归所有者，Muse 不代办
  不索取；脚本不读不存凭据。
- 图标占位明标，formal_assets=0 不冒充正式资产。
- 打包产物（`dist-app/`、`*.app/`）不入库。
- 脚本永不删文件；覆盖须 `--force` 明示。
- Mac 证据只认真机回数；公开材料不写所有者物理位置。

## NOT_VERIFIED 清单（本刀）

- Mac 上真实组装 editor / game `.app`（Contents 结构、
  Info.plist 展开、`plutil -lint`）；
- ad-hoc 签名与 `codesign --verify --deep --strict`
  真机输出；
- `spctl --assess` 真机评估结果与 Gatekeeper 实际拦截
  / 右键打开行为；
- 双击打开 editor.app 的运行与截图（窗口/Cocoa/Metal
  渲染另属 X3/X4）；
- 正式图标（formal_assets=0，占位中）；
- Developer ID 签名、hardened runtime/entitlements、
  notarytool 公证与 stapler（所有者凭据，未做）；
- 打包后 bundle 内资源（Shader.metal 等）被引擎实际
  加载的路径行为（引擎资源路径约定未接 bundle）。
