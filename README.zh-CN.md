<h1 align="center">Thyme-Darwin</h1>

<p align="center"><a href="README.md">English</a></p>

<p align="center">
  <img src="title2.png" alt="PvZ2: Thyme on iPhone, iPad, Mac and Windows" width="100%">
</p>

<p align="center"><b>《植物大战僵尸2》Thyme 模组，运行在 iPhone、iPad、Mac 与 Windows 上。</b><br>无需越狱、无需 JIT、无需模拟器。</p>

<p align="center">
  <a href="https://github.com/BigSmokeGuns/Thyme-AT"><img alt="Game version" src="https://img.shields.io/badge/PvZ2%20Thyme-1.0.thy-2ea44f"></a>
  <a href="https://github.com/BigSmokeGuns/Thyme-Darwin/actions/workflows/thyme.yml"><img alt="Build" src="https://img.shields.io/github/actions/workflow/status/BigSmokeGuns/Thyme-Darwin/thyme.yml?label=build"></a>
  <a href="https://github.com/BigSmokeGuns/Thyme-Darwin/blob/thyme-1.0.thy/LICENSE"><img alt="Licence" src="https://img.shields.io/badge/licence-GPL--2.0-8a3ffc"></a>
</p>

<p align="center">
模组的 Android 代码被转换成了各平台的普通代码，所以游戏像任何其他应用一样运行：
全屏、按显示器的刷新率、有声音、有存档。
</p>

---

## 这是什么

[Thyme](https://github.com/BigSmokeGuns/Thyme-AT) 是《植物大战僵尸2》的 Android 模组，由 **某个Tony，千亿_JK，华人天下游** 制作，基于
国际版 10.0.1 制作。本仓库把这个模组移植到 Apple 的系统和 Windows 上。

它是 [Reflourished-Darwin](https://github.com/oenderg/Reflourished-Darwin)（oenderg 作）的 fork。
那个项目为另一个模组做了同样的事，并且先把最难的部分做了：把 Android 的 `.so` 转成 iOS 会加载的
Mach-O 库，以及一个不需要 Java 虚拟机就能回应游戏 Java 与 OpenGL ES 调用的运行时。
见 [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)。

### Thyme 的不同之处，以及它改变了这里的什么

| | Reflourished | Thyme |
|---|---|---|
| 模组的代码 | 单独的 `libRFLib.so`，启动时挂进游戏 | 补丁直接打在游戏自己的 `libPVZ2.so` 里 |
| 钩子 | 452 个，构建时烘进库 | 一个也没有：打过补丁的代码本来就在文本段里 |
| 内容分发 | 应用下载的 CDN 归档 | 一切都在 OBB 里 |
| 基座游戏 | 10.x 的一个 2022 构建，编译于 2022-01-05 | 10.0.1，编译于 2022-05-13 |

所以这个移植加载一个库而不是两个，不烘钩子，也没有 CDN：
`data/game-1.0.thy.json` 描述的正是这些。驱动游戏的运行时是同一个，
只是它持有的、指向游戏代码的 38 个地址要为这个构建重新找。
那项工作在 [Thyme-AT](https://github.com/BigSmokeGuns/Thyme-AT) 里：`tools/relocate`，
每个地址的证据在它的 `docs/reports/f1-guest-map.md`。

## 状态

| | |
|---|---|
| 转换游戏的代码 | 完成，见首个绿色运行的工作流日志 |
| 运行时持有的 38 个地址 | 完成：36 个精确匹配，2 个靠论证 |
| iOS 应用 | 由 `Thyme for iPhone, iPad and Mac` 在 CI 上构建，不含游戏；首次启动导入自己的 APK 与 OBB |
| Windows 程序 | x64 便携版，由 CI 构建并冒烟测试；首次启动在本机翻译游戏代码 |
| 在设备上运行 | Windows 已实测可玩；iOS 真机完整验收仍在进行 |
| 内容、存档、帧率 | 尚未测量 |

## 自己构建

构建需要带 Xcode 的 macOS：转换器要链接 iOS SDK，Windows 程序用 llvm-mingw 交叉构建。
GitHub 的 macOS runner 两者都有，所以工作流是常规的构建方式。

1. Fork 本仓库。
2. 把游戏文件放进你 fork 的**草稿 release**，命名为 `build-inputs`：
   - `PvZ2-Thyme-1.0.thy.apk`，Thyme 1.0.thy 的 APK（43 MB）
   - `main.713.com.ea.game.pvz2_thy.obb`，它的 OBB（870 MB）
3. 运行 `Thyme for iPhone, iPad and Mac`。这次运行用它自己的 token 读这两个文件，
   对照 `data/game-1.0.thy.json` 校验 SHA-256，不保留任何东西。

草稿 release 让游戏文件既不进仓库也不进构建历史。如果你更愿意粘贴链接
（直链、Google Drive 或 MEGA），把运行的来源选成 `links` 即可。

在自己已有的 Mac 上，不走工作流、同样的一件事：

```sh
./build.sh --ios --slim --apk <APK> --obb <OBB> --out out
```

`--slim` 会产出一个不含游戏的 .ipa（约 60 MB）。装好之后，再导入你自己的 APK 和 OBB，
和 Windows 的 zip 一样。

## 在 iOS 上安装

.ipa 不含游戏。你用 Sideloadly、AltStore 或 Xcode 装好并为自己的设备签名后，
应用会在首次启动时一步步引导你导入自己的模组副本：

1. 打开应用，它先用系统文件选择器要 APK，再要 OBB。
2. 每个文件都会对照构建时的 SHA-256 校验，错的会被拒绝。
3. 两个文件都到位后，游戏才开始。

你也可以通过「文件」App 或 Finder 自己放文件（`UIFileSharingEnabled` 已开启）：
`Documents/pvz2.apk` 和 `Documents/obb/main.713.com.ea.game.pvz2_thy.obb`。

## 在 Windows 上使用

从最新发布页下载 Windows x64 便携版 zip，解压到任意文件夹。把 Thyme 的 APK 和 OBB 放进游戏旁的 `Game` 文件夹，
也可以打开游戏旁的 `PvZ2 Thyme Settings.exe`，在「文件」→「导入游戏文件」里选择这两个文件，程序会自动改名
（`pvz2.apk` 与 `main.713.com.ea.game.pvz2_thy.obb`），不需要自己改文件名。运行 `PvZ2 Thyme.exe`，首次启动会把游戏代码
翻译成本机可运行的形式，之后直接打开。设置工具还能改按键、窗口大小和抗锯齿；「文件」页面可以显示并打开存档文件夹
（存档文件为 `data\...\No_Backup\pp.dat`），导入或导出 `pp.dat`。存档留在 `data\` 里。

## 一段话讲清原理

`converter/aot-convert.py` 读入 ARM64 ELF，把代码留在原偏移上，把数据挪进独立段，
把 ELF 的重定位翻译成 `ld64` 的汇编，让链接器自己生成 rebase 与 bind 信息，
并给 Apple 系统上含义不同的两个寄存器打桩。出来的是一个普通的 arm64 dylib。
`runtime/` 是给它的小型操作系统：没有 Java VM 的 JNI、bionic 的 libc、
基于 ANGLE 的 EGL 与 OpenGL ES、负责声音的 OpenSL ES。宿主应用很薄。

## 限制

- iOS 15.5 及以上，且 IPA 要用你平时用的方式为你的设备签名。
- .ipa 不含游戏：你需要自带 APK 和 OBB（见「在 iOS 上安装」）。
- 可能不完全支持 Android 版的存档。建议开新档。
- Windows 是 x64 便携版，首次启动时翻译游戏代码，需要等待一会儿。
- 游戏文件从不进本仓库，以后也不会。你需要自己的模组副本。

## 许可证

GPL-2.0，因为本仓库派生自 Reflourished-Darwin，而它是 GPL-2.0。
你分发构建，就要连同源码一起分发。

《植物大战僵尸2》及其素材归 EA 与 PopCap 所有。本项目不包含它们中的任何内容。
