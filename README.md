# 浮光 · PixelDrift

面向 Windows x64 的轻量动态壁纸引擎。使用 C++17 和 Win32，在小画布上绘制九个动态场景，也可独立运行青岚双剑桌宠。场景与人物素材从本地加载。

![月隐仙阙的青岚双剑、莲台与湖面水波](preview/moonvale.gif)

## 构建与试玩

需要 Visual Studio 2022 或更新版本的 x64 C++ 工具链，以及含 `rc.exe` 和 `fxc.exe` 的 Windows SDK。在仓库根目录打开 PowerShell，执行下面两行。

```powershell
.\build.cmd test
.\试玩Q版青岚.cmd
```

构建在根目录生成 `PixelDrift.exe`，中间产物默认进入 `build\`。设置 `PIXELDRIFT_BUILD` 可以指定中间目录。构建前需退出正在运行的同目录 EXE。

试玩窗口可与已有壁纸实例同时运行，接收本窗口的键鼠消息。连续敲击六次会点亮莲台并触发花瓣、水波。移动、点击或滚动鼠标可以驱动右剑，单击青岚触发双剑回礼。**Tab** 换色，**1–9** 或方向键换景，**空格** 暂停，**Esc** 退出。

| 启动方式 | 用途 |
| --- | --- |
| [试玩Q版青岚.cmd](试玩Q版青岚.cmd) | 在独立窗口体验莲台联动 |
| [预览.cmd](预览.cmd) | 在独立窗口预览九个场景 |
| [月隐仙阙和Q版青岚.cmd](月隐仙阙和Q版青岚.cmd) | 将月隐仙阙设为壁纸，同时启动可拖动的 Q 版桌宠 |
| [Q版青岚.cmd](Q版青岚.cmd) | 独立启动 Q 版桌宠 |
| [云海仙宗.cmd](云海仙宗.cmd) | 启用暗色原画宗门壁纸 |
| [退出.cmd](退出.cmd) | 退出桌面实例并恢复系统背景 |

启动桌面版前，若有较早的 PixelDrift 实例在运行，先通过其托盘菜单退出。桌面版默认用 12 FPS，托盘菜单支持切换后端、密度、帧率和跨应用桌宠联动。

## 项目结构

| 路径 | 内容 |
| --- | --- |
| [`src/`](src) | 壁纸、桌宠、Win32 窗口与渲染后端 |
| [`src/assets/`](src/assets) | 构建所需的三张美术原稿 |
| [`tools/`](tools) | 编译期图像压缩和资源嵌入工具 |
| [`tests/`](tests) | 渲染、输入、桌面集成测试及绘制基准 |
| [`preview/`](preview) | 动图和静帧，供文档查阅 |
| [`docs/`](docs) | 使用、设计、美术和实测文档 |

## 开发与验证

```powershell
.\build.cmd test
.\tests\chibi_preview_test.ps1
.\tests\pixel_bench.cmd
```

试玩测试在独立副本中运行，可与现有桌面实例共存。实际挂载和跨应用联动脚本需要退出现有实例后执行。根目录中的配置、本地构建、`outputs/` 交付包与 `work/` 工作产物由 Git 忽略。

- [使用说明与命令行](docs/usage.md)
- [技术设计和开源工程调研](docs/architecture.md)
- [美术说明](docs/art.md)
- [1.7 离线绘制基准及验证边界](docs/benchmarks.md)
