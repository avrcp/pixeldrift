# 月隐仙阙、云海仙宗与青岚

## 月隐仙阙

1.7 的试玩在玉色湖面加入像素莲台。两侧各留一朵荷花，台面以短线刻出六处阵纹。键帽落点、青莲散瓣和双剑回礼带动阵纹与水波，三个配色会一起切换。

[像素合景](../preview/moonvale.gif)由 [moonvale.cpp](../src/moonvale.cpp) 直接绘制，和原画云海仙宗各自独立。画面左侧保留宽阔的月夜天空，远塔、长桥与提灯人控制在较小的比例。右侧山门的窗格、悬灯和水中碎影使用暖金色。湖面中间留出放置青岚的空间。仙鹤、玉蝶、飞溅水珠和花瓣由程序逐帧计算，无需加载外部动画文件。

## 1.8 的像素动效

四个像素场景在原有底图上各加一层按时间表活动的小景，配色取自场景本身的光色。下图每行是同一场景的三个时刻。

![暮色灯塔、雪夜车站、星潮与月隐仙阙的旅人](../preview/effects18-scenes.png)

- **暮色灯塔**：光束用暖白，扫到海面时挑起一条断续的金色反光。渔火小船是深紫剪影，船舷一道橙色亮边，桅灯乳白，倒影逐行变淡。归鸟是比远山更深的紫黑色折线双翼。
- **雪夜车站**：夜行列车为蓝灰车身、浅蓝腰线和暖黄车窗，车顶积一层薄雪。车头双灯把前方轨道照成扇形，车轮卷起雪沫，烟囱吐出浅灰烟气，车尾挂一盏红灯。
- **星潮**：星槎有淡紫船身、乳白桅杆和船帆，船尾一盏暖灯。尾迹沿来路取乳白与淡金两种星尘。
- **月隐仙阙**：河灯是粉莲托着乳白灯芯，水下拖一条摇曳的暖色倒影。锦鲤分白、橙、朱三段，入水和落水各留一圈涟漪。月晕每 11 秒外扩一次，落瓣为浅粉与藕色。

Q 版桌宠沿用三组配色，新增动效都画在 160 × 120 的逻辑画布上。

![Q 版青岚的剑花、音符、回礼法环、绕身花瓣、键帽星火与拖动残影](../preview/effects18-pet.png)

- **剑花**：双剑绕护手甩出一个来回，剑尖留一道渐隐的弧。
- **音符**：加倍的八分音符从右侧衣带旁升起，粉色符头配暗红投影。
- **回礼法环**：一圈宽椭圆，十二枚符文顺转，一圈金点逆转，四枚星印落在椭圆两端和下方斜角。
- **绕身花瓣**：五乘四的莲花瓣，腮红粉与玫红交替，带浅色花心、珊瑚色瓣尖和深色衬边。花瓣沿一个扁椭圆转圈，上半圈从她身后经过，下半圈从衣裙下摆前经过。
- **键帽星火**：金色光点拖五点尾迹，沿上凸的弧线飞向掌心莲台，到达时莲花增亮并吐出一颗星。
- **拖动残影**：随速度变长的白色与主题亮色短线，拖向相反的一侧。

## 云海仙宗与青岚

本版使用内置 imagegen 生成美术原稿。三个 PNG 是仓库中的构建输入。右下方桌宠可拖动，预览中的鼠标和键盘动作由程序模拟。原画、Q 版与宗门的最终交互由本地渲染器产生。

| 文件 | 用途 |
| --- | --- |
| [夜色云海仙宗](../src/assets/sect.png) | 壁纸底图，运行时叠加山雾、瀑布、飞鹤和灯火 |
| [01 青岚](../src/assets/qinglan.png) | 选中的透明原画 |
| [Q 版青岚](../src/assets/chibi.png) | 以 01 为参照单独设计的笑眼、圆脸像素形象 |

## 01 的原始提示词

创作一张原创中国仙侠修真角色透明立绘，用作精美的桌面悬浮人物候选。画面中只有一个完整的成人修仙者，正面面向观者，平视镜头，盘腿打坐，脊背挺拔，肩颈自然放松；两膝展开、交叠的小腿与衣摆完整可见，人物从发顶到衣摆占正方形画面高度约88%，上下左右都留出干净透明安全边，不裁切任何发饰或衣袖。平衡紧凑的三角形构图，正面清楚地看见五官，脸要极具魅力和个性，眼睫、鼻唇、下颌比例自然。宁静专注但有生命力。只画人物本身及紧邻身体的个人配饰，人物之外真正透明的PNG alpha，无场景，无底色，无光圈背景，无底板、座椅、台子或地面阴影，无棋盘格。不要画任何设备、键盘、鼠标、剑、文字、编号、边框、logo、水印、分镜、多视图或其他人物。精心组织明暗大色块、清晰轮廓和视觉焦点，使缩到桌宠大小也好辨认；头脸略突出，保留成年人体态，不要大头娃娃或幼童。手部解剖自然，手指准确，衣袖有清楚的重力感和层叠逻辑。
本幅独立设计：二十多岁的东方女修，温柔却清冷，柔和鹅蛋脸，柳叶弯眉，轻闭双眸，睫毛纤长，唇带一丝若有若无的笑意，一点小小朱砂花钿。乌黑亮泽的长发半挽成非常优雅的高髻，白玉兰簪和细小青玉耳坠，几缕风吹发丝贴着脸颊。身穿月白和浅青瓷色的层叠交领广袖仙衣，外深内浅的青玉色衣褶，袖边以青竹刺绣与极细冷金线点缀，长发从肩后落下，与浅色衣服形成清晰反差。双手在脐前安放于腿上，一手上托一手叠放，掌心凝出一枚微光青莲花苞。高级东方国风乙女游戏人物立绘，细腻通透的手绘赛璐璐与轻厚涂融合，肌肤莹润，线条清雅，柔和春日侧光。

## 以 01 为参考生成 Q 版的提示词

Design one adorable, ORIGINAL super-deformed chibi PIXEL ART desktop mascot sprite of the female Chinese xianxia cultivator in the reference. Use the reference only for the identity, outfit colors and lotus motif. Redesign all proportions radically as CHIBI: a VERY large round head, rounded soft cheeks, and a TINY plump compact body sitting cross-legged in meditation. A smile so cute that it is easy to recognize when shrunk to a desktop pet. Front-facing perfectly centered. The whole head including the hair bun should occupy the top 62 percent of the figure, the folded legs and robes only the lower 38 percent. Lovely bean-shaped face, closed happy curved dark lashes shaped like two little upside-down U smiles, very visible pink rectangular blush marks, tiny smiling mouth, one tiny vermilion forehead diamond. Fluffy voluminous charcoal midnight hair with chunky blue-gray highlights, soft parting, high round bun tied with jade, one LARGE ivory five-petal flower ornament to viewer's left, one golden pin. Dark hair frames both cheeks with two jaunty wavy locks and small hanging turquoise ornaments. Mint and ivory jade-green Chinese hanfu, tiny folded sleeves, two little peach hands cup a luminous simple pale yellow and green lotus in her lap. Compact seated triangle silhouette under the huge head. Cute cozy sweet calm expression with personality.
AUTHENTIC low resolution retro pixel art, as if drawn by an expert sprite artist at 72 by 80 pixels on a square grid and enlarged with nearest neighbor. Big visible even square pixels, deliberate single pixel stair-step contours, deliberate dark plum outline, second pastel edge highlights in the hair, strong clean readable color clusters, ~18 colors maximum, economical forms, solid pixel shading. Like a very beautiful premium 16-bit JRPG inventory sprite. NO painterly detail, no gradient effects, no smooth outlines, no 3d lighting, no antialiased vector style, no tiny ornaments or embroidery.
Transparent alpha background. One single complete cutout character, nearly filling a SQUARE image from top of bun to bottom of robes, everything fully contained. NO background, floor, shadow, aura, decorative frame, floating sparkles, equipment, keyboard, weapons, platform, text, watermark, or other elements. No sheet, no variants.

## 宗门构图的提示词

制作时先确定白天的建筑布局，再以这张布局图为参照重新绘制夜景。本版只内置夜景。

Create a single spectacular fine-art panoramic desktop wallpaper, landscape aspect 16:10, edge to edge. Grand establishing shot of a huge, prosperous, ancient Chinese xianxia cultivation sect in the mountains, 云海仙宗. Pure landscape only. This is a home for an entire order of cultivators, dignified, inviting, gender neutral, timeless, neither evil nor overly sweet. An exceptionally beautiful high-end hand-painted environment keyframe for a lavish Chinese animated epic with a refined, slightly painterly gouache finish, delicate confident forms, gentle atmospheric perspective and impeccable Chinese Song and Tang architectural shapes. A clear late-morning sky, warm ivory sunlight from upper left on weathered light limestone and warm dark wood, layered steel-blue and gray pine-green glazed sweeping tiled roofs, desaturated blue stone, distant blue-gray peaks and softly lit clouds. Natural restrained color, good midtone contrast, peaceful. No night or sunset color.
Camera high on a mountain terrace looking horizontally across a vast cloud-filled canyon. Strong clear atmospheric separation; a composed hierarchy of distinct shapes. A commanding broad, golden-ridged multi-tier Chinese main hall with enormous upswept eaves and a wide processional stair on a great cliff plateau centered near 60% across and 40% down, visibly the largest and most important building. The central ridge rises behind it, with powerful monumental crags towering high into clear pale blue sky. Lower temples, several roofed courtyards, and two slender Chinese timber pagodas of different heights step away into mist on neighboring separated pine-covered pinnacles at right and distant left; connect the cliffs with a magnificent arched stone viaduct spanning luminous valley mist. Two fine white vertical waterfalls plunge from the cliff below the complex into the pale sea of clouds. High cranes tiny against sky only, no close birds. In the near foreground at the very bottom a cropped, quiet stone training terrace with a few fine slab joints and restrained circular traditional inlay, open flat space, partial stone balustrade to one side, elegant wind-swept pine framing the right edge. Keep this low foreground subtle and cropped to ~bottom 15 percent. Leftmost quarter should be calmer, a graded hazy sky with soft layered blue mountains and cloud wisps for desktop icons. Sky should have breathing room. Visual priorities are the instantly readable commanding sect complex, the soaring scale of the space, the luminous drifting seas of cloud and the negative space. Luxurious, art-directed, clean silhouettes and clarity even at a small viewing size, fine elegant detail at full size. Absolutely no people, no characters, no gigantic symbols or magic glyphs, no lotus or flowers, no moon, no floating islands, no oversaturation, no sci-fi, no European castles, no modern elements, no text or writing, no red stamp, no borders, no watermarks, no UI.

## 基于宗门构图绘制夜景的提示词

Edit the supplied landscape into an exquisite dark, atmospheric nighttime Chinese xianxia wallpaper. Very important: substantially darker, sophisticated deep ink-blue night; keep the remarkable scale and composition, the exact grand monastery, the stepped architecture, main hall, roofs, bridge, foreground terrace, pine, peaks and the pair of waterfalls in their same locations. The main visual should be the immense Chinese cultivation sect floating above a deep sea of low dark clouds with scattered warm pinpoints of monastery firelight. Fully relight and repaint for deep night after the last daylight has gone, rather than overlaying a filter. A velvety midnight indigo sky with a few extremely fine stars, no sun, no visible moon, sky darkest at the upper left, subtle blue atmospheric gradient close to the distant horizon. A restrained, harmonious, quiet palette of blue-black, muted cloudy indigo, mineral blue slate and very subdued touches of old gold. No luminous white fields. Deep foreground shadows, cold light from an unseen high moon picking out just the limestone crests and slivers of silvery blue roof edges and slender falls of water. Mist is dusky blue-gray, soft, layered, luminous only relative to the cliffs. A warm glow behind a selection of small paper lattice windows of the majestic main hall, a few dim amber lanterns under the eaves of the smaller buildings and pinpoints along the stone viaduct. Tiny warm reflections, subtle spill on the stone, no over-lit roofs. Beautiful rich blacks while maintaining depth and detail. Calm neutral, grand and dignified, not ominous or spooky. Highly art-directed premium full-bleed environment painting, AAA Chinese historical fantasy with exquisite painterly finish, gorgeous volumetric air and silhouette design at desktop viewing size. Dim and uncluttered, especially the left quarter, easy to read white icons on. Remove the three white birds entirely to leave the sky empty for animated elements. Pure architecture and landscape, no people, no cranes or animals, no glyphs, no text, no bright magical effects, no watermarks. Keep 16:10 horizontal.

## 四幅像素场景的底图打磨

- 暮色灯塔：用成组的晚霞和海岸岩面替代零散云条，保留中央海面的日光反射作为视觉主线。
- 雪夜车站：以两组不同的积雪山脊建立空间层次，重画站房屋顶、雪坡和窗光在站台上的反射。
- 星潮：为两条螺旋臂分配不同冷色，增加明暗错开的尘带与星团，用暖色星核集中视线。
- 月隐仙阙：调整山谷雾带、桥影和瀑口层次，以朱红色门与暖灯区分主殿和青绿山体。

四幅仍使用 480 × 300 的原画布。改动只在缓存底图生成时绘制，不新增每帧绘制、资源或动效；改变场景时才重建。离线对照按同一时间点和粒子密度生成，不包含桌面图标、合成缩放或桌宠。

## 像素笔触动效

这轮沿用四幅已有底图。暮色灯塔让短笔触按水面深浅起伏；雪夜车站的烟从烟囱向外散开，暖灰过渡成冷蓝；星潮把小段青紫亮笔触放到原有旋臂的切线方向，两端淡入淡出；月隐仙阙用低对比的雾笔和细碎湖光代替硬直横线，月晕里用断开的冷暖弧线轻轻转过。运动集中在光、水和雾，不移动山、楼、轨道或镜头。仍使用既有动画时钟、帧率和节能策略；不增加图层依赖或单独的后台计时器。

## 新增六景

- 麦浪星夜：蓝夜和暖色麦田，掠过麦尖的风按位置推进；左侧夜空留给桌面图标。
- 矩阵 · 代码雨、雨巷、构造空间：分别以字符纵流、潮湿街道、会向远处消退的网格表现不同空间。使用自绘像素，不含电影截图、标记或素材。
- 海岸夜航：取材于当前桌面的火箭发射构图，右侧橙色尾焰、低空烟雾和水面碎光动态绘制，保留左边暗区。参考图不会进入项目。

- 信号与系统：无标题、图表或说明。共十三组数学式，含傅里叶、拉普拉斯、Z 变换、二维旋转、香农容量和采样，以及负反馈、理想 PID、标准二阶系统、状态空间、频响、离散状态递推与采样时极点映射。切换时沿弧线错峰聚散，短暂叠加青紫细尾和过场线；停留时只在固定的字形边缘扫过微光。背景色和静态背景纹理保持不变，左侧留给桌面图标。

原有雪夜车站的烟羽和雪粒现在共用同一阵风；月隐仙阙的瀑布水线接着落水点的涟漪和雾滴，不再各按独立节拍闪动。

「信号与系统 · 柔光」为独立场景：沿用 13 组纯公式和深色基调，以 Windows 数学字形缓存和平滑光线绘制。像素版「信号与系统」不受影响。
