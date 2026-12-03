# 音源切换 · AudioSwitcher

本篇文字说明也是由AI写的，一眼AI，哈哈

A tiny native Win32 tray utility for switching Windows audio output devices with `Alt + key`.
No .NET, no runtime, no installer — a single **~350 KB** executable that idles at about **3.5 MB** of RAM.
**All code in this repository was written by AI** (see [About AI development](#关于-ai-开发)).

极小的 Windows 音频输出设备快速切换工具。纯 Win32 + GDI+ 手写，无运行时依赖，单文件可执行，
常驻内存约 3.5 MB，全电脑只允许运行一个实例。

> **本项目的代码由 AI 生成。** 详见下面的 [关于 AI 开发](#关于-ai-开发) 一节。

![界面截图](docs/screenshot.png)

## 关于 AI 开发

这个项目从头到尾是 AI 写的，这里如实说明，方便你判断是否愿意使用。

- **最初的 WPF 版本**由通义千问（Qwen）生成，作者，也就是我，只提出需求。
- **本仓库的 C++ Win32 重写版**由豆包（Doubao）AI 完成。起点只有一个编译好的 exe（豆包在邀功，另外，之所以换豆包，是因为千问的免费额度用光了…………），
  没有源码：先反编译还原出 30 个 C# 源文件，定位并修复全局单实例的缺陷，之后用 C++
  从零重写、编译、逐项实测功能和内存占用。
- **人的角色**是提需求、验收结果、决定取舍。比如在 WPF 优化、WinForms、NativeAOT + Win32
  自绘、纯 C++ 几个方案里选了 C++，界面在完整版和精简版里选了精简版。

所以：**这些代码不是人类写完再由 AI 补全的，是 AI 直接产出的**。过程中也踩过真实的坑
（键盘钩子导致系统输入失效、`IPolicyConfig` 用错 IID 导致切换静默失败），这些在下面的
技术要点里都有记录。

源码完整公开，构建脚本可复现，不放心可以自己审一遍再编译。对 AI 生成的软件有顾虑的话，
不用它是完全合理的选择。

## 特性

- **按住 Alt 唤出面板**：`Alt + V` 弹出设备卡片，方向键或继续按 V 换设备，**松开 Alt 立即切换并关闭**
- **鼠标也能用**：面板上直接点卡片切换，右键卡片或点面板外取消
- **常驻托盘**：左键托盘图标打开面板，右键可换快捷键（V / A / S / Q）、刷新设备、开关自启、退出
- **全局单实例**：互斥体名写死，exe 复制多少份、改成什么名字、放在哪个目录，全机只会跑一个
- **跟随 DPI**：按显示器自动缩放，125% / 150% 缩放下不发虚
- **零依赖**：静态链接，不装 .NET，不需要 VC++ 运行库

## 系统要求

- Windows 10 / Windows 11（64 位）
- 无需安装任何运行时

## 快速开始

1. 下载 [`dist/音源切换.exe`](dist/音源切换.exe)，放到任意目录
2. 双击运行，托盘出现图标
3. 按住 `Alt` 再按 `V`，面板弹出，方向键选设备，**松开 Alt** 即完成切换
4. 右键托盘图标 → 勾选「开机自动启动」即可常驻

首次运行会弹一个气泡提示告诉你热键用法，之后不再打扰。

## 资源占用

| 指标 | 同类 WPF 实现 | 本项目 |
|---|---|---|
| 文件体积 | 71.6 MB | **约 350 KB** |
| 私有内存 | 122.3 MB | **约 3.5 MB** |
| 工作集 | 268.2 MB | 21.5 MB |
| 线程数 | 18 | 6 ~ 9 |
| 运行时依赖 | .NET 8 + WPF | 无 |

以上为同一台机器上的实测值（Windows 11，任务管理器「内存」列口径）。

## 全局单实例

互斥体名是固定常量 `Global\AudioSwitcher.Singleton.v1`，与进程路径、文件名完全无关。
第二次启动的副本会先唤起已存在的实例（弹出面板），然后自行退出。

实测：同一份 exe 复制成四个不同文件名、放到四个不同目录同时启动，存活进程恒为 1。

更早的版本用 exe 路径的 MD5 做互斥体名后缀，导致复制改名就能多开——这个坑已经修掉，
本项目不会重犯。

## 从源码构建

需要 [MinGW-w64](https://www.mingw-w64.org/)（默认查找 `C:\mingw64\bin\g++.exe`，找不到则用 PATH 里的 `g++`）。

```powershell
git clone https://github.com/StoneLee1986/AudioSwitcher.git
cd AudioSwitcher
.\build.ps1
```

产物在 `build\` 下，同时会编出两个调试小工具：

- `defdev.exe` —— 打印当前默认输出设备的名称和 ID
- `setdef.exe list` / `setdef.exe set 3` —— 列出设备、按索引设置默认设备

手动编译主程序：

```powershell
g++ -std=c++17 -O2 -s -municode -mwindows -DUNICODE -D_UNICODE ^
    -static -static-libgcc -static-libstdc++ ^
    -o build\音源切换.exe src\*.cpp ^
    -lole32 -loleaut32 -luuid -lshell32 -lgdiplus -lshlwapi -luser32 -lgdi32 -ladvapi32
```

## 项目结构

```
src/
  common.h     接口定义、GUID、全局状态、函数原型
  main.cpp     入口、单实例、消息循环、命令分发
  audio.cpp    设备枚举、属性读取、切默认设备（IPolicyConfig）
  panel.cpp    分层窗口自绘面板（GDI+ 一次成图，无动画）
  tray.cpp     托盘图标、气泡提示、右键菜单
  settings.cpp 配置读写、开机自启、16ms 按键轮询
tools/
  defdev.cpp   查询当前默认输出设备
  setdef.cpp   列出设备 / 设置默认设备
dist/
  音源切换.exe  编译好的成品
docs/
  screenshot.png
build.ps1      一键构建脚本
```

## 技术要点

**面板渲染**
分层窗口 `UpdateLayeredWindow` + 32bpp PARGB DIB，GDI+ 直接画进这块内存，一次成图，
没有逐帧动画和重绘风暴。卡片尺寸、字号、配色都按 96 DPI 逻辑单位定义，绘制时按显示器
DPI 做矩阵缩放，所以高缩放下文字是矢量清晰的，不是位图拉伸。

**按键检测**
用 16ms `SetTimer` 轮询 `GetAsyncKeyState`，自己维护按键边沿状态。**完全不用键盘钩子**，
不拦截、不吞任何系统输入。热键本身走 `RegisterHotKey` + `WM_HOTKEY`。

> 用低级键盘钩子做「按住修饰键」这种交互是有毒的：`WH_KEYBOARD_LL` 的 KEYUP 回调里
> `GetAsyncKeyState` 仍可能报告按下，导致会话永不结束；吞掉修饰键的 down/up 还会让 Win 键
> 卡在按住状态，键盘直接废掉。所以这里一条钩子都没有。

**热键移动只走一条路**
面板打开时按 `Alt + V`，`WM_HOTKEY` 负责前进一格；轮询只处理方向键、回车、Esc 和鼠标。
两者都处理会出现「按一次跳两格」。

**IPolicyConfig 的 IID**
切换默认设备要靠未公开的 `IPolicyConfig`，`CLSID` 是 `{870AF99C-171D-4F9E-AF0D-E63DF40C2BC9}`。
网上流传的 IID `{F8679F50-850A-41CF-9C72-43081D0CA13B}` 是**错的**，
`CoCreateInstance` 会直接返回 `0x80040154 (REGDB_E_CLASSNOTREG)`，切换静默失败。
正确的是 `{F8679F50-850A-41CF-9C72-430F290290C8}`。

**配置文件**
存在 `%APPDATA%\AudioSwitcher\native.ini`，只记录快捷键和首次运行标记。
不写注册表以外的位置，不碰其他音频工具的数据。

**开机自启**
写入 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` 的 `AudioSwitcher` 项，
值取当前进程自己的完整路径。启动时若发现该项指向别的路径，会自动改写成自己的——
所以换了目录重新运行一次，自启就跟着走。注意托盘菜单的勾选状态只看该项存不存在，
不比对路径。

## License

[MIT](LICENSE)
