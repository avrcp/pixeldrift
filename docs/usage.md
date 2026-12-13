# 浮光使用说明

## 试试键鼠联动

**九幅壁纸都默认开启联动**。单击桌面空白处或预览窗口，缓慢划过画面，会出现渐隐光迹。把鼠标停在想触发的位置，轻按一次 Shift，或在空白处轻点鼠标。暮色灯塔会飞出萤火，雪夜车站会飘散冰晶，星潮会旋出紫蓝星尘，月隐仙阙有金色光环和青碧色微光。平滑场景使用柔光、波纹与轨道形光环。打开托盘或预览右键菜单，取消“壁纸鼠标与键盘联动”即可关闭。

- 桌面获焦且指针位于主屏桌面上时，程序按当前帧率采样位置和[最近一次输入时间](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-getlastinputinfo)。指针静止、输入时间改变时触发光环。按键、点击和滚轮都可能触发，键鼠同时动作时优先显示轨迹。0.2 秒内的多次输入会合并。
- 预览窗口只处理自身收到的按键和鼠标消息。数字、方向键、空格和 Esc 用于操作窗口。普通预览按其他键会产生光环，Q 版试玩用这些按键驱动双剑。
- 不装全局键盘钩子，不存储按键内容、输入日志或鼠标历史文件。壁纸联动随窗口失焦、锁屏或暂停而停止。暂停会保留最后画面，恢复后不会重放输入。
- 可在菜单选择 **0.5、1、1.5、2 倍**动画速度。速度只改变场景时间，帧率上限和联动消退时间保持不变。

## 找找新的动效

场景里的旅人不需要输入。下面的时间从选中该场景起算，按活动秒数计，0.5 倍速时加倍。暂停期间不计时，恢复后也不会补播。

| 场景 | 看点 | 时间 |
| --- | --- | --- |
| 暮色灯塔 | 灯塔光束扫过海面，挑起一条金色反光 | 每 28 秒一轮 |
| 暮色灯塔 | 一队归鸟从右上飞向左上 | 每 47 秒一次，约 30 秒飞完 |
| 雪夜车站 | 三节夜行列车从右侧驶入，车灯照亮铁轨，车轮卷起雪沫，车尾挂红灯 | 第 8 秒首次驶入，之后每 52 秒一次 |
| 星潮 | 两艘星槎沿旋臂航行，船帆朝前，船尾灯在后，经过银心时隐入 | 每 150 秒一圈 |
| 月隐仙阙 | 河灯顺水漂移，三尾锦鲤轮流跃出水面，月晕起伏，落瓣飘向右岸 | 每尾锦鲤约 9 秒一跃，月晕每 11 秒一次 |

桌宠的新动效与输入有关，Q 版像素画风独有。

- **闲置**：停手 3 秒后双剑转一个剑花，到第 14 秒前共三次。第 11 秒起哼一段约 5.7 秒的曲子，音符从右侧衣带旁升起。任何输入都会打断并重新计时。
- **拖动**：按住桌宠窗口移动时，身后出现速度线，玉蝶被甩向相反方向。停下后半秒内消失。
- **回礼**：单击青岚时，身后展开一圈灵阵法环，约 1.7 秒后收起。
- **连续敲击**：连续三次以上进入节奏，五片花瓣绕身旋转，上半圈从她身后经过。每个键帽迸出一粒金色星火，沿弧线飞向掌心莲台，到达时莲花短暂增亮。

粒子密度影响归鸟以外的场景元素数量，50% 密度下河灯、落瓣和星槎尾迹更稀疏。

## 设为桌面

1. 双击 **PixelDrift.exe**。看不到壁纸时，按 Win + D 查看桌面。
2. 左键点击通知区域的灯塔图标，打开快捷面板。可以查看运行状态、暂停或继续、切换下一幕；在独立桌宠模式中可唤起灵阵。按 Esc 或点到其他窗口收起。右键点击图标，或再次双击 EXE，打开完整菜单。图标可能在任务栏右侧的隐藏图标里。
3. 调整场景、帧率、速度、粒子密度和键鼠联动。选择 **退出并还原桌面** 即可回到系统背景。找不到托盘时也可以双击 **退出.cmd**。

默认使用 12 FPS、100% 粒子密度。想再省电可选 6 FPS、50% 密度和电池供电时暂停。电池供电或系统节能时帧率上限自动降至 6 FPS。桌面约 95% 的采样点被不透明窗口覆盖时会暂停，间隔约 0.95 秒复查。用透明窗口、带孔窗口或特殊桌面管理器时可能误判，可在菜单关闭遮挡暂停。锁屏和息屏另行处理。

菜单变更存放在 EXE 旁的 `PixelDrift.ini`。手动暂停只对本次有效。程序不设置自启，不修改系统壁纸路径。卸载时先退出，再移除程序和不再需要的配置文件。没有安装服务或后台下载器。

## 输出方式与兼容性

- 自动模式依次尝试轻量合成、GDI 和 Direct3D 11，在创建或首帧提交失败时回退。正常运行只启用一种输出。**推荐保留自动模式**。
- 如能看到图标但画面异常，先选“重新连接桌面”。还不正常时手选另一种渲染方式。强制选定的路径失败会显示“正在重连桌面”，可随时切回自动。Windows 报告提交成功时，程序无法自行识别所有黑屏。
- 当前版本的壁纸只覆盖主屏，等比铺满并裁切边缘。按 Windows 11 x64 实测，未对不同 Windows 构建、竖屏、HDR、多显示器组合或所有第三方桌面工具作兼容保证。桌面挂载依赖 Explorer 的未公开行为。
- 查看[开源调研与设计](architecture.md)和[本机实测与边界](benchmarks.md)。

## 命令行

在程序目录打开 PowerShell。新实例支持下表的启动参数。已有实例可用 `--scene` 切换场景，通过 `--pet on`、`--pet off` 控制桌宠，并在启动桌宠时指定 `--pet-style`。单独运行桌宠时切换场景会同时开启壁纸。桌面引擎已有实例时，普通启动会显示现有实例的菜单。

```powershell
.\PixelDrift.exe --chibi-preview
.\PixelDrift.exe --scene moonvale --pet on --pet-style pixel
.\PixelDrift.exe --scene sect --pet on --pet-style pixel
.\PixelDrift.exe --pet-only --pet-style smooth --pet-theme jade --pet-size medium
.\PixelDrift.exe --scene snow --pet on --pet-style pixel --pet-lock on
.\PixelDrift.exe --pet-only --pet-input off
.\PixelDrift.exe --preview --scene koi --speed 100 --interaction on
.\PixelDrift.exe --scene tide --fps 12 --density 100 --backend auto
.\PixelDrift.exe --status | Out-String
.\PixelDrift.exe --pause
.\PixelDrift.exe --resume
.\PixelDrift.exe --reconnect
.\PixelDrift.exe --quit
```

| 参数 | 可选值 |
| --- | --- |
| `--chibi-preview` | 独立试玩 Q 版，单独使用此参数，可与桌面实例共存 |
| `--pet-only` | 单独启动桌宠，不挂载桌面。单实例运行中会唤出已有桌宠 |
| `--pet` | `on` 同时启动壁纸和桌宠，`off` 在壁纸模式中关闭桌宠 |
| `--pet-style` | `smooth` 原画、`pixel` Q 版像素 |
| `--pet-theme` | `jade` 碧玉与霜蓝、`ember` 鎏金与朱霞、`moon` 紫霄与月白 |
| `--pet-size` | `small`、`medium`、`large` |
| `--pet-lock` | `on` 鼠标穿透、`off` 可点按和拖动 |
| `--pet-input` | `on` 跨应用响应、`off` 关闭跨应用输入 |
| `--scene` | `harbor`、`snow`、`tide`、`aurora`、`silk`、`eclipse`、`koi`、`sect`、`moonvale`、`wheatnight`、`matrixrain`、`matrixalley`、`matrixgrid`、`nightlaunch`、`signals`（像素版）、`signals-silk`（柔光版） |
| `--speed` | 50、100、150、200，按百分比设置 |
| `--interaction` | `on` 或 `off` |
| `--fps` | 6、12、20、30 |
| `--density` | 50、100、150 |
| `--backend` | `auto`、`layer`、`gdi`、`gpu` |
| `--no-occlusion` | 仅用于比较性能，关闭遮挡判断并禁止保存菜单设置。锁屏、息屏及供电策略继续生效。 |

桌宠的 `pet_theme` 为 0 碧玉、1 鎏金、2 紫霄，`pet_only` 表示独立模式，`pet_frames` 是桌宠帧数，`pet_visible` 是窗口显示状态，`pet_registered` 代表当前输入注册状态。独立模式的壁纸帧率、壁纸帧数和 `zorder_ok` 均为 0。

壁纸状态输出中 `frames` 是累计成功提交的帧数，`fps` 是当前帧率上限。`state` 为 0 播放、1 手动暂停、2 遮挡、3 锁定、4 息屏、5 电池暂停、6 等待重连、7 预览最小化。`backend` 为 0 未连接、1 GDI、2 Direct3D、3 轻量合成。`zorder_ok` 只验证窗口树和顺序。`speed` 是速度百分比，`width` 和 `height` 是逻辑分辨率，`interaction` 为联动开关。退出码 1 表示参数无效，2 表示没有可控制的桌面实例，5 表示正在运行的实例还不支持所选新场景。此时可先退出旧实例，或用 `--preview --scene 名称` 单独预览新版。

## 构建和验证

使用 Visual Studio 2022 或更新的 x64 C++ 工具链和 Windows SDK，需包含 MSVC、rc 和 fxc。先退出正在运行的同目录 EXE。构建会更新当前目录的 EXE，其余产物在 build 目录。可通过环境变量 PIXELDRIFT_BUILD 指定独立的中间目录。

```powershell
.\build.cmd test
.\tests\pixel_bench.cmd
.\tests\chibi_preview_test.ps1
.\tests\desktop_test.ps1
.\tests\pet_test.ps1
.\tests\measure_pet.ps1 -Quiet
.\tests\measure.ps1 -Scene sect -Seconds 12
.\tests\measure.ps1 -Scene sect -WithPet -PetStyle pixel -Seconds 12
```

第一条编译发布版、执行核心、输入边界、桌宠和 GDI 测试，并编译可选的视觉测试。第二条只在内存中运行桌宠和像素场景的绘制基准，命令后可选填另一份源代码的根目录。第三条在隔离副本中检查试玩窗口、键鼠响应、切换场景和设置文件，可与旧版共存。其余脚本会临时启动桌宠或挂载壁纸，运行前应退出所有 PixelDrift 实例。单屏 16∶10 新版 Windows 桌面上可用 `desktop_test.ps1 -Visual` 检查原有九个场景的合成颜色。该选项短暂显示桌面缩略图，仅读取内存中的采样颜色，不保存截图。
