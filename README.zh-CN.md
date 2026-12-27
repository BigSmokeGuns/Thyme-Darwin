# Thyme-Darwin

[English](README.md)

《植物大战僵尸2》Thyme 1.0.thy 移植工程，支持 iPhone、iPad（iOS 15.5+）和 Windows x64。

- 改版原作者：某个Tony、千亿_JK、华人天下游
- 移植作者：BigSmokeGuns
- 移植版本：0.3.0
- 框架来源：[Reflourished-Darwin](https://github.com/oenderg/Reflourished-Darwin)，以之后的 [LegendEX-Darwin](https://github.com/BigSmokeGuns/PvZ2LegendEX-Darwin) `e6ddd6a` 为移植参照。

**当前状态：** 新分支从头移植。已验证游戏输入哈希和原生库布局，Windows、iOS 构建及设备验收进行中。

## 安装游戏

先从改版作者的官方 QQ 群或官方公告获取 Thyme 1.0.thy 的 APK 和 OBB（[作者 B 站主页](https://space.bilibili.com/164579608)）。两个平台均为 Slim 版。

### Windows

1. 解压便携 ZIP，打开 `PvZ2 Thyme Settings.exe`，在“文件”页分别导入 APK 和 OBB。
2. 也可直接放到 `Game/pvz2.apk` 和 `Game/main.713.com.ea.game.pvz2_thy.obb`。
3. 打开 `PvZ2 Thyme.exe`，等待首次重编译。存档及设置保存在程序旁的 `data/`。

Esc 默认暂停，F11 默认切换全屏，Ctrl+, 打开设置。键盘页可自定义快捷键。

### iPhone 和 iPad

1. 使用侧载工具签名并安装 IPA。
2. 首次启动时按提示选择 APK 和 OBB。
3. 也可从文件 App 或 Finder 将文件放入应用 Documents 目录下的 `pvz2.apk` 与 `obb/main.713.com.ea.game.pvz2_thy.obb`。

游戏文件大小和 SHA-256 见[配置](data/game-1.0.thy.json)。

## 构建

使用 GitHub Actions 构建。iOS 需要 macOS 和 Xcode，Windows 使用交叉工具链。CI 从已有授权的 `build-inputs` 草稿读取游戏输入。

```bash
./build.sh --ios --slim --apk PvZ2-Thyme-1.0.thy.apk
```

Windows 的交叉构建入口为 `runtime/win/build-x64-cross.sh game-portable`。

驱动取证见[地址报告](docs/reports/f1-guest-map.md)。移植代码采用 GPL-2.0，游戏素材归 EA 和 PopCap 所有。