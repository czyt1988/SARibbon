# MainWindowExample 图标设计规范（v2）

> 本文是 `example/MainWindowExample` 图标集的**设计依据与评审标准**。所有图标源文件在 `icon/src`
> （24×24）、`icon/gallery/src`（64×64 卡片）、`template-*.svg`（48×64 模板），由
> `tools/gen_example_icons.py` 解析成浅色/深色两套；`light/`、`dark/`、`gallery/light|dark/` 和
> `resouce.qrc` 都是生成物，不要手改。
>
> This document defines the icon language of the demo: grid, weight, colour roles, shared
> silhouettes, the semantic rule for every icon, and the checklist a new icon has to pass.

---

## 1. 为什么要重画（v1 → v2）

v1 是"细线稿 + 一个蓝色色块"的画法，问题集中在三处：

| v1 的问题 | 具体表现 | v2 的处理 |
|-----------|----------|-----------|
| 视觉重量太轻 | 1.75px 描边，20px 显示时发灰、像未完成的草图 | 主描边提到 **2.2px**，并引入实底块面 |
| 强调色只是装饰 | 蓝色小圆点/小方块与语义无关 | 强调色**只画"动作"**：箭头、加号、对勾、涂条、状态 |
| 隐喻过于抽象 | `show-hide-button` 画成了地图定位针，`theme-auto` 是半圆加散乱弧线，`min-mode-button`/`hide-ribbon`/`show-hide-button` 三个图标互相不可区分 | 逐个重定语义（见 §7 索引），同一家族用同一套骨架 + 明确的差别规则 |

v2 的判断标准不是"好不好看"，而是下面三条，任何图标不达标就重画：

1. **20px 可读**：Ribbon 小按钮的图标尺寸是 20px（大按钮 32px），20px 下必须能分辨家族与动作。
2. **一眼知意**：不看文字标签，也能说出"这个按钮大概做什么"；做不到就换通用隐喻，不要自创。
3. **家族一致**：同类图标共享同一骨架与同一强调位置规则，换一个图标不会破坏整排的节奏。

---

## 2. 视觉语言：实底强调 + 描边骨架

每个图标最多三层，从上到下：

| 层 | 作用 | 画法 |
|----|------|------|
| **骨架 Chassis** | 说"这是什么对象"：纸、文件夹、窗口、面板、按钮、控件 | 2.2px 圆头描边；容器圆角统一；必要时实底（窗口标题条、面板块、开关轨道） |
| **细节 Detail** | 让骨架可识别：折角、标题条、表格线、刻度 | 1.8–2.2px 描边，或用实底小块 |
| **强调 Accent** | 说"这个按钮做什么" | **唯一一处** `#2F6FEB`，实底块或 2.2–2.6px 的动势线 |

一句话：**对象用墨色，动作用蓝色**。

反例（不要这样画）：

- 蓝色圆点当装饰（v1 的 `search`、`settings`、`folder-*` 都这么干过）；
- 一个图标里出现两处以上蓝色（视线没有落点）；
- 把"动作"画成"对象"（`show-hide-button` 画成定位针）。

---

## 3. 网格与度量

| 项目 | 值 |
|------|-----|
| 画布 | `viewBox="0 0 24 24"`，根元素 `fill="none"` |
| 可视区 | `3 … 21`（18×18），描边外沿落在 `2 … 22` |
| 主描边 | `2.2`（骨架与细节） |
| 字形描边 | `2.4`（B / I / U / S / A、折角箭头、对勾） |
| 强调实底最小尺寸 | 24 画布上 ≥ 3.5px，保证 20px 显示时仍有 3px |
| 圆角 | 容器 `2.0–2.6`，小块 `0.8–1.2`，胶囊 `3.4–3.6` |
| 线端/线接 | 全部 `round` |
| 网格 | 0.5 网格；平行线间距 ≥ 3 |
| 细节预算 | 单个图标 ≤ 6 个图元；20px 下消失的细节必须删掉 |
| 非 24 画布 | 画廊卡片 `0 0 64 64`（描边 2.6–3.2）；模板 `0 0 48 64`（描边 2.4） |

描边为什么是 2.2 而不是 1.75：在 20px 下 2.2 渲染约 1.83px，仍是满像素，但比 1.75 明显更"实"；
再粗（2.6+）会让 24px 下的双线细节（表格、折角）糊在一起。

---

## 4. 颜色令牌与用法

生成器只替换这四种颜色，这就是主题机制的全部（见 `tools/gen_example_icons.py`）：

| 令牌 | 语义 | 浅色 | 深色 | 什么时候用 |
|------|------|------|------|-----------|
| `#26313D` | INK 墨色 | `#26313D` | `#E4EAF2` | 骨架、细节、字形、实底块 |
| `#2F6FEB` | ACC 强调 | `#2F6FEB` | `#6AA6FF` | **唯一**的"动作/状态"标记 |
| `#F59E0B` | ACC2 次强调 | `#D97706` | `#FBBF24` | 只留给"收藏/星标"这类情感语义 |
| `#FFFFFF` | ONACC | `#FFFFFF` | `#10161F` | 仅当图形**必须**压在实底上时使用（本集已全部改用挖空，见下） |

两条硬规则：

1. **禁止用白色当挖空**。需要"镂空"时用 `fill-rule="evenodd"` 把形状挖掉，让底色透出来——
   这样图标在白色卡片、浅灰 Ribbon、深色标题栏上都成立。例：`state-checked` 的对勾、
   `info` 的 "i"、`folder-cog` 的齿轮内圈、`show-hide-button` 的瞳仁底色。
2. **"关闭/禁用"状态不画强调色**。`close`、`state-enabled`、`state-disabled` 是纯墨色，
   因为"没有动作"本身就是语义；`state-disabled` 额外用 `opacity="0.45"` 表达不可用。

---

## 5. 造型基元（可直接复用）

下列坐标是整套图标的公共骨架，新图标优先复用，不要临时另画一个"差不多"的形状。

```xml
<!-- 纸张（file-* / template-*）: 6.6..17.5 x 3.5..20.5，折角 4.4 -->
<path d="M8.3 3.5h4.8L17.5 7.9v10.4a1.7 1.7 0 01-1.7 1.7H8.3a1.7 1.7 0 01-1.7-1.7V5.2a1.7 1.7 0 011.7-1.7z"
      stroke="#26313D" stroke-width="2.2"/>
<path d="M13.1 3.5v2.7a1.7 1.7 0 001.7 1.7h2.7" stroke="#26313D" stroke-width="2.0"/>

<!-- 文件夹（folder-*） -->
<path d="M3.6 8.2A2.6 2.6 0 016.2 5.6h2.6l2 2.2h7A2.6 2.6 0 0120.4 10.4v6.4a2.6 2.6 0 01-2.6 2.6H6.2a2.6 2.6 0 01-2.6-2.6z"/>

<!-- 窗口（window-*）: 3.4..20.6 x 4.6..19.4，标题条在 y=9.4 -->
<rect x="3.4" y="4.6" width="17.2" height="14.8" rx="2.4" stroke="#26313D" stroke-width="2.2"/>
<path d="M3.8 9.4h16.4" stroke="#26313D" stroke-width="1.9"/>

<!-- 功能区示意图（layout / ribbon-*）: 外框 + 标签条 + 面板块 -->
<rect x="3.4" y="4.6" width="17.2" height="14.8" rx="2.4" stroke="#26313D" stroke-width="2.0"/>
<path d="M3.8 8.9h16.4" stroke="#26313D" stroke-width="1.9"/>

<!-- 按钮条（toolbutton / popup 演示） -->
<rect x="3.5" y="5.6" width="17" height="12.8" rx="2.6" stroke="#26313D" stroke-width="2.2"/>

<!-- 托盘（导入/导出） -->
<path d="M4.6 13.4v4.8a1.8 1.8 0 001.8 1.8h11.2a1.8 1.8 0 001.8-1.8v-4.8" stroke="#26313D" stroke-width="2.2"/>
```

**折角（fold）**：纸张剪掉右上角后，用"斜边 + 折痕折线"表达，折角区域填 ACC；
画廊卡片与模板都用同一手法（`M32 5 48 21H37a5 5 0 01-5-5z`，48 画布对应 `M31 3.5 42 14.5H34.5a3.5 3.5 0 01-3.5-3.5z`）。

---

## 6. 语义规则

### 6.1 强调色 = 动词

| 动作类型 | 强调画在哪 |
|----------|-----------|
| 新建 / 添加 | 加号 |
| 删除 / 关闭 | ×（或用减号表示"移除"） |
| 方向 | 箭头本体（含实心箭头头部） |
| 状态 | 开=蓝色轨道/蓝色实底；关=墨色 + 斜杠；禁用=降透明度 |
| 属性 | 属性条本身（对齐导引线、行距双箭头、涂条） |

### 6.2 近义图标的差别规则（评审重点）

| 图标组 | 差别方式 |
|--------|----------|
| `show-hide-button` / `min-mode-button` / `hide-ribbon` | 按钮条+眼睛（"那个按钮"）/ 标签条+下折角（收成标签）/ 功能区横条+上折角（整条升起） |
| `layout-align-center` / `layout-align-right` / `layout` | 标签组居中 / 靠右 / 混合面板，均由同一"标签+面板"骨架拼装 |
| `ribbon-loose-*` / `ribbon-compact-*` | 面板列**有缝**（松散）vs **无缝+挖空分隔**（紧凑）；行数由实底条带数直接读出 |
| `text-color` / `highlight-color` | "A"+细底线（2.8）/ "A"+粗涂条（4.2） |
| `bullet-list` / `numbered-list` | 圆点（项目符号）/ 方块（编号列） |
| `text-only` / `icon-only` | 按钮内只有文本行 / 按钮内只有图标块 |
| `state-checked` / `state-enabled` / `state-disabled` | 蓝色实底+挖空勾 / 空框 / 45% 透明框+减号 |
| `enable` / `disable` | 开关轨道填蓝、滑块靠右 / 空轨道+斜杠 |
| `visible-true` / `visible-false` | 眼睛+蓝瞳 / 眼睛+蓝斜杠 |
| `undo` / `redo` / `customize-reset` | 弧线方向 + 箭头；`customize-reset` 额外带滑杆，避免与"刷新"混淆 |
| `load-xml` / `save-xml` | 同一"`<>` + 托盘"骨架，箭头向下（导入）/ 向上（保存） |
| `file-save` / `file-save-as` | 软盘（保存）/ 纸页+铅笔（另存为） |
| `search` / `find` / `file-inspect` | 放大镜+蓝手柄 / 放大镜+文本行 / 放大镜+文档行 |

### 6.3 什么时候才允许用字母

只有**真正的字形命令**才用字母：`bold`(B)、`italic`(I)、`underline`(U+"_")、`strikethrough`(S)、
`text-color`/`highlight-color`(A)、`font-grow`/`font-shrink`(A+箭头)。其余一律用图形隐喻——
这正是 v1 里 `theme-auto`、`metrics`、`app-btn-expand` 之类"看着像字母又不认识"的教训。

---

## 7. 全部图标语义索引

> 列含义：文件 = `icon/src/<name>.svg`；含义 = 该按钮在示例里的作用；造型 = 骨架 + 强调。
> 所有名字与 `AppIcons::icon("<name>")` 的调用一致，**改名会直接让图标消失**。

### 7.1 通用工具

| 文件 | 含义 | 造型 |
|------|------|------|
| `search` | 搜索 | 放大镜骨架 + 蓝色手柄 |
| `settings` | 设置 | 实底齿轮（挖空内圈）+ 蓝色轴心 |
| `help` | 帮助 | 圆环 + 墨色 "?" + 蓝点 |
| `info` | 信息 | 蓝色实心圆盘 + 挖空 "i" |
| `check` | 对勾 | 蓝色粗对勾 |
| `close` | 关闭 | 墨色 ×（无强调色） |
| `chevron-down` / `chevron-right` | 展开 / 进入 | 墨色圆头折角（无强调色） |
| `more-horizontal` | 更多 | 三个墨色圆点（无强调色） |
| `language` | 语言 / 中文 | 地球 + 蓝色子午线 |
| `palette` | 配色 / 30 套主题 | 蓝色调色板剪影 + 挖空颜料孔 |
| `accent-color` | 强调色 | 实心蓝色颜料滴 |
| `login` | 登录 | 门框 + 蓝色进入箭头 |
| `app-logo` | 应用标志 | 蓝色圆角方块 + 三条墨色缎带线 |
| `app-btn-expand` | 展开应用按钮 | 按钮方块 + 蓝色右箭头 |
| `test-item` | 普通按钮（弹出模式样例） | 按钮条 + 两行文本 |
| `menu-popup` | 菜单按钮（QToolButton MenuButtonPopup） | 按钮条 + 分隔线 + 蓝色下三角 |
| `delayed-popup` | 延迟弹出（DelayedPopup） | 时钟 + 蓝色指针 |
| `instant-popup` | 立即弹出（InstantPopup） | 蓝色闪电 |

### 7.2 文件与后台

| 文件 | 含义 | 造型 |
|------|------|------|
| `file-new` | 新建 | 纸张 + 蓝色加号 |
| `file-open` | 打开 | 文件夹骨架 + 蓝色文档 + 墨色前挡板 |
| `file-save` | 保存 | 软盘 + 蓝色标签区 |
| `file-save-as` | 另存为 | 纸张 + 蓝色铅笔 |
| `file-print` | 打印 | 打印机 + 蓝色出纸 |
| `file-export` | 导出 | 托盘 + 蓝色向上箭头 |
| `file-close` | 关闭文件 | 纸张 + 蓝色 × |
| `file-home` | 主页 | 房子 + 蓝色门 |
| `file-account` | 关于 / 账户 | 人像 + 蓝色头像点 |
| `file-inspect` | 检查文档 | 放大镜 + 蓝色文本行 |
| `file-protect` | 保护 | 盾牌 + 蓝色对勾 |
| `file-share` | 共享 | 三节点网络 + 蓝色节点 |
| `load-xml` | 载入 XML | `<>` + 托盘 + 蓝色向下箭头 |
| `save-xml` | 保存 XML | `<>` + 托盘 + 蓝色向上箭头 |
| `use-qss` | 载入样式表 | 花括号 + 蓝色圆点 |
| `presentation-file` | 演示文稿 | 纸张 + 蓝色播放三角 |
| `template-blank` | 空白文档模板 | 48×64 纸张 + 蓝色折角 |
| `template-letter` | 信函模板 | 纸张 + 蓝色折角 + 信头/正文 + 蓝色签名线 |
| `template-invoice` | 发票模板 | 纸张 + 蓝色折角 + 蓝色表头 + 表格线 + 蓝色合计 |
| `template-report` | 报告模板 | 纸张 + 蓝色折角 + 蓝色柱状图 |

### 7.3 文件夹与窗口

| 文件 | 含义 | 造型 |
|------|------|------|
| `folder-checkmark` | 可勾选文件夹 | 文件夹 + 蓝色勾 |
| `folder-cog` | 文件夹设置 | 文件夹 + 蓝色齿轮（缩放自 `settings` 同一路径） |
| `folder-star` | 收藏文件夹 | 文件夹 + 蓝色星 |
| `folder-stats` | 统计文件夹 | 文件夹 + 蓝色柱状图 |
| `folder-table` | 表格文件夹 | 文件夹 + 蓝色表格 |
| `window-new` | 新建窗口 | 窗口 + 蓝色加号 |
| `window-tabbed` | 标签页视图 | 窗口 + 蓝色标签页 |
| `window-cascade` | 层叠窗口 | 两个错位窗口 + 蓝色标题条 |
| `window-tile` | 平铺窗口 | 窗口四格 + 蓝色格 |
| `window-close-all` | 关闭全部 | 两个窗口 + 蓝色 × |
| `window-frame` | 普通按钮（带系统标题栏） | 窗口 + 标题栏三按钮（蓝/墨） |

### 7.4 Ribbon 结构

| 文件 | 含义 | 造型 |
|------|------|------|
| `layout` | 功能区布局总览 | 三标签 + 一大两小面板，其中一块蓝 |
| `ribbon-loose-1row` / `ribbon-loose-2row` / `ribbon-loose-3row` | 松散 1/2/3 行 | 外框+标签条 + **分离**面板列（行数=条带数），左列蓝 |
| `ribbon-compact-1row` / `ribbon-compact-2row` / `ribbon-compact-3row` | 紧凑 1/2/3 行 | 同上，但面板**连续**、用挖空缝分隔，左列蓝 |
| `layout-align-center` | 标签居中 | 标签组居中 + 蓝色活动标签 |
| `layout-align-right` | 标签靠右 | 标签组靠右 + 蓝色活动标签 |
| `show-hide-button` | 最小化模式按钮（显示/隐藏功能区） | 按钮条 + 蓝色眼睛 |
| `min-mode-button` | 最小化模式 | 标签条 + 蓝色下折角 |
| `hide-ribbon` | 隐藏功能区 | 功能区横条 + 蓝色上折角 |
| `title-icon` | 标题栏图标 | 标题栏 + 蓝色图标块 |
| `panel-title` | 面板标题栏 | 面板 + 蓝色底栏（示例的面板标题在底部） |
| `panel-spacing` | 面板间距 | 两面板 + 蓝色双向箭头 |
| `button-group` | 按钮组 | 三连按钮 + 中间蓝 |
| `insert-panel` | 在 0 号位插入面板 | 面板 + 蓝色加号 |
| `delete-panel` | 删除面板 | 面板 + 蓝色 × |
| `remove` | 移除面板 | 面板 + 蓝色减号 |
| `remove-page` | 移除类别页 | 标签页骨架 + 蓝色 × |
| `metrics` | 布局检查器 | 标尺 + 蓝色量测箭头 |
| `compression` | 面板压缩 | 三个按钮块 → 箭头 → 蓝色单按钮 |
| `customize` | 自定义功能区（对话框） | 三条滑杆 + 蓝色滑块 |
| `customize-reset` | 应用自定义（Customize and Apply） | 滑杆 + 蓝色循环箭头 |
| `rtl` | 从右到左布局 | 右对齐文本行 + 蓝色左向箭头 |

### 7.5 主题

| 文件 | 含义 | 造型 |
|------|------|------|
| `theme-light` | 浅色 | 太阳（八芒）+ 蓝色核心 |
| `theme-dark` | 深色 | 新月实底 + 蓝色星 |
| `theme-auto` | 跟随系统 | 圆盘左半填蓝（明/暗各半） |

### 7.6 排版与段落

| 文件 | 含义 | 造型 |
|------|------|------|
| `bold` / `italic` / `underline` / `strikethrough` | 粗体/斜体/下划线/删除线 | 字形（U、S 的线用蓝色） |
| `text-color` | 文字颜色 | A + 蓝色细底线 |
| `highlight-color` | 高亮颜色 | A + 蓝色粗涂条 |
| `font-grow` / `font-shrink` | 增大/减小字号 | A + 蓝色上/下箭头 |
| `align-left` / `align-center` / `align-right` / `align-justify` | 左/中/右/两端对齐 | 蓝色对齐导引条 + 墨色文本行（长度差异表达对齐方式） |
| `indent-increase` / `indent-decrease` | 增加/减少缩进 | 蓝色右/左箭头 + 文本行 |
| `bullet-list` | 项目符号 | 蓝色圆点 + 文本行 |
| `numbered-list` | 编号列表 | 蓝色方块（编号占位）+ 文本行 |
| `line-spacing` | 行距 | 蓝色双向竖箭头 + 文本行 |
| `word-wrap` | 自动换行 | 文本行 + 蓝色折返箭头（换到下一行） |
| `long-text` | 超长文本按钮（带菜单/换行） | 按钮 + 文本行 + 蓝色省略号 |
| `set-text` | 运行时改文本 | 按钮 + 蓝色 I 型光标 |
| `text-only` | 只显示文本 | 按钮 + 两行蓝色文本 |
| `icon-only` | 只显示图标 | 按钮 + 蓝色图标块 |
| `icon-size` | 图标尺寸 | 大墨色方块 + 蓝色小方块 |

### 7.7 剪贴板与编辑

| 文件 | 含义 | 造型 |
|------|------|------|
| `copy` | 复制 | 两页纸张，前页蓝色实底 |
| `paste` | 粘贴 | 剪贴板 + 蓝色纸张 |
| `cut` | 剪切 | 剪刀（蓝色刀刃 + 墨色指环） |
| `undo` / `redo` | 撤销/重做 | 墨色回旋弧 + 蓝色箭头 |
| `find` | 查找 | 放大镜 + 文本行 + 蓝色手柄 |
| `replace` | 替换 | 上下两条交换箭头（下条蓝） |
| `format-painter` | 格式刷 | 画笔（墨色笔身 + 蓝色笔尖） |

### 7.8 上下文与状态

| 文件 | 含义 | 造型 |
|------|------|------|
| `context-banner` | 上下文选项卡（Context 1/2） | 标签条 + 蓝色上下文标签 + 面板 |
| `context-show` | 显示上下文类别 | 蓝色标签 + 眼睛 |
| `context-delete` | 删除上下文类别 | 标签条 + 面板 + × |
| `enable` | 启用（命令） | 开关轨道填蓝、滑块靠右 |
| `disable` | 禁用（命令） | 空轨道 + 蓝色斜杠 |
| `visible-true` / `visible-false` | 显示面板 / 隐藏动作 | 眼睛 + 蓝瞳 / 眼睛 + 蓝斜杠 |
| `state-checked` | 已勾选状态 | 蓝色实底复选框 + 挖空对勾 |
| `state-enabled` | 可用（未勾选） | 空复选框（无强调色） |
| `state-disabled` | 不可用 | 45% 透明度复选框 + 减号（无强调色） |
| `unlock` | 解锁 | 开锁 + 蓝色锁孔 |

### 7.9 控件与图库

| 文件 | 含义 | 造型 |
|------|------|------|
| `widget-calendar` | 日历控件 | 日历 + 蓝色表头 |
| `widget-check` | 复选框控件 | 复选框 + 蓝色勾 |
| `widget-combo` | 下拉框控件 | 下拉框 + 蓝色箭头 + 列表 |
| `widget-grid` | 网格控件 | 3×3 网格，中间蓝 |
| `widget-slider` | 滑杆控件 | 轨道 + 蓝色大滑块 |
| `widget-text` | 文本框控件 | 输入框 + 蓝色光标 |
| `gallery` | 图库（缩略图网格） | 图库卡片 + 三块缩略图（一块蓝） |
| `gallery-add` | 图库的"添加项" | 图库卡片 + 蓝色加号 |

### 7.10 画廊卡片（64×64，`icon/gallery/src`）

统一为"纸张卡片 + 蓝色折角 + 类型图形"：`tile-audio`（音符）、`tile-cloud`（云）、
`tile-code`（`</>`）、`tile-docx`（W）、`tile-folder`（文件夹）、`tile-image`（山与太阳）、
`tile-pdf`（PDF 字标）、`tile-pptx`（柱状图）、`tile-txt`（文本行）、`tile-video`（播放）、
`tile-xlsx`（表格 + 蓝色单元格）、`tile-zip`（拉链 + 蓝色拉头）。

---

## 8. 提交前自检清单

- [ ] 该图标有一个、且只有一个蓝色元素，位置就是"动作"。
- [ ] 20px 下（Ribbon 小按钮）能认出家族、也能认出动作。
- [ ] 描边 ≥ 1.8；没有 `< 1.6` 的"发丝线"。
- [ ] 没有白色填充；镂空一律 `fill-rule="evenodd"`。
- [ ] `viewBox` 与所在目录约定一致（24 / 64 / 48×64），根元素 `fill="none"`。
- [ ] 名字没有改（改名等于删除图标），且 `icon/src` 里有对应源文件。
- [ ] `python tools/gen_example_icons.py && python tools/gen_example_icons.py --check` 通过。
- [ ] 深色模式看一遍：实底块与挖空处不能出现"脏边"或与背景同色。

## 9. 生成与预览

```powershell
# 1. 只改 icon/*/src，然后重生成浅色/深色与 resouce.qrc
python tools/gen_example_icons.py

# 2. 接触表（仓库内的小工具，需先 CMake 构建 build/icon-preview）
build\icon-preview\Release\iconpreview.exe --dir example\MainWindowExample\icon\light `
    --out .shots\icons-light.png --sizes 16,20,24,32,48
build\icon-preview\Release\iconpreview.exe --dir example\MainWindowExample\icon\dark `
    --out .shots\icons-dark.png --dark --sizes 16,20,24,32,48

# 3. 真正在界面里看：示例可以离屏截图
build\...\MainWindowExample.exe --capture-shot shot.png --capture-shot-theme 103 --capture-shot-tab 1
```

## 10. 变更记录

| 版本 | 内容 |
|------|------|
| v1 | 1.75px 线稿 + 装饰性蓝点；`show-hide-button` 等若干图标语义不明 |
| v2（本版） | 2.2px 骨架 + 实底强调；统一六套骨架（纸张/文件夹/窗口/面板/按钮条/托盘）；重定 20 余个抽象图标的语义；画廊卡片与模板统一折角；全部 128 + 12 + 4 个文件重画 |
