# 浮光 PixelDrift · 技术选型

## 1.7 的莲台与帧率调度

试玩的月隐仙阙从同一份 `PetPose` 读取敲击余波、连击强度、散瓣时间和回礼状态。场景先绘制水波，再叠加莲台和角色，桌宠与场景的反馈因此在同一帧出现。莲台使用固定坐标和有界像素绘制，沿用月隐仙阙的缓冲区。独立 Q 版桌宠也使用双剑回礼动作与同一像素绘制器。

试玩根据最近一次动作，在当前帧率上限内选择 20、12 或 6 FPS。进入休眠后降到 6 FPS，新输入使帧调度恢复。菜单、暂停和供电限制仍由引擎管理。调速时沿用上次呈现时间，场景动画按经过时间推进。

合成时为 1 倍像素路径预裁边界，跳过透明像素，直接覆盖不透明像素。像素桌宠按首次使用的配色缓存键盘和鼠标的静态像素行，落点再覆盖按下的键帽或鼠标按钮。缓存每种配色约 23 KB，无逐帧堆分配。见[本版验证](benchmarks.md)。

## 1.6 的像素动画与互动试玩

- 第九景 `moonvale` 在场景表末尾追加，沿用前八景的编号。静态部分包括远山、寺塔、星空、石桥和湖岸。场景只在切换时绘制底图。动态层负责星光、仙鹤、云带、流星、灯火、提灯行人、瀑布与倒影。像素画布使用两块 480 × 300 的 32 位缓冲，合计 1,152,000 字节，未计输出后端。
- 桌宠和试玩共用 `PetMotion` 与 `drawPixelPet`。右剑按输入时刻计算飞行进度，移向鼠标用 200 毫秒，点击时缩至 92 毫秒。鼠标停止后等待 760 毫秒再自动折返。键盘打断会从当前进度回程，立即点击时不会继承上一次鼠标接触的停顿。像素画风单独计算抬升弧线，原画继续使用原有位置算法。
- 连续有效敲击的间隔小于 370 毫秒时累积节奏。第六次触发花瓣，持续约 950 毫秒。持续打字时两次散瓣至少间隔 1.35 秒。闲置 3.5 秒玉蝶开始靠近，约 5.55 秒落到发簪，约 7.65 秒起飞。输入可打断停驻，持续移动也不会反复重置起飞进度。
- 人物底光位于透明画布第一层。用一个象限计算四个方向的衰减，亮度按 67 种预乘色查表。前景仍保留脸部避让，缩放复用同一源扫描行。没有增加帧率上限或逐帧堆分配。见[1.6 的基准记录](pixel_bench_results16.csv)。
- `--chibi-preview` 单独使用。它绕过桌面实例转发，关停本次进程的独立桌宠，只把预览窗口的交互送入演示状态。预览在场景画布内以整数倍叠加角色，点击位置复用当前后端的裁切换算。不写配置，关闭窗口即结束。

## 1.5 的 Q 版动画

Q 版使用原有的 78 × 78 人物素材和 160 × 120 逻辑画布。眼睑、眼神高光、嘴形、蝴蝶翅膀和掌心莲花按整数像素绘制。原始衣裙和发簪保留，表情随动作切换，休眠时以低帧率绘制闭眼和飘动的睡眠符号。

- 输入只推进动画计时。六个虚拟键帽和一个鼠标落点各保存一个短期特效时间。按键序列仅对应桌宠左右手的轮换位置。原始键值不进入动画状态。
- 紧密连续的敲击会逐步提高莲花亮度和展开程度。中断后强度衰减，下一段输入重新计数。主动暂停、隐藏后恢复或切换输入开关时，已有的动画重置逻辑会清除旧动作。
- 像素版对一次落点保留 86 毫秒的接触显示，覆盖 12 FPS 的正常采样间隔。键帽余光持续不到半秒。密集滚轮通知合并到短时接触动画，避免右剑不断重置。这个时序不保证系统卡顿时每个物理输入都能独立显示。
- 将两次全画布的剑层合并改为一次在前景直接绘制，绘制时避开脸部。多边形仅扫描垂直包围范围。按目标像素中心做最近邻缩放，缓存横向索引并复用同源扫描行。没有增加逐帧堆分配，帧率和电池策略沿用旧版。测试方法与边界见[1.5 的基准记录](pixel_bench_results.csv)。

## 1.4 的云海仙宗

把宗门放在中远景，暗色山峦托住暖窗和瀑布，左上方保持空旷。人物与建筑分层，关掉桌宠即可得到纯风景。独立动画由六条云雾带、两组瀑布、远处飞鹤、窗灯、星点和台前萤火构成。雾带在局部采样两个不同速度的周期噪声场。水丝越往下越快，下缘渐隐。飞鹤按翼根和翼尖的相位差扇动翅膀。布景和动态层的对应位置写在 `src/sect.cpp`，更换底图时需要重新标定。

像素场景沿用 480 × 300，原有平滑场景沿用 800 × 500。宗门使用 1280 × 800，打包后仅在选中时解压。场景切换先准备新尺寸的工作区，成功后再替换旧画布。三个显示后端都按场景宽高取样。三种尺寸都以 16∶10 为基准。

美术原稿和提示词见[美术说明](art.md)。构建阶段通过 WIC 缩放、按行计算通道差分，并用 XPRESS Huffman 压缩。运行阶段只需要 EXE。两种人物素材的缓存按首次使用建立，原画 416 × 416，Q 版 78 × 78。轻量模式可直接打开 Q 版，无需先解压原画。

## 双剑修仙桌宠

### 开源工程对照

| 参考源码 | 观察与取舍 |
| --- | --- |
| [KuroCat 的窗口配置](https://github.com/qianyiai/KuroCat/blob/main/src-tauri/tauri.conf.json#L14-L28) | 透明、置顶、无边框且启动时不获取焦点。浮光用单独的 Win32 顶层分层窗口表达这组属性，与壁纸子窗分开。 |
| [KuroCat 的输入分发](https://github.com/qianyiai/KuroCat/blob/main/src-tauri/src/input_hook.rs#L1151-L1220)和[前端动作路由](https://github.com/qianyiai/KuroCat/blob/main/src/main.ts#L5211-L5268) | 把输入与表演分开并限制高频事件。浮光只区分敲键、移动、点击和滚动等动作。双剑交替和键帽灯序在本地生成，不对应真实键位。 |
| [Celaidon/desktop_pet 的空闲和拖动逻辑](https://github.com/Celaidon/desktop_pet/blob/main/pet_window.py#L117-L155)及[指针处理](https://github.com/Celaidon/desktop_pet/blob/main/pet_window.py#L228-L254) | 借鉴拖动时记录偏移、空闲后降低帧率的交互。浮光使用单调时钟，只在用户按住角色拖动期间检查按键释放，处理[后台窗口捕获限制](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-setcapture#remarks)。 |

### 角色和运行方式

青岚原画版保留选择的 01 立绘，使用预乘透明度插值，整个人物随呼吸轻微上下浮动。掌心莲光、剑穗和光轮各自更新。Q 版采用另外设计的笑眼像素人物与配套键鼠，在 160 × 120 画布上绘制，以最近邻方式显示。两种画风共用联动逻辑，程序不读取预览动图。

`pet_motion.h` 根据匿名输入更新每把剑的动作时间。开始打字时，左右两剑轮流下落，分别在键盘两侧各三个位置之间轮换。按下后约 66 毫秒进入触键阶段，约 260 毫秒回到悬浮姿态。鼠标点击或滚动时，右剑先移向鼠标，约 100 毫秒时到达按钮，随后抬起。鼠标动作不改写左剑的按键时间。

两种画风都从 `sword_pose.h` 取得剑尖坐标、方向与接触强度。动画版在 320 × 240 的坐标系中绘制，像素版把坐标减半。落点与键帽、按钮和光效共用坐标。自动化测试同时检查坐标和渲染后的局部像素差异。切换配色时仅替换色表。

- 基于 [UpdateLayeredWindow](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-updatelayeredwindow) 提交预乘透明色。不激活的悬浮窗可通过托盘切换穿透状态。只保留当前尺寸的 DIB，动画版额外复用 2 × 2 超采样缓冲。独立模式不建立壁纸表面，也不分配壁纸场景画布。
- 只有启动了桌宠且开启跨应用联动时才[注册原始输入](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-registerrawinputdevices)。[WM_INPUT](https://learn.microsoft.com/windows/win32/inputdev/wm-input) 到来时只依据键盘按下或释放标志及鼠标动作推进状态。键盘码与输入文本不进入动画模型。输入注册失败时保留本地动画并提示重试。锁屏、关闭屏幕、手动暂停、策略暂停或用户关闭联动时注销。
- 桌宠与壁纸共用消息循环，各自拥有下次绘制时间。桌宠交互时上限 24 FPS，省电或电池时上限 12 FPS。停止活动约 1.65 秒后降至 8 FPS，省电时为 5 FPS。18 秒后剑身逐渐下沉，约 19.4 秒后以 2 FPS 休眠。配置变化可在暂停时重绘一帧。
- 独立运行与壁纸共用程序及托盘。配置文件新增 `[pet]` 节，仅保存启用状态、外观、大小、位置、鼠标穿透及联动开关。保留旧壁纸设置、桌宠位置和大小，旧版外观编号按顺序对应新版三组配色。程序没有自动接入外部账户或编辑宿主配置。

## 1.1 的平滑动画与键鼠联动

原有三个场景的编号和最近邻采样保持不变。新场景用 800 × 500 的连续坐标画布，轻量合成与 Direct3D 11 路径均按 [DirectComposition 线性插值](https://learn.microsoft.com/windows/win32/api/dcomptypes/ne-dcomptypes-dcomposition_bitmap_interpolation_mode) 放大。GDI 回退把源图按 32 行一条做双线性缩放，避免分配一张全屏目标图。每种画布只为当前场景保留底图、工作帧和所选后端所需的缓冲。

| 场景 | 静态底图 | 每帧处理 |
| --- | --- | --- |
| 极光峡湾 | 夜空、山脊和峡湾岸线 | 按列计算两道极光，采样上方实际画面并偏移生成倒影 |
| 流光绸带 | 靛蓝与珊瑚红底色 | 计算曲线交叠和丝线间距，使用预计算的对称辉光衰减表 |
| 日蚀星环 | 星云、行星、光晕和倾斜环带 | 按轨道更新微尘，背面粒子由行星遮挡 |
| 锦鲤荷塘 | 水面焦散、荷叶和花朵 | 用行进波改变鱼体曲线，逐行裁到有鱼的区域，再绘制花瓣和水纹 |

主循环在正常绘制时检查[前台窗口](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-getforegroundwindow)和[指针位置](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-getcursorpos)。桌面模式只读取[最近输入时间](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-getlastinputinfo)，不获取击键内容。预览模式只使用自身窗口消息。桌面上的静止输入会触发光环，包括点击和滚轮，无法区分具体按键。鼠标与键盘同时动作时，桌面优先使用轨迹。

光效层保留至多 48 个轨迹段和 6 个脉冲，寿命分别为 0.92 秒和 1.45 秒。时间基于独立的单调时钟，调整场景速度不会加快联动消退或提高唤醒频率。关掉联动、切换场景、失焦与暂停都会清除活动状态。渲染每帧从干净底图重建，无须单独清除已消退的像素。

以下记录初版的调研过程与技术选型。当前版本结果见[1.1 实测](benchmarks.md)。

## 1.0 的设计目标

目标是在本机 Windows 11 x64 上运行原创像素与粒子动画。先做单主屏、一个进程、免安装、可随时退出。首版不加载网页、视频、脚本插件或在线资源。多屏独立场景和音频响应留待单屏基线稳定后再评估。

## 参考工程

| 参考 | 对实现的影响 | 局限或取舍 |
| --- | --- | --- |
| [Lively 的桌面挂载源码](https://github.com/lively-community/lively/blob/core-separation/src/Lively/Lively/Core/WinDesktopCore.cs#L137-L258) 与 [2.2.0.0 的遮挡算法](https://github.com/lively-community/lively/releases/tag/v2.2.0.0) | 识别经典和新版桌面树，定期核对挂载层。遮挡判断要覆盖两窗口并排和后台最大化。 | 0x052C 属于未文档化的 Explorer 行为。没有正确的图标层和背景层时拒绝盖住桌面。 |
| [FeatherWall 桌面源码](https://github.com/RitvikDayal/featherwall/blob/main/src/FeatherWall/Desktop/DesktopLayerHost.cs) 和 [合成经验](https://github.com/RitvikDayal/featherwall/blob/main/docs/architecture.md#rendering-a-wallpaper-on-windows-11-24h2) | 新桌面上将子窗口放在图标层之下、原背景之上。保留 DirectComposition 输出，实际验证显示效果。 | 项目报告部分系统上 GDI 可能黑屏。仅凭窗口存在或绘制 API 成功，无法判定画面已显示。 |
| [LiveWallpaper 引擎循环](https://github.com/manndevani/LiveWallpaper/blob/main/docs/ARCHITECTURE.md#engine-loop) | 分离动画和低频环境检查，动画停下时撤掉帧定时器。 | 避免主动清空进程工作集后再报内存数字，直接测稳态工作集和私有提交。 |
| [xflyover 的时间推进与像素格](https://github.com/dimap/xflyover/blob/main/package/contents/ui/PixelFlight.qml#L176-L213) | 逻辑分辨率独立于显示器，粒子位置按活动时间计算，暂停不追帧。 | Qt 的 visible 不足以判断 Windows 桌面是否可见，另做 Win32 遮挡和电源判断。 |

以上为做法调研，工程独立实现，无需安装这些项目。链接指向公开仓库，分支内容可能变化。

## 实施方案

1. 将静态像素底图和当帧缓冲各固定为 480 × 300 × 4 字节，合计约 1.10 MiB。3200 × 2000 下每张逻辑图的像素数为物理屏幕的 2.25%。此比例只描述逻辑画布，不代表总功耗、总内存或 GPU 节约比例。
2. 场景有两步。切换场景时生成底图，每帧复制底图后绘制少量运动元素。相同时间、密度和场景产生相同画面，可直接对比像素并导出预览。
3. 比较两种输出。GDI 使用局部更新，避免每帧缩放整张桌面。硬件路径使用 [DXGI 合成交换链](https://learn.microsoft.com/windows/win32/api/dxgi1_2/nf-dxgi1_2-idxgifactory2-createswapchainforcomposition) 和 [最近邻插值](https://learn.microsoft.com/windows/win32/api/dcomp/nf-dcomp-idcompositionvisual-setbitmapinterpolationmode)，只上传小画布。以本机实际可见性、CPU 和内存决定默认值。
4. 使用消息循环、低频遮挡检查和电源、会话通知。优先让被遮挡时的新增帧数为零，再优化可见时每帧成本。默认 12 FPS，电池模式降到 6 FPS，保留低帧率和手动暂停控制。
5. 控制窗口与渲染子窗口分离。桌面树变化后由控制窗口恢复，限定重试频率。配置只放在程序旁，退出销毁本进程的窗口，不改系统壁纸路径、注册表自启项或启动目录。

## 根据实测调整的默认路径

最初的两种输出分别占用了较多进程 CPU 或较多驱动内存。进一步查阅微软的 [DCompositionCreateDevice2](https://learn.microsoft.com/windows/win32/api/dcomp/nf-dcomp-dcompositioncreatedevice2)、[CreateSurfaceFromHwnd](https://learn.microsoft.com/windows/win32/api/dcomp/nf-dcomp-idcompositiondevice-createsurfacefromhwnd) 和 [分层子窗口示例](https://learn.microsoft.com/windows/win32/directcomp/how-to--animate-the-bitmap-of-a-layered-child-window) 后，增加轻量合成路径，并将其设为自动模式首选。

- 只在本进程创建 480 × 300 的分层子窗口。通过 DWMWA_CLOAK 隐去原始小窗，用它的内容创建合成视觉对象。没有改动 Explorer 的可见性、样式或图标窗口。
- 主进程使用无渲染设备的 DirectComposition 接口。每帧用一次 [UpdateLayeredWindow](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-updatelayeredwindow) 交付小图，桌面合成器执行居中与最近邻放大。三张逻辑图分别为底图、当前帧和 DIB，合计约 1.65 MiB。12 FPS 下每秒提交约 6.59 MiB 原始像素，额外的应用复制、系统合成与显示开销另计。
- GDI 路径按 8 × 8 逻辑像素比较新旧帧，合并相邻变化区域。为避免局部拉伸错位，缩放倍率向上取到 1/8 的倍数。另一个备选方案直接创建 D3D11 设备，利用编译时生成的着色器绘制到小尺寸双缓冲交换链。
- 运行时通过 [MsgWaitForMultipleObjectsEx](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-msgwaitformultipleobjectsex) 等待消息或下一次截止时间。可见时按活动秒数推进，跳过积压帧。暂停时去掉帧截止时间，只保留消息和低频检查。待机功耗不能仅凭帧数判断。
- 通知区域菜单存储偏好。桌面窗口丢失、显示参数改变或收到 TaskbarCreated 后，重新探测桌面。连接失败时先间隔 2 秒尝试，连续失败后延长至 12 秒，避免持续占用 CPU。没有可验证的承载层时不建立前台替代窗口。

详见[本机实测](benchmarks.md)。选型基于该设备上的折中。具体驱动和使用场景可能改变三者的排序。

## 验收口径

- 独立测试稳定性、不同时间的画面差异、边界裁剪、遮挡联合面积和暂停条件。实机验证图标层次、可见输出、暂停恢复和正常退出。
- 可见时以 12 FPS、默认密度、单个主屏为基线。初始目标为引擎进程平均 CPU 低于整机的 0.5%，优先争取小于 20 MiB 的工作集。记录进程私有提交和运行帧数，分开报告实际测量与估算。
- 系统桌面合成器、显示驱动、显存与电池续航不由进程 CPU 直接反映。必须单列测量边界。

## 二次开发

- `src/pet_motion.h` 把输入转换为双剑动作，`src/sword_pose.h` 计算剑尖位置、方向和接触强度。两套绘制器通过 `src/pet_art.h` 共享姿态数据。
- `src/pet_smooth.cpp` 组合原画、光轮和剑阵，`src/pet_pixel.cpp` 在独立像素原稿上绘制表情、玉蝶、莲花、剑阵与短时落点光波。`src/pet_window.cpp` 管理透明窗口、拖动、输入注册和独立刷新时机。
- `tools/bake.cpp` 用 Windows 图像组件缩放三张原稿，再压缩并由 `src/art.rc` 嵌入 EXE。运行时 `src/art.cpp` 按需解压。仓库保留了构建所需的 PNG。
- `src/canvas.h` 提供像素坐标、裁剪、混色和固定种子的随机数。
- `src/scenes.h` 中的 `World::reset` 构建静态底图。`render` 每帧复制底图，再按活动秒数和粒子密度叠加动态层。像素场景实现在 `scenes.cpp`、`snow.cpp` 与 `moonvale.cpp`，平滑画布定义在 `smooth.h`，独立的宗门动画位于 `src/sect.cpp`。
- `activity.h` 负责缩放裁切后的坐标换算和脉冲防抖，`reaction.cpp` 通过定长数组叠加短时光效。
- `desktop.cpp` 管理图标层、桌面窗口与遮挡估算。`policy.h` 决定暂停原因和目标帧率。`main.cpp` 处理桌面和预览模式、托盘及消息循环。
- `layer.cpp`、`tiles.cpp` 和 `composition.cpp` 分别负责三种输出。程序启动时延迟加载 Direct3D 库。
- 新增场景时定义底图和动态函数，将新 ID 追加在 `Scene::Count` 前，按相同顺序在 `scenes.cpp` 的注册表添加名称、命令行标识和绘制函数。补上构建列表、交互配色和测试，不要重新排列已有的持久化 ID。
