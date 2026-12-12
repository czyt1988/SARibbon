# MainWindowExample 图标设计规范（v3）

> 本文是 `example/MainWindowExample` 图标集的**设计依据与评审标准**。所有图标源文件在 `icon/src`
> （24×24，模板缩略图 48×64）、`icon/gallery/src`（64×64 卡片），由
> `tools/gen_example_icons.py` 解析成浅色/深色两套；`light/`、`dark/`、`gallery/light|dark/` 和
> `resouce.qrc` 都是生成物，不要手改。
>
> This document defines the icon language of the demo: grid, colour roles, shared silhouettes, the
> semantic rule for every icon, and the checklist a new icon has to pass.

---

## 1. 为什么要重画（v2 → v3）

v2 是"2.2px 描边骨架 + 一处蓝色实底"的线稿画法。线稿在 Ribbon 的实际尺寸下有三个硬伤：

| v2 的问题 | 具体表现 | v3 的处理 |
|-----------|----------|-----------|
| 线条在 20px 下发虚、发毛 | 2.2 单位描边在 20px 只有 1.8px，圆角半径 1.7px 的转角只能落 2~3 个像素，屏幕上就是阶梯状"锯齿"——**这不是渲染 bug，是造型太细** | 改用**实底块面**：轮廓由填充形状的边缘决定，抗锯齿只发生在一条长边上；细节用色块而不是细线 |
| 留白太多，图标"瘦" | 可视区 3…21，纸宽只有 10.9 单位，`file-new` 在 32px 按钮里只占 14px | 可视区扩到 **1.5…22.5**，主体 18~21 单位见方；徽标可以顶到 23.5 |
| 只有两个颜色，看不出语义 | 墨色 + 蓝，文件夹和纸长得一样，全靠轮廓区分 | 引入 **11 个令牌**：纸是浅蓝、文件夹是琥珀、软盘是蓝、勾是绿、删是红，对象和动作各有颜色 |
| 隐喻不直观 | `file-open` 是"线框文件夹 + 蓝色实心纸"，第一眼读不出"打开" | 每个家族用该领域最通用的造型（见 §5 骨架与 §7 索引） |

v3 的判断标准不是"好不好看"，而是下面三条，任何图标不达标就重画：

1. **20px 可读**：Ribbon 小按钮的图标尺寸是 20px（大按钮 32px，菜单/快速访问栏 16px），20px 下必须能分辨对象与动作。
2. **一眼知意**：不看文字标签，也能说出"这个按钮大概做什么"；做不到就换通用隐喻，不要自创。
3. **家族一致**：同类图标共享同一骨架与同一徽标位置规则，换一个图标不会破坏整排的节奏。

---

## 2. 视觉语言：实底块面 + 语义色

每个图标最多四层，从下到上：

| 层 | 作用 | 画法 |
|----|------|------|
| **主体 Body** | 说"这是什么对象"：纸、文件夹、软盘、窗口、打印机 | 实底填充，圆角 2~3；双色调（主色 + 同色系暗部）表达体积 |
| **细节 Detail** | 让主体可识别：折角、标签、标题条、文本行 | 实底小块；线宽 ≥ 2 的圆头线（文本行、箭头） |
| **徽标 Badge** | 说"这个按钮做什么" | 右下角圆形徽标（圆心 17,17，半径 6.5）填动词色 + PAPER 挖空图形 |
| **动作 Action** | 没有徽标时，直接把动作画成彩色块 | 箭头、加号、对勾、涂条 |

一句话：**对象用对象的颜色（纸=SKY/BLUE，文件夹=AMBER，窗口=SLATE），动作用动词色（增=绿，删=红，中性=蓝）**。

反例（不要这样画）：

- 用细描边勾轮廓（v2 的全部问题来源）；
- 一个图标里出现两个互不相关的强调色（视线没有落点）；
- 把"动作"画成"对象"（`show-hide-button` 画成定位针）；
- 为了"填满"把图形撑到画布边（≤ 0.5 的留白会显得比别的图标大一圈）。

---

## 3. 网格与度量

| 项目 | 值 |
|------|-----|
| 画布 | `viewBox="0 0 24 24"`，根元素 `fill="none"`，**不写** `width`/`height` |
| 可视区 | `1.5 … 22.5`；带徽标的图标主体收到 `2 … 18`，徽标可到 `23.5` |
| 最小特征 | 实底块 ≥ 2 单位见方；线宽 ≥ 2.0（20px 下约 1.7px）；孔径 ≥ 2 |
| 圆角 | 主体 2~3，细节块 0.8~1.4，徽标圆 6.5 |
| 线端/线接 | 全部 `round` |
| 网格 | 0.5 网格；平行线间距 ≥ 1.5（线之间），线心距 ≥ 3.5 |
| 细节预算 | 单个图标 ≤ 9 个图元；20px 下消失的细节必须删掉 |
| 缩放 | 禁止用 `transform="scale(…)"` 缩小细节；要小就重新画坐标 |
| 非 24 画布 | 画廊卡片 `0 0 64 64`（最小特征 5）；模板 `0 0 48 64`（最小特征 4） |
| 禁用 | `style` / `filter` / `mask` / `clip-path` / `opacity` / 渐变 / `<text>` / `<use>` / 外部引用 |

**锯齿从哪来**：Ribbon 通过 `SA::iconToPixmap()` 把 SVG 交给 `QSvgRenderer` 光栅化（见
`SARibbonToolButton::createIconPixmap`），抗锯齿一直是开着的。20px 下 1 单位 = 0.83px，1.5~2 单位的细线和
1.5 单位的小圆角无论怎么抗锯齿都只能是 1~2 个像素的阶梯；再叠上 v2 的 2.2 单位描边骨架，屏幕上就是一层毛边。
**所以"圆润"必须在设计里用块面和大圆角保证，而不是指望渲染。**

渲染链路上还有两个坑，改图标之前先确认它们没退回去：

1. **Qt5 不认 dpr**。`QIcon::pixmap(QSize)` 在 Qt5 下按**逻辑尺寸**光栅化（20px 图标永远只有 20×20），
   控件再把它按 2 倍 dpr 放大绘制 —— 150%/200% 缩放下图标必糊。`SA::iconToPixmap()` 在 Qt5 分支里改为
   「在带 dpr 的 pixmap 上 `QIcon::paint()`」，`QSvgIconEngine::paint()` 会读 painter device 的
   `devicePixelRatioF()` 按真实像素重新光栅化。Qt6 有带 dpr 的 `QIcon::pixmap()`，不受影响。
   验证：`build` 里任一二进制 + 一个 20px 的 SVG，对比 `icon.pixmap(QSize(20,20))`（20×20）与
   `SA::iconToPixmap(icon, QSize(20,20), 1.5)`（30×30, dpr 1.5）。
2. **`drawItemPixmap()` 不缩放矢量**。若把 `QIcon` 直接交给 `QStyle::drawItemPixmap`，Qt 会先取一张固定
   尺寸的位图再拉伸。图标必须走 `SA::iconToPixmap()`，不要回退成 `opt.icon.pixmap(size)`。

---

## 4. 颜色令牌与用法

生成器只替换这 11 个颜色，这就是主题机制的全部（见 `tools/gen_example_icons.py`）。源文件里**只能**出现这些十六进制值（大写）：

| 令牌 | 语义 | 浅色 | 深色 | 什么时候用 |
|------|------|------|------|-----------|
| `#1F2A37` | INK 墨色 | `#1F2A37` | `#E7EDF6` | 字形、轮廓线、箭头、×、小面积深色细节 |
| `#36414F` | SLATE 石板 | `#36414F` | `#8EA0BA` | **大面积**中性体块：打印机机身、窗口边框、托盘、剪刀刃 |
| `#FFFFFF` | PAPER 纸白 | `#FFFFFF` | `#E9EEF6` | 压在彩色实底上的挖空图形（徽标里的勾/加号/星）、小白条 |
| `#B9C6D8` | MIST 雾灰 | `#B9C6D8` | `#8FA3C2` | 纸上的文本行、次要中性块（后层纸、轨道、网格单元） |
| `#D6E4FF` | SKY 天蓝 | `#D6E4FF` | `#3F5B8C` | 纸张/卡片主体、输入框、玻璃 |
| `#2F6FED` | BLUE 蓝 | `#2F6FED` | `#4C8DF6` | 主强调：折角、徽标、箭头、软盘、开关"开" |
| `#1B4BC4` | NAVY 深蓝 | `#1B4BC4` | `#2B58C9` | 蓝色体的暗部（软盘快门、蓝色后层） |
| `#F7A928` | AMBER 琥珀 | `#F7A928` | `#FBBF24` | 文件夹、星标、高亮涂条、灯泡 |
| `#DC7F0A` | AMBERD 深琥珀 | `#DC7F0A` | `#C77D12` | 文件夹后层/标签页、琥珀色暗部 |
| `#1FA75A` | GREEN 绿 | `#1FA75A` | `#1FA75A` | 新建/添加（加号）、完成/通过（对勾）、开关"开" |
| `#E5484D` | RED 红 | `#E5484D` | `#EF4444` | 删除/移除/关闭（×、减号）、禁止 |

深色为什么这样取：深色主题的 ribbon 内容区大约 `#2B2B2B`，SKY 若沿用更暗的值会和背景糊在一起，
所以提亮到 `#3F5B8C`；BLUE/GREEN/RED 要保证"彩色实底 + PAPER 挖空"里的 PAPER 仍然可辨，
所以取中亮度的饱和色，别用刺眼的高亮色（PAPER 在深色下是 `#E9EEF6`，只用中亮底就够了）。

用法硬规则：

1. **一个图标最多 4 个颜色**（不含 PAPER 挖空）。对象色 + 暗部 + 动词色 + 一个中性色，够了。
   唯一例外是 `palette`（配色图标本身就在表达"多色"，用 SLATE 主体 + 蓝/绿/琥珀/红四个颜料孔）。
2. **徽标颜色 = 动词**：加号/对勾用 GREEN，×/减号用 RED，其它（齿轮、星、箭头、眼睛、表格…）用 BLUE。
3. **PAPER 只做挖空和小标签**（软盘标签、剪贴板纸、徽标图形、蓝底上的文本行），不要拿它画大块白色——深色主题下会刺眼。
4. **大块中性色用 SLATE，不用 INK**：INK 在深色主题下会变成近白色，机身这种大面积会发亮。
5. **"没有动作"的状态不画动词色**：`state-enabled`（空复选框）、`close`（纯 ×）保持中性。
6. **两个浅色相近的令牌不要在深色下互相比邻**：`MIST` 与 `SLATE` 在深色下非常接近，`copy` 的后层纸因此用 SKY 而不用 MIST。

---

## 5. 共享骨架（坐标直接复用，不要另画"差不多"的）

所有骨架都按 24 画布、可视区 1.5…22.5 给出。徽标类图标的主体可整体左移/上移 1~2 单位给徽标让位。

```xml
<!-- 纸张 P：主体 3..17 × 1.5..22.5，右上折角 5 -->
<path d="M5.5 1.5h6.5L17 6.5v13.5a2.5 2.5 0 01-2.5 2.5h-9A2.5 2.5 0 013 20V4a2.5 2.5 0 012.5-2.5z" fill="#D6E4FF"/>
<path d="M12 1.5V5a1.5 1.5 0 001.5 1.5H17z" fill="#2F6FED"/>
<!-- 纸上的文本行：线宽 2，y = 10.5 / 14 / 17.5 -->
<path d="M6.5 10.5h6M6.5 14h6M6.5 17.5h3.5" stroke="#B9C6D8" stroke-width="2" stroke-linecap="round"/>

<!-- 文件夹 F：2..22 × 3.5..20，后层带标签页，前层盖住后层 -->
<path d="M2 6a2.5 2.5 0 012.5-2.5h4.3l2 2.5h8.7A2.5 2.5 0 0122 8.5V17a3 3 0 01-3 3H5a3 3 0 01-3-3z" fill="#DC7F0A"/>
<path d="M2 10.5A2.5 2.5 0 014.5 8h15a2.5 2.5 0 012.5 2.5V17a3 3 0 01-3 3H5a3 3 0 01-3-3z" fill="#F7A928"/>

<!-- 软盘 S：2..22 × 2..22，右上角斜切（17.4,2 → 22,6.6），快门居中 8.4..15.6 -->
<path d="M5.2 2H17.4L22 6.6V18.8A3.2 3.2 0 0118.8 22H5.2A3.2 3.2 0 012 18.8V5.2A3.2 3.2 0 015.2 2Z" fill="#2F6FED"/>
<rect x="8.4" y="2" width="7.2" height="6" rx="0.9" fill="#1B4BC4"/>
<rect x="11.4" y="3.4" width="2.6" height="3.4" rx="0.7" fill="#D6E4FF"/>
<rect x="5.6" y="11.4" width="12.8" height="9.4" rx="1.5" fill="#FFFFFF"/>
<rect x="7.8" y="13.6" width="8.4" height="2.1" rx="1.05" fill="#2F6FED"/>
<rect x="7.8" y="17.3" width="5.2" height="2.1" rx="1.05" fill="#B9C6D8"/>

<!-- 徽标 B：圆心 17,17 半径 6.5；图形用 PAPER，线宽 2.2~2.4 -->
<circle cx="17" cy="17" r="6.5" fill="#1FA75A"/>
<path d="M14.2 17.2l2 2 3.6-4" stroke="#FFFFFF" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"/>

<!-- 窗口 W：2..22 × 3..21，标题条高 4.5 -->
<rect x="2" y="3" width="20" height="18" rx="2.6" fill="#36414F"/>
<rect x="3.5" y="7.5" width="17" height="12" rx="1.2" fill="#D6E4FF"/>

<!-- 托盘 T：线宽 2.6 -->
<path d="M2.5 12.5v5.5a3 3 0 003 3h13a3 3 0 003-3v-5.5" stroke="#36414F" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"/>

<!-- 按钮条 BB：2..22 × 5.5..18.5 -->
<rect x="2" y="5.5" width="20" height="13" rx="3" fill="#D6E4FF"/>
```

**齿轮**：独立图标用 8 齿、外径 10.5、齿根半径 8、孔径 3.3；作徽标时用 **6 齿**、外径 6.6、齿根半径 4.5、孔径 2.2
（8 齿在 20px 下每齿只有 1.4px，会糊成星形）。一律用 `fill-rule="evenodd"` 挖孔，不要用白圆盖。

**箭头**：线宽 2.6~3 的圆头线 + 实心三角箭头；箭头头部长 ≥ 4、宽 ≥ 4。

---

## 6. 语义规则

### 6.1 动词色

| 动作 | 颜色 | 画在哪 |
|------|------|--------|
| 新建 / 添加 / 插入 | GREEN | 徽标加号 |
| 完成 / 通过 / 勾选 | GREEN | 徽标对勾、复选框勾 |
| 删除 / 移除 / 关闭 | RED | 徽标 × 或减号 |
| 打开 / 导出 / 方向 | BLUE | 箭头本体 |
| 其它属性 | BLUE | 徽标、涂条、导引线 |

### 6.2 徽标语言

对象 + 动作的图标一律是"主体 + 右下角徽标"：圆心 (17,17)、半径 6.5，颜色按 §6.1，图形用 PAPER。
例外：齿轮、星这类本身就很"实"的图形可以直接当徽标（不套圆），但**必须压在主体右下角**，并保证与主体颜色不同。

### 6.3 近义图标的差别规则（评审重点）

| 图标组 | 差别方式 |
|--------|----------|
| `file-open` / `folder-*` | 打开 = 琥珀文件夹**前挡板斜开 + 浅蓝纸露出**；folder-* = 合上的文件夹 + 徽标 |
| `file-save` / `file-save-as` | 软盘 / 软盘 + 斜置铅笔 |
| `file-export` / `load-xml` / `save-xml` | 托盘 + 蓝上箭头 / 托盘 + 蓝下箭头 + `<>` / 托盘 + 蓝上箭头 + `<>` |
| `copy` / `paste` | 两页叠放（后页 MIST）/ 琥珀剪贴板 + 白纸 |
| `undo` / `redo` / `customize-reset` | 同一支蓝色回旋箭头，方向相反；`customize-reset` 额外带滑杆 |
| `show-hide-button` / `min-mode-button` / `hide-ribbon` | 按钮条 + 眼睛 / 标签条 + 向下折角 / 功能区横条 + 向上折角 |
| `ribbon-loose-*` / `ribbon-compact-*` | 面板列**有缝**（松散）vs **无缝**（紧凑）；行数 = 每列的块数 |
| `text-color` / `highlight-color` | "A" + 蓝色细底线 / "A" + 琥珀粗涂条 |
| `bullet-list` / `numbered-list` | 圆点 / 方块（编号占位） |
| `text-only` / `icon-only` | 按钮内只有文本行 / 按钮内只有一个图标块 |
| `enable` / `disable` | 绿色开关、滑块靠右 / 灰色空轨道 + 红色斜杠 |
| `visible-true` / `visible-false` | 眼睛 + 蓝瞳 / 眼睛 + 红斜杠 |
| `state-checked` / `state-enabled` / `state-disabled` | 蓝底白勾 / 空框 / 灰框 + 减号 |
| `search` / `find` / `file-inspect` | 放大镜 / 放大镜 + 文本行 / 纸 + 放大镜徽标 |

### 6.4 什么时候才允许用字母

只有**真正的字形命令**才用字母：`bold`(B)、`italic`(I)、`underline`(U)、`strikethrough`(S)、
`text-color`/`highlight-color`(A)、`font-grow`/`font-shrink`(A + 箭头)、`use-qss`({})、`load-xml`/`save-xml`(<>)。
字形一律用**实底路径**（不是细线字体），笔画粗细 ≥ 3 单位。其余一律用图形隐喻。

---

## 7. 全部图标语义索引

> 列含义：文件 = `icon/src/<name>.svg`；含义 = 该按钮在示例里的作用；造型 = 主体 + 动作。
> 所有名字与 `AppIcons::icon("<name>")` 的调用一致，**改名会直接让图标消失**。

### 7.1 通用工具

| 文件 | 含义 | 造型 |
|------|------|------|
| `search` | 搜索 | 蓝环放大镜 + 墨色手柄 |
| `settings` | 设置 | 墨色大齿轮 + 蓝色轴心 |
| `help` | 帮助 | 蓝色圆盘 + 白色 "?" |
| `info` | 信息 | 蓝色圆盘 + 白色 "i" |
| `check` | 对勾 | 绿色粗对勾 |
| `close` | 关闭 | 墨色 × |
| `chevron-down` / `chevron-right` | 展开 / 进入 | 墨色粗折角 |
| `more-horizontal` | 更多 | 三个墨色圆点 |
| `language` | 语言 / 中文 | 地球 + 蓝色子午线 |
| `palette` | 配色 / 30 套主题 | 调色板剪影 + 多色颜料孔 |
| `accent-color` | 强调色 | 蓝色颜料滴 |
| `login` | 登录 | 门框 + 蓝色进入箭头 |
| `app-logo` | 应用标志 | 蓝色圆角方块 + 白色缎带 |
| `app-btn-expand` | 展开应用按钮 | 应用按钮块 + 蓝色右箭头 |
| `test-item` | 普通按钮（弹出模式样例） | 按钮条 + 两行文本 |
| `menu-popup` | 菜单按钮（MenuButtonPopup） | 按钮条 + 分隔线 + 蓝色下三角 |
| `delayed-popup` | 延迟弹出（DelayedPopup） | 琥珀时钟 + 墨色指针 |
| `instant-popup` | 立即弹出（InstantPopup） | 琥珀闪电 |

### 7.2 文件与后台

| 文件 | 含义 | 造型 |
|------|------|------|
| `file-new` | 新建 | 浅蓝纸 + 绿色加号徽标 |
| `file-open` | 打开 | 斜开的琥珀文件夹 + 露出的浅蓝纸 |
| `file-save` | 保存 | 蓝色软盘 |
| `file-save-as` | 另存为 | 蓝色软盘 + 琥珀铅笔 |
| `file-print` | 打印 | 石板色打印机 + 白纸 |
| `file-export` | 导出 | 托盘 + 蓝色向上箭头 |
| `file-close` | 关闭文件 | 浅蓝纸 + 红色 × 徽标 |
| `file-home` | 主页 | 房子 + 蓝色门 |
| `file-account` | 关于 / 账户 | 人像剪影 |
| `file-inspect` | 检查文档 | 浅蓝纸 + 放大镜徽标 |
| `file-protect` | 保护 | 蓝色盾牌 + 白色对勾 |
| `file-share` | 共享 | 三节点网络 |
| `load-xml` | 载入 XML | `<>` + 托盘 + 蓝色向下箭头 |
| `save-xml` | 保存 XML | `<>` + 托盘 + 蓝色向上箭头 |
| `use-qss` | 载入样式表 | 蓝色花括号块 |
| `presentation-file` | 演示文稿 | 浅蓝纸 + 琥珀播放三角 |
| `template-blank` | 空白文档模板 | 48×64 浅蓝纸 + 蓝色折角 |
| `template-letter` | 信函模板 | 纸张 + 信头/正文 + 蓝色签名线 |
| `template-invoice` | 发票模板 | 纸张 + 蓝色表头 + 表格 + 琥珀合计 |
| `template-report` | 报告模板 | 纸张 + 多色柱状图 |

### 7.3 文件夹与窗口

| 文件 | 含义 | 造型 |
|------|------|------|
| `folder-checkmark` | 可勾选文件夹 | 琥珀文件夹 + 绿色对勾徽标 |
| `folder-cog` | 文件夹设置 | 琥珀文件夹 + 蓝色齿轮 |
| `folder-star` | 收藏文件夹 | 琥珀文件夹 + 蓝色圆形白星徽标 |
| `folder-stats` | 统计文件夹 | 琥珀文件夹 + 柱状图徽标 |
| `folder-table` | 表格文件夹 | 琥珀文件夹 + 表格徽标 |
| `window-new` | 新建窗口 | 窗口 + 绿色加号徽标 |
| `window-tabbed` | 标签页视图 | 窗口 + 蓝色标签页 |
| `window-cascade` | 层叠窗口 | 两个错位窗口 |
| `window-tile` | 平铺窗口 | 窗口四格 |
| `window-close-all` | 关闭全部 | 两个窗口 + 红色 × 徽标 |
| `window-frame` | 普通按钮（带系统标题栏） | 窗口 + 标题栏三按钮 |

### 7.4 Ribbon 结构

| 文件 | 含义 | 造型 |
|------|------|------|
| `layout` | 功能区布局总览 | 三标签 + 一大两小面板 |
| `ribbon-loose-1row` / `-2row` / `-3row` | 松散 1/2/3 行 | 外框 + 标签条 + **分离**面板列（每列 1/2/3 块） |
| `ribbon-compact-1row` / `-2row` / `-3row` | 紧凑 1/2/3 行 | 同上，面板列**无缝** |
| `layout-align-center` | 标签居中 | 标签组居中 + 蓝色活动标签 |
| `layout-align-right` | 标签靠右 | 标签组靠右 + 蓝色活动标签 |
| `show-hide-button` | 最小化模式按钮 | 按钮条 + 眼睛 |
| `min-mode-button` | 最小化模式 | 标签条 + 蓝色下折角 |
| `hide-ribbon` | 隐藏功能区 | 功能区横条 + 蓝色上折角 |
| `title-icon` | 标题栏图标 | 标题栏 + 蓝色图标块 |
| `panel-title` | 面板标题栏 | 面板 + 蓝色底栏 |
| `panel-spacing` | 面板间距 | 两面板 + 蓝色双向箭头 |
| `button-group` | 按钮组 | 三连按钮 |
| `insert-panel` | 在 0 号位插入面板 | 面板 + 绿色加号徽标 |
| `delete-panel` | 删除面板 | 面板 + 红色 × 徽标 |
| `remove` | 移除面板 | 面板 + 红色减号徽标 |
| `remove-page` | 移除类别页 | 标签页 + 红色 × 徽标 |
| `metrics` | 布局检查器 | 标尺 + 蓝色量测箭头 |
| `compression` | 面板压缩 | 三个按钮块 → 箭头 → 单按钮 |
| `customize` | 自定义功能区（对话框） | 三条滑杆 + 蓝色滑块 |
| `customize-reset` | 应用自定义 | 滑杆 + 蓝色循环箭头 |
| `rtl` | 从右到左布局 | 右对齐文本行 + 蓝色左向箭头 |

### 7.5 主题

| 文件 | 含义 | 造型 |
|------|------|------|
| `theme-light` | 浅色 | 琥珀太阳（八芒） |
| `theme-dark` | 深色 | 琥珀新月 + 星 |
| `theme-auto` | 跟随系统 | 半明半暗圆盘 |

### 7.6 排版与段落

| 文件 | 含义 | 造型 |
|------|------|------|
| `bold` / `italic` / `underline` / `strikethrough` | 粗体/斜体/下划线/删除线 | 实底字形（U 的下划线、S 的删除线用蓝色） |
| `text-color` | 文字颜色 | "A" + 蓝色底线 |
| `highlight-color` | 高亮颜色 | "A" + 琥珀粗涂条 |
| `font-grow` / `font-shrink` | 增大/减小字号 | "A" + 蓝上/下箭头 |
| `align-left` / `-center` / `-right` / `-justify` | 左/中/右/两端对齐 | 蓝色导引条 + 墨色文本行 |
| `indent-increase` / `indent-decrease` | 增加/减少缩进 | 左侧蓝色**大**右/左箭头（头 5.8×11.6）+ 右侧三行文本 |
| `bullet-list` | 项目符号 | 蓝色圆点 + 文本行 |
| `numbered-list` | 编号列表 | 蓝色方块 + 文本行 |
| `line-spacing` | 行距 | 蓝色双向竖箭头 + 文本行 |
| `word-wrap` | 自动换行 | 文本行 + 蓝色折返箭头 |
| `long-text` | 超长文本按钮 | 按钮 + 文本行 + 蓝色省略号 |
| `set-text` | 运行时改文本 | 按钮 + 蓝色 I 型光标 |
| `text-only` | 只显示文本 | 按钮 + 蓝色文本行 |
| `icon-only` | 只显示图标 | 按钮 + 蓝色图标块 |
| `icon-size` | 图标尺寸 | 大方块 + 蓝色小方块 |

### 7.7 剪贴板与编辑

| 文件 | 含义 | 造型 |
|------|------|------|
| `copy` | 复制 | 两页叠放（后页 MIST，前页 SKY + 蓝行） |
| `paste` | 粘贴 | 琥珀剪贴板 + 白纸 + 蓝行 |
| `cut` | 剪切 | 剪刀（石板色刃 + 蓝色指环） |
| `undo` / `redo` | 撤销/重做 | 蓝色回旋箭头 |
| `find` | 查找 | 放大镜 + 文本行 |
| `replace` | 替换 | 上下两条交换箭头 |
| `format-painter` | 格式刷 | 滚筒刷（蓝色滚筒 + 墨色手柄） |

### 7.8 上下文与状态

| 文件 | 含义 | 造型 |
|------|------|------|
| `context-banner` | 上下文选项卡 | 标签条 + 琥珀上下文标签 + 面板 |
| `context-show` | 显示上下文类别 | 琥珀标签 + 眼睛 |
| `context-delete` | 删除上下文类别 | 标签条 + 面板 + 红色 × |
| `enable` | 启用（命令） | 绿色开关、滑块靠右 |
| `disable` | 禁用（命令） | 灰色空轨道 + 红色斜杠 |
| `visible-true` / `visible-false` | 显示面板 / 隐藏动作 | 眼睛 + 蓝瞳 / 眼睛 + 红斜杠 |
| `state-checked` | 已勾选状态 | 蓝底复选框 + 白勾 |
| `state-enabled` | 可用（未勾选） | 空复选框 |
| `state-disabled` | 不可用 | 灰框 + 减号 |
| `unlock` | 解锁 | 琥珀锁体 + 打开的锁梁 |

### 7.9 控件与图库

| 文件 | 含义 | 造型 |
|------|------|------|
| `widget-calendar` | 日历控件 | 日历 + 红色表头 |
| `widget-check` | 复选框控件 | 复选框 + 绿色勾 |
| `widget-combo` | 下拉框控件 | 下拉框 + 蓝色箭头 |
| `widget-grid` | 网格控件 | 3×3 网格 |
| `widget-slider` | 滑杆控件 | 轨道 + 蓝色大滑块 |
| `widget-text` | 文本框控件 | 输入框 + 蓝色光标 |
| `gallery` | 图库（缩略图网格） | 卡片 + 三块彩色缩略图 |
| `gallery-add` | 图库的"添加项" | 卡片 + 绿色加号 |

### 7.10 画廊卡片（64×64，`icon/gallery/src`）

统一为"浅蓝卡片 + 蓝色折角 + 类型图形"：`tile-audio`（音符）、`tile-cloud`（云）、
`tile-code`（`</>`）、`tile-docx`（W）、`tile-folder`（琥珀文件夹）、`tile-image`（山与太阳）、
`tile-pdf`（PDF 字标）、`tile-pptx`（柱状图）、`tile-txt`（文本行）、`tile-video`（播放）、
`tile-xlsx`（表格 + 绿色单元格）、`tile-zip`（拉链）。

`tile-style-*` 是 Home → Styles 画廊的样式预览卡，同样用卡片骨架，但卡内画的是段落预览而不是文件类型：
`tile-style-normal`（一行墨色正文 + 两行雾灰）、`tile-style-title`（一条 9 单位高的墨色大标题 + 三行正文）、
`tile-style-heading`（一条蓝色标题 + 三行正文）。三条的正文行位置一致，并排时标题层级的差异一眼可辨。

---

## 8. 提交前自检清单

- [ ] 20px 下（Ribbon 小按钮）能认出对象、也能认出动作；16px 下不糊成一团。
- [ ] 主体是实底块面，没有细线勾的轮廓；所有线宽 ≥ 2。
- [ ] 图形撑满可视区（lint 报告的 bbox 长边 ≥ 17、短边 ≥ 8），且没有贴到画布边。
- [ ] 颜色全部是 §4 的令牌（lint 会报错），一个图标 ≤ 4 色 + PAPER 挖空。
- [ ] 动词色用对：加号/对勾 GREEN，×/减号 RED，其余 BLUE。
- [ ] 徽标在右下角 (17,17) r6.5；同类图标主体位置一致。
- [ ] `viewBox` 与所在目录约定一致（24 / 64 / 48×64），根元素 `fill="none"`，没有 `width`/`height`。
- [ ] 名字没有改（改名等于删除图标），且 `icon/src` 里有对应源文件。
- [ ] `python tools/lint_example_icons.py` 无 error；`python tools/preview_example_icons.py --names … --zoom 4` 看过 20px 放大效果。
- [ ] 深色模式看一遍：大块中性色用 SLATE 而不是 INK；PAPER 没有铺成大面积。

## 9. 生成与预览

```powershell
# 1. 只改 icon/*/src，然后重生成浅色/深色与 resouce.qrc
python tools/gen_example_icons.py
python tools/gen_example_icons.py --check

# 2. 规则检查（需要 PySide6 或 PyQt6）
python tools/lint_example_icons.py
python tools/lint_example_icons.py --gallery

# 3. 接触表：直接从设计源渲染，浅色/深色各一张；--zoom 4 把 20px 实际像素放大 4 倍
python tools/preview_example_icons.py --out .shots/icons --mode both
python tools/preview_example_icons.py --names file-new,file-open --mode both --zoom 4

# 4. 真正在界面里看：示例可以离屏截图
build\...\MainWindowExample.exe --capture-shot shot.png --capture-shot-theme 103 --capture-shot-tab 1
```

## 10. 变更记录

| 版本 | 内容 |
|------|------|
| v1 | 1.75px 线稿 + 装饰性蓝点；`show-hide-button` 等若干图标语义不明 |
| v2 | 2.2px 骨架 + 实底强调；统一六套骨架；重定 20 余个抽象图标的语义 |
| v3（本版） | 线稿改为**实底块面**；可视区 3…21 扩到 1.5…22.5；令牌从 4 个扩到 11 个（纸/文件夹/软盘/动词各有颜色）；引入右下角徽标语言；新增 `tools/lint_example_icons.py` 与 `tools/preview_example_icons.py` |
| v3.1 | `file-save` 按 3.5 寸软盘重画（右上斜切 + 居中快门 + 白标），`file-save-as` 同步；`file-export` 箭头改为几何居中；`indent-increase`/`indent-decrease` 箭头放大近一倍，20px 下左右方向可辨；新增 `tile-style-*` 三张样式预览卡 |
