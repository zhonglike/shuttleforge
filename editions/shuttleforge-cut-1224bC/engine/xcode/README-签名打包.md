# Xcode 打包与签名(Shuttleforge Cut)

工程:`xcode/ShuttleforgeCut.xcodeproj`,两个 target:
- **ShuttleforgeCutMac**(macOS 11+,main_mac.mm,Cocoa/OpenGL/AudioToolbox)
- **ShuttleforgeCutiOS**(iOS 15+,main_ios.mm,UIKit/GLKit/OpenGLES,触屏摇杆)

## 打开与签名
1. 双击 `ShuttleforgeCut.xcodeproj` 用 Xcode 打开。
2. 选中工程 → 选 target → **Signing & Capabilities**:
   - Team:选你的 Apple ID 个人团队(Personal Team,免费)。没有就 Xcode → Settings → Accounts 添加 Apple ID。
   - Bundle Identifier:`tech.zhonglike.shuttleforge-cut`(iOS 若被占改成 tech.zhonglike.shuttleforge-cut.ios)。
   - Automatically manage signing 勾上。
3. macOS:Signing 里 Hardened Runtime 可关(本地自用);要分发给别人需 Developer ID 签名+公证(notarize),免费账号做不了,本地运行右键→打开即可。
4. iOS:插 iPhone,顶部设备选你的手机,▶ 运行。首次需在手机 设置→通用→VPN与设备管理 信任开发者。免费签名 7 天过期,重跑一次即可。

## 打包(Archive)
- Product → Archive(macOS 出 .app;iOS 出 .ipa,Distribute App → Development/Ad Hoc 导出)。
- 命令行 macOS:`xcodebuild -project ShuttleforgeCut.xcodeproj -scheme ShuttleforgeCutMac -configuration Release build`
- 命令行 iOS(需先下 iOS 平台组件):`xcodebuild -project ShuttleforgeCut.xcodeproj -scheme ShuttleforgeCutiOS -configuration Release -destination 'generic/platform=iOS' build`

## 说明
- assets 文件夹以 folder reference 进 Resources,引擎相对路径加载不变。
- 麦克风权限:Info 里已写 NSMicrophoneUsageDescription(对讲)。
- iOS 着色器自动切 GLES3 300 es;OpenGL ES 已被 Apple 标记 deprecated 但仍可运行,后续可迁 Metal。
