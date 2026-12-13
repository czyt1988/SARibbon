# 版本更新记录(change log):

## 2026-12-13 -> 2.11.0

**这是 2.x 维护线的最后一个特性版本。** 3.0 在 `dev` 分支已完成架构级重构（`src/SARibbonBar/` 拆分为 `src/core` + `src/widgets` + `src/qml`，`example/` 改名为 `examples/`），两条线在 Git 层面无法 merge / cherry-pick，2.x 自本版起冻结，后续特性只在 3.0 上开发。

- 新增：面板压缩模式（`panelCompressionEnabled`，默认开启）。Ribbon 宽度不足时，按从右往左的顺序把放不下的面板压缩成一个「面板图标 + 面板名」的大按钮，点击后以弹窗显示原面板（保留自定义控件与 Gallery）；弹窗在触发 action、按 Esc、点击外部或切换标签时关闭，全部压缩仍放不下时才回退到原有的横向滚动。`SARibbonPanel` 新增 `setPanelIcon()` / `panelIcon()` / `effectivePanelIcon()`（未设置时回退首个 action 的图标）与 `setCanCompress()`；`SARibbonBar` / `SARibbonCategory` / `SARibbonCategoryLayout` 新增 `panelCompressionEnabled` 开关，`setPanelCollapseOrder()` 可指定优先压缩顺序，并加入展开回弹死区防抖；新增 `SARibbonPanelCompressedButton` 与 `SARibbonPanelPopup`（弹窗复用原面板实现），全部内置主题补齐弹窗的 QSS 背景/边框。压缩按钮本身没有菜单、箭头由子类绘制，因此 `SARibbonToolButton` 新增 `setShowDropdownIndicator()` / `isShowDropdownIndicator()` 与 `indicatorRect()` / `textRect()`：按钮即使没有菜单也能声明显示下拉箭头，基类布局随之为箭头预留空间，面板名换行时第二行不再压到箭头上。新增 `SARibbonPanelCompressionTest`（压缩顺序、开关、显隐、弹窗承载与关闭、删除面板、RTL）与箭头预留的 LTR/RTL 回归测试；中英文新增「面板压缩」使用文档，示例新增压缩演示页。

- 构建：单文件版的资源快照改为脚本自动生成，不再需要从构建目录手工拷贝 `qrc_*.cpp`。新增 `tools/gen_qrc.py`，由 `tools/Amalgamate.sh` 自动调用，也可用新增的 `tools/Amalgamate.ps1`（Windows PowerShell）；脚本按 `--rcc`/`--qt-bin`、`QT_RCC`/`QT_BIN`、`build*/CMakeCache.txt`、PATH 的顺序查找 Qt 5.14+ 的 rcc，从 `SARibbonResource.qrc` 重新生成 `tools/qrc_SARibbonResource_Datas.cpp`（资源数组）与 `..._version3.cpp`（Qt 5.14+ 注册函数），再合并出 `src/SARibbon.h` / `src/SARibbon.cpp`。生成时固定资源文件 mtime、固定 zlib 压缩，重复生成字节稳定，`python tools/gen_qrc.py --check` 可校验快照是否过期；`..._version2.cpp` 保留为 Qt 5.12/5.13 的固定样板。内嵌资源快照已按新流程刷新（包含 2.10 新增的主题 qss/json）。同时补齐合并模板遗漏的 `SARibbonThemeData.h` / `SARibbonThemeData.cpp`——此前单文件版用到主题描述表时会链接失败。

- 新增：主题体系从 2.x 的 10 套扁平主题扩展到 **8 个系列 30 套**：新增 Modern（Light/Blue/Green/Dark/Midnight）、Engineering（Light/Dark/Silver/Amber/Blueprint/Drafting）、High Contrast（Yellow/Cyan/White）、Classic（Blue/Silver）、Tonal（Light/Dark）五个系列以及 Windows 7 Aero、Office 2013 White 两个变体，共 20 套新调色板与 4 份新 QSS 模板（`modern.qss` / `engineering.qss` / `classic.qss` / `tonal.qss`）。历史主题（数值 0-9、调色板与模板文件）保持不变，升级后既有应用观感不变；Office 2021 / Dark / Dark2 按 3.0 的划分归入 Modern 系列。`SARibbonTabBar` 新增 `setTabIndicatorStyle()`/`setTabUnderlineColor()`：Modern 系列绘制下划线、Tonal 系列绘制胶囊，其余系列仍由 QSS 填充选中页签。调色板新增 `blend` 派生规则（按比例把 `with` 标记色混入 `base`）并保留颜色 alpha（`#AARRGGBB`）；新增 `SARibbonThemeFamily` / `SARibbonTabIndicator` 枚举与 `SA::SARibbonThemeData` 描述表（家族、显示名、调色板/模板路径、深色标记、标签边距、上下文颜色、高亮函数、基线色、页签指示器统一在一张表），`SARibbonThemeManager` / `SARibbonUtil` / `SARibbonMainWindow` 中重复的 switch 与静态 map 全部改由该表提供。示例的主题选择器改用描述表并按系列分组列出全部 30 套主题（`MainWindowExample`、`WidgetWithRibbon`、`UseNativeFrameExample`）；`MainWindowExample` 的图标染色与主题画廊改由 `SARibbonThemeData` 的深色/深色标题栏标记与家族表驱动。新增单元测试 `SARibbonThemeDataTest`（30 套主题的调色板/模板完整性、家族表覆盖、历史数值稳定性、页签指示器）。单文件（amalgamate）产物与内嵌资源快照已在打 tag 前按惯例重新生成。

- 新增：应用级主题联动。新增 `SA::themePalette(theme)` / `SA::themeApplicationStyleSheet(theme)` 两个纯生成函数，以及一步到位的 `SA::applyThemeToApplication(theme)`（同时给 `qApp` 装上主题调色板与非 ribbon 的 QSS 层，覆盖调色板管不到的部分：`QDockWidget::title`、`QTabBar::tab`、`QMenu`、`QMdiArea`、`QHeaderView`、输入控件及其箭头、对话框按钮等）；新增全局开关 `SA::setEnableApplicationTheme(bool)` / `SA::isEnableApplicationTheme()`（默认开启，关闭后 `applyThemeToApplication()` 变为空操作，ribbon 主题不再改写应用的调色板与样式表）。`SARibbonMainWindow` / `SARibbonWidget` 新增 `ribbonThemeChanged(SARibbonTheme)` 信号，dock / MDI / 对话框挂在该信号上即可跟随每次主题切换；`MainWindowExample` 新增 `--ribbon-only` 选项演示「主题只影响 ribbon」。中英文新增「主题联动与应用样式」专题文档（设置主题、联动其余窗口、禁止联动、已有样式表/调色板的合并与还原、`QMdiSubWindow` 标题栏由平台样式绘制的限制），`SARibbon-theme.md` 补充信号与开关说明；新增 `SARibbonThemeDarkIndicatorTest` 覆盖开关与信号。

- 修复：深色主题下组合框 / 微调框的控制按钮（下拉箭头、上下箭头）不可见。新增 `ArrowUpDark` / `ArrowMoreDark` 字形，调色板按 `isDark` 自动解析 `arrow-up` / `arrow-down` / `arrow-more`；模板为 `QSpinBox` / `QDoubleSpinBox` 补齐控制按钮样式；应用级 QSS 使用 `selection-text` 保证浅色主题下选中文字可读；Gallery 分页按钮随主题切换深/浅字形，深色判断改用 `SARibbonThemeData` 并覆盖全部内置主题。

- 示例：`example/` 按 dev（3.0）的示例改动同步。`MainWindowExample` 把原 `MdiAreaWindowExample` 的 MDI 演示并入（中央区改为 `QTabWidget`：日志视图 + MDI 工作区，新增 “MDI” 分类做新建/层叠/平铺/全部关闭/标签视图，最大化子窗口时的角落按钮注册到无边框框架），应用按钮弹出改为 Office Word 式文件后台视图（`ApplicationWidget` 重写为导航列表 + 页面栈 + 底栏的后台骨架，经 `SARibbonMainWindow::setApplicationWidget()` 绑定，命令通过 `commandTriggered()` 记入日志），主题下拉按家族分组，新增 `--capture-themes` 主题画廊模式（`themegallery.cpp` + `scripts/capture-theme-gallery.ps1`，输出 `docs/assets/screenshot/theme-gallery.png` 供文档插图）；同步示例级修复：右侧栏与系统按钮栏的 help 命令改用唯一 objectName（避免动作管理器重复 key 警告）、窗口退出时先断开图标染色缓存的 `destroyed` 连接（避免访问已释放缓存）。2.x 保留 `SARibbonButtonGroupWidget` / `rightButtonGroup()` 等既有 API：本线同样提供 `SA::applyRibbonTheme()` 与 `SA::SARibbonThemeData` 描述表（即上一条的 30 套主题），并在其上额外提供 3.0 没有的应用级联动开关 `SA::setEnableApplicationTheme()`（QML 侧的主题注入不在 2.x 范围内）。
- 示例：`MainWindowExample` 从「功能测试页集合」重做为产品级应用外壳：手绘图标设计源（24x24、1.75 描边、单一强调色，深浅两套）经 `tools/gen_example_icons.py` 生成 `icon/light`、`icon/dark` 与画廊/模板图标并刷新 `resouce.qrc`；新增 `AppIcons` 按名字解析当前模式的图标并缓存，调用点不再出现资源路径，删除深色主题下给彩色图标做白色混色的运行时染色；新增 `AppTheme`（由 `SARibbonThemePalette` + 应用调色板推导设计令牌，并提供示例外壳 QSS）、起始页 `HomePage`（Hero、快捷动作、可跳转 ribbon 的功能网格、内置演示日志控制台）、Layout Inspector 停靠面板分组与「恢复默认」按钮；标签页重组为 Home / Design / Insert / Contextual / Typography / MDI / Compress / More，六种布局样式改为互斥大按钮，主题选择器与亮暗开关集中到 Design；深色标题栏 + 浅色内容区的主题（Office 2016/2021 蓝绿、Modern Blue、Classic Blue、Tonal Light）只把标题行切到深色图标集，内容区保持浅色图标；示例新增离屏截图模式 `--capture-shot`（含 theme/tab/size/context/backstage/ribbon 变体）。
- 示例：图标 v3 改为「实底块面 + 语义色」——对象实底填充、动作用右下角圆形徽标，可视化区由 3…21 扩到 1.5…22.5，色令牌由 4 个扩到 11 个，128 个命令图标 + 12 个画廊卡片 + 4 个模板全部重画；同时修复 Qt5 高 DPI 下图标发虚（`SA::iconToPixmap()` 此前忽略 `devicePixelRatio`，按逻辑尺寸光栅化后被控件放大，现改为在带 dpr 的 pixmap 上 `QIcon::paint()`，由 `QSvgIconEngine` 按真实像素重新光栅化，`SAColorToolButton` 的同款调用一并改掉）；新增 `tools/lint_example_icons.py`（色令牌/画布/线宽/禁用特性/bbox 占用率检查）与 `tools/preview_example_icons.py`（用 `QSvgRenderer` 渲染接触表，支持按 20px 实际像素放大）。
- 示例：Home 页按 review 意见重排——字体下拉下面合并一排图标按钮组（`QToolBar` 分隔线分开字形与字号），段落对齐组由 Medium 改 Small 并让 Increase/Decrease Indent 紧随其后占同一列三行，新增 Office 风格段落样式画廊（Normal/Title/Heading 1），Popup Mode 面板从 Insert 移到 Home（三个弹出模式保持大按钮，可勾选/禁用变体改小按钮列），Home 在 1720px 下不再触发面板压缩；`file-save` / `file-save-as` 按 3.5 寸软盘重画，`file-export` 的箭头改到几何正中；同步修复 Ribbon 底部边线被标签栏与停靠窗口截断。
- 示例：`uiform` 改为完全由 `MainWindow.ui` 声明 ribbon（提升的 `SARibbonBar`/`SARibbonCategory`/`SARibbonPanel`、23 个 QAction、字体下拉与字号微调），代码只负责注册容器、决定 action 尺寸并创建 gallery；新增 31 个手绘 SVG 图标集；可执行文件输出目录统一到 `bin`。
- 示例：`WidgetWithRibbon` 改为三个标签页对应文本/图像/数据分析三套不同的 ribbon（不同分类、面板、gallery 与控件），顶部新增统一主题选择器，新增 37 个 SVG 图标。
- 测试：示例构建验证（Qt 6.7.3 + MSVC 2019）：`MainWindowExample` / `uiform` / `WidgetWithRibbon` 编译通过，主题画廊与后台视图、MDI 工作区截图核对。
- 脚本：新增 `scripts/capture-screens.ps1`（亮暗两套界面截图）、`scripts/capture-theme-gallery.ps1`（主题画廊）、`scripts/capture-theme-strips.ps1`（按主题只截 ribbon 条带，沿用 `SARibbon-theme-<name>.png` 文件名以免破坏文档链接）与公共的 `scripts/capture-common.ps1`：统一查找最新构建树、比对可执行文件与源文件时间戳、拒绝早于源码的二进制、逐张删除旧图后检查退出码与非空 PNG，捕获失败立即中止，不再把上一轮的旧图当成成功；构建树带 Windows 低完整性标签时（进程只能写树内目录，`QPixmap::save` 报拒绝访问），自动把可执行文件暂存到 `%TEMP%` 再截图，并提示清理该标签；`themegallery` 的 PNG 保存改走 `QImageWriter` 并输出 `errorString`，失败原因不再被吞掉。文档截图（20 张窗口截图、6 张主题条带、全主题对照图）已用 v3 图标重出，主题条带与主题画廊默认宽度统一到 1720。

- 修复：Gallery 弹出视口的布局、尺寸与底色——弹窗默认与内联 Gallery **等宽、左缘对齐，且顶边紧贴 Gallery 上缘**（向下展开并覆盖 Gallery），高度按内容计算并夹到屏幕底边，内容多时由外层滚动区域滚动，而不是把各组压成一列（此前按过期网格度量定尺寸，`QVBoxLayout` 会把每个组压到 `QListView` 的 70px 最小高度）；浅色主题下弹窗内容区固定为白色（不再跟随面板的灰色 `content-bg`），深色主题沿用主题底色；右下角手柄拖出的尺寸在本次运行内记住并在下次弹出沿用（超出屏幕自动夹紧）；新增 `SARibbonGalleryViewport::userPopupSize()` / `setUserPopupSize()` / `clearUserPopupSize()` / `hasUserPopupSize()`，应用可据此自行持久化尺寸；

- 修复：可扩展面板（`SARibbonPanel::setExpanding()`，`addGallery()` 传入 `expanding=true` 时自动开启）会把 category 的剩余宽度整块吃掉，即使面板内容自身有宽度上限（例如 `SARibbonGallery::setMaximumWidth()`）。超出内容上限的宽度只能在面板内部变成空白，表现为「图库没多宽，面板却一直拉到窗口右边」。现在 `SARibbonCategoryLayout` 按面板内容实际还能吸收的宽度截断拉伸量：新增 `SARibbonPanelLayout::maximumExpandedWidth()` 与转发的 `SARibbonPanel::maximumExpandedWidth()`，按列统计「可扩展 item 的 `maximumWidth` 上限」，内容不受限（默认 `QWidget::maximumWidth()`）时返回 0、保持原有「吃满剩余宽度」的行为。该修复原始提交基于 v2.9.9（分支 `fix/expanding-panel-max-width`），本次回合到 2.10.x 维护线。
- 测试：新增 `SARibbonExpandingPanelWidthTest`（限宽画廊时面板不被过度拉伸且 ≥ 画廊宽度；画廊不限宽时面板仍吃满 category）。

- 修复：`MenuButtonPopup` 按钮悬停时整颗按钮的外框只亮一半。分区绘制时只有悬停的那一半带 `hover` 伪状态，未悬停的一半保留基础边框，而多数主题的基础边框与底色同色，视觉上像一颗悬空的小按钮。现在两份分区填充之后，用 `hover` 状态把按钮最外 2px 环带重描一次，四边同时高亮（圆角仍由 QSS 面板自身裁出，High Contrast 的 2px 边框也能完整覆盖），大小按钮共用同一套逻辑；`office2021.qss` 的 `:hover` 边框色由 `content-bg` 改为 `border-color`，`office2016` 补齐 `hover-border` 令牌（取值沿用 3.0），`win7.qss` 的 `:hover` 补上边框。新增 `SARibbonToolButtonSplitFrameTest`（按钮本地 QSS 给 `:hover` 红框，离屏渲染后断言未悬停分区的边框像素也是 hover 色，覆盖大/小按钮，Qt5/Qt6 均可运行），中英文主题与 MenuButtonPopup 文档同步。

- 修复：最小化模式按钮的图标不跟随模式变化（感谢 @jgbak1，#168 / #170）。图标此前只在按钮自身的触发处理里更新，标签双击（或任何其它走 `setMinimumMode()` 的路径）都会留下方向错误的图标，应用通过 `minimumModeAction()` 设置的图标也会在下一次点击时被样式的标准图标覆盖。现在图标在 `setMinimumMode()` 中统一更新，并新增 `SARibbonBar::setMinimumModeButtonIcon(normalIcon, minimumIcon)` 让应用自定义（传空图标则回退样式标准图标）；新增 `SARibbonMinimumModeButtonTest`。

- 构建：GitHub Actions 依赖组升级（#169）已回合到 2.x 维护线。
- 构建：合并文件 `src/SARibbon.h` / `src/SARibbon.cpp` 已用 amalgamate 重新生成（版本宏刷新为 2.11.0），内嵌资源快照同步刷新。
- 测试：本版新增 `SARibbonThemeDataTest`、`SARibbonThemeDarkIndicatorTest`、`SARibbonPanelCompressionTest`、`SARibbonGalleryPopupLayoutTest`、`SARibbonMinimumModeButtonTest`、`SARibbonToolButtonSplitFrameTest`、`SARibbonExpandingPanelWidthTest`。

## 2026-12-05 -> 2.10.1

- 修复：开启 `setFrameShadowEnabled` 后 Windows 客户区被系统 frame 裁掉一圈、最大化时屏幕边缘仍留边框（感谢 @lonelyong，#166）。`WM_NCCALCSIZE` 不再转交 `DefWindowProc`，客户区始终等于窗口矩形；最大化/全屏时临时去掉 `WS_THICKFRAME` 并改用 `DWMWA_BORDER_COLOR` 隐藏系统边框色，内容铺满工作区，状态切换在 `changeEvent(WindowStateChange)` 中同步；1px 边框改为铺满窗口最外一圈像素，Win11 上交给系统绘制，与阴影叠加不再出现两圈边框，最大化/全屏不绘制；主题 `border-color` 解析结果增加缓存。新增 `SARibbonFrameShadowTest::testClientAreaCoversWholeWindow` 回归测试，中英文 titlebar-setting 文档同步更新。
- 修复：单文件版最大化/还原按钮出现两套图形（感谢 @lonelyong，#167）。`tools/qrc_SARibbonResource_Datas.cpp` 是合并版内嵌资源快照，最后生成于 2026-09-06；此后资源已改为矢量图元方案，快照里旧 QSS 仍给系统按钮设置 `image: url(...Titlebar_*_Hover.svg)`，与现行 `qproperty-glyphColor` 代码绘制叠加后出现两套图形。已从 `SARibbonResource.qrc` 重新生成快照，合并版与源码构建的系统按钮条逐像素一致。
- 构建：合并文件 `src/SARibbon.h` / `src/SARibbon.cpp` 已重新生成（版本宏刷新为 2.10.1）。

## 2026-12-02 -> 2.10.0

- 修复：`MenuButtonPopup` 按钮上下两半的拼接缝与重复边框。`SARibbonToolButton::paintButton()` 此前对未悬停的那个分区再调用一次 `PE_PanelButtonTool` / `PE_PanelButtonBevel`，只传入该分区的子矩形，试图“擦除”悬停底色；而 `QStyleSheetStyle` 会把整份背景、边框和圆角都画进传入的 rect：悬停时上下/左右两块各自带一圈边框和圆角，接缝明显；`checked` 状态下两个分区各自绘制选中边框，鼠标移到任一分区时按钮内部会多出一圈边框；主题把常态背景设为 `transparent` 时无法靠重绘“擦除”悬停底色，文档此前被迫要求常态背景必须不透明。现在始终按一颗按钮绘制：`updateDrawRect()` 里缓存 `MenuButtonPopup` 的动作区与菜单区（大按钮＝上方图标区 / 下方整宽“文本+箭头”条带，小按钮＝“文本+图标”区 / 尾部整高箭头竖条，均按 RTL 镜像），悬停时把同一份整按钮尺寸的 `QStyleOption` 分别裁剪到两个区域绘制（悬停区带 `hover` 伪状态、另一区回到基础状态），外框与选中边框只绘制一份；按下、菜单弹出和键盘焦点一律整颗按钮绘制。命中区与绘制区共用同一份缓存矩形，顺带消除“看着高亮了却点出默认动作”的不一致。
- 文档：中英文主题文档不再要求 `SARibbonToolButton` 常态背景不透明；给 `:hover` / `:checked` 设置的边框只绘制一份；分区高亮自动复用 `:hover` 背景色，无需额外 QSS 变量。
- 构建：合并文件 `src/SARibbon.h` / `src/SARibbon.cpp` 已用 amalgamate 重新生成（2.9.9 时合并头文件里的版本宏未随版本号刷新，仍写着 2.9.8，本次一并修正）。

## 2026-12-01 -> 2.9.9

- 修复：Gallery 下拉弹窗的位置、尺寸与可见性（感谢 @ComerLater，#165）：
  - 高度截断无下限：可用空间 `avail.bottom() - start.y() + 1` 在 Ribbon 贴近屏幕底部时可能为 0 或负数，`setGeometry` 之后弹窗完全不可见。现在下方放得下就贴在 Ribbon 下方，放不下则翻到 Ribbon 上方，上下都不够时才夹到屏幕内；
  - 宽度只看图库自身：弹窗设了 `setHorizontalScrollBarPolicy(AlwaysOff)`，内容比 Ribbon 里的小图库宽时会被永久裁掉且无法横向滚动。现在按内容 `sizeHint` 与各画廊组宽度取最宽值展开（对齐 MATLAB gallery 的下拉语义）；
  - 锚点由图库左上角改为整条 Ribbon 的下边缘，避免弹窗覆盖 Ribbon 自身；
- 构建：合并文件 `src/SARibbon.h` / `src/SARibbon.cpp` 已用 amalgamate 重新生成（本次仅 `.cpp` 有差异，头文件未变）。

## 2026-11-30 -> 2.9.8

- 修复：程序退出时崩溃（访问违例）。`SARibbonPanel` 的私有数据是成员，先于子控件释放；而布局析构里 `QWidgetAction::releaseWidget()` 会把自定义控件摘成顶层窗口，Qt 随之派发 `StyleChange` / `ParentChange`，控件若在这些事件里回查 `panelLayout()`（`SARibbonParamGrid` 会用它清面板的 sizeHint 缓存）就会读到已释放的内存，日志表现为退出瞬间 `DADumpCapture` 写 dump、异常码 `0xC0000005`、调用栈落在 `SARibbonPanel::PrivateData::panelLayout()`。现在面板在自身私有数据销毁前先让参数网格脱离面板（`attachToPanel(nullptr)`），网格收到父对象变化且新父对象不再是面板时也会立即断开。新增 `SARibbonParamGridTest::testPanelDestructionWithGrid` 固化（修复前 Debug 下稳定崩溃）。
- 调整：大按钮最小宽度比例默认值由 0.75 改为 0.6。两个汉字这类短文本的大按钮此前被最小宽度撑到约 54px（文字只有 24px、图标 22px），现在收紧到约 43px，与图标宽度相称、排布更紧凑；需要旧效果可在 `SARibbonBar` / `SARibbonCategory` / `SARibbonPanel` 任一级调用 `setLargeButtonMinimumWidthRatio(0.75)`。新增 `SARibbonLargeButtonMinWidthTest` 固化「默认紧凑度」与「下限不低于图标宽度」。
- 构建：合并文件 `src/SARibbon.h` / `src/SARibbon.cpp` 已用 amalgamate 重新生成。
- 文档：尺寸设置文档（中英文）更新默认值与效果参考。
- 测试：新增 `SARibbonLargeButtonMinWidthTest`（4 项）与 `SARibbonParamGridTest::testPanelDestructionWithGrid`。

## 2026-11-20 -> 2.9.7

- 新增：`SARibbonParamGrid` 参数网格控件，把一组「标签 + 控件」参数行排进丝带面板：
  - 三列制（前标签 | 控件 | 后标签）：`addRow()` 支持只有控件、前置标签、双侧标签，也可用 `LabelSides` 显式指定标签侧；`addSpanRow()` 增加跨列提示行；
  - 所有行共享同一个标签列宽与控件列宽，标签与控件左边界齐平；自动标签列宽按列块内最长标签计算并限制在可设置的范围内，每个列块各自计算，短标签列块不会被另一列块的长标签撑宽；`setLabelSpacing()` 调整标签与控件的间距；
  - 行数超出面板行预算时自动横向分列：`ceil(行数 / 面板行数)` 个列块，`FlowPolicy` 可选均衡摊分（默认）或先填满一列；跨列行与普通行一起参与分列，横跨它所在的列块，只含跨列行的列块按内容定宽；
  - 行高跟随面板行网格（3 行面板里的 2 行网格占前两行、第三行留空，与相邻面板的小项对齐），控件垂直居中不拉伸；不在面板里时退化为自然行高；
  - 跟随 `SARibbonBar::panelLayoutMode` 自动重排，宽度变化时清面板的 sizeHint 缓存；可用 `attachToPanel()` 手动挂接，也可按父控件自动解析所属面板。
- 新增：`SARibbonBar::panelLayoutMode` 属性补上 `panelLayoutModeChanged` 通知信号（参数为 `SARibbonPanel::PanelLayoutMode`）。面板行数变化时通知嵌入控件，嵌入控件可在同一次布局中先更新 `sizeHint()`，避免二次重排；批量切换样式（`setRibbonStyle`）时在 `endUpdate` 重排之前只发一次。
- 新增：标题栏图标点击控制——`SARibbonTitleIconWidget::setClickEnabled()` / `isClickEnabled()` 可完全禁用图标点击，`setMenuEnabled()` / `isMenuEnabled()` 可关闭内置窗口控制菜单；关闭内置菜单后点击图标发射 `titleIconClicked(int button, const QPoint& globalPos)` 信号，由使用方接管点击行为（例如弹出自己的菜单）。
- 修复：上下文标签（context category）与在样式设置之后新建的 category 不继承当前丝带样式。`setRibbonStyle()` 的批量 setter 只在值变化时才排 pending，若 bar 的值早已等于目标值（样式在 category 创建前设置、插件随后添加上下文标签），新页面会一直沿用默认的 3 行 + 文字换行，2 行样式下表现为文字换行、行高错乱。现在抽出 `applyRibbonStyleToCategory()`，插入分类、上下文分类显示与 `setRibbonStyle()` 末尾统一走它下发，并在 `setRibbonStyle()` 末尾对所有 category 再完整下发一次。
- 修复：`SARibbonApplicationWidget` 在程序启动时自动弹出——父窗口未显示时创建的子控件会在父窗口显示时被一并显示，且尺寸停留在显示前的旧几何（不再是 `setWidthRatio` 设定的 2/3 宽度、全高）。现在构造与 `SARibbonMainWindow::setApplicationWidget` 绑定后都保持隐藏，仅在点击应用按钮时显示；事件过滤器改为读取父窗口当前尺寸并响应 `WindowStateChange`，最大化/还原时面板尺寸不再滞后。
- 构建：PyQt5 / PyQt6 / PySide6 三套 Python 绑定补齐 `SARibbonParamGrid`（sip 定义、`pyproject` 头/源列表、PySide6 typesystem 与 CMake 列表）。
- 构建：合并文件 `src/SARibbon.h` / `src/SARibbon.cpp` 已用 amalgamate 重新生成，含参数网格、标题图标点击配置 API、`panelLayoutModeChanged` 等 2.9.6 之后的全部改动。
- 文档：新增参数网格中英文文档（`docs/zh|en/use-guide/parameter-grid.md`：三列制模型、标签列宽算法、行数自适应与分列示意、API 速查）并挂到 mkdocs nav；`layout-of-SARibbon.md` 的三种占位段落补「参数网格」交叉引用；标题栏文档补点击/菜单控制说明与示例。
- 示例：`MainWindowExample` 增加参数网格演示面板（通道 / 窗函数 / 幅值口径 / 频率分辨率 + 跨列提示行），切换 3 行 / 2 行 / 1 行样式可见自动分列。
- 测试：新增 `SARibbonParamGridTest`（列宽、对齐、分列、重叠、跨列行、面板行模式跟随、样式继承等 20 项）与 `SARibbonTitleIconMenuTest`。

## 2026-10-21 -> 2.9.6

- 新增：`SARibbonApplicationWidget` 应用窗口能力增强，配合 `SARibbonMainWindow::setApplicationWidget` 可快速实现 Office Backstage 式应用面板：
  - `setWidthRatio`：应用窗口宽度按父窗口比例显示（如 2/3 宽、贴左边缘伸出），默认 1.0 保持完全覆盖的既有行为不变；
  - `setMaskWidgetEnabled` / `setMaskColor`：可选半透明遮罩盖住父窗口剩余区域（默认关闭；颜色默认半透明黑），点击遮罩关闭应用窗口，Escape 键关闭行为保持不变；
  - `setAnimationEnabled` / `setAnimationDuration`：显示时应用窗口从左侧滑入、遮罩同步淡入（默认开启，250 毫秒，OutCubic 缓动），关闭时立即隐藏；
  - `SARibbonMainWindow::setApplicationWidget`：把应用窗口绑定到应用按钮，点击按钮自动切换显示/隐藏（此前需要用户手写 connect；应用按钮绑定应用窗口后不应再挂弹出菜单）；
  - 合并版（SARibbon.h / SARibbon.cpp）已用 amalgamate 工具同步重新生成。
- 新增：系统窗口按钮（最小化/最大化/关闭）图元改为 `SARibbonSystemToolButton::paintEvent` 中代码绘制，线宽 1 逻辑像素，任意 DPI 下保持清晰；按钮几何参照 Windows 11 原生标题栏按钮比例（约按钮尺寸的 36%），最大化按钮的 checked 状态绘制还原双框，关闭按钮悬停/按下时红底白字。新增 `glyphColor` 属性（QSS 中为 `qproperty-glyphColor`），颜色无效时按所属主窗口的 ribbon 主题自动推导；6 个主题模板移除 `Titlebar_*.svg` 的 image 规则，10 个调色板新增 `titlebar-icon` token，修复 Office 2021 Dark 等暗色主题下黑色图标贴黑底不可见的问题。
- 新增：补齐 49 条中英文翻译（覆盖功能区自定义与窗口按钮）。
- 修复 #160：隐藏全部分类后新增/显示分类时页面不同步。`QTabBar` 在标签栏从空变为非空时会在 `insertTab()` 内部同步发出 `currentChanged`，而分类指针在 `insertTab()` 之后才写入 `tabData`，导致 `onCurrentRibbonTabChanged` 解析不到分类并提前返回，stacked widget 停留在旧页面；此后 `currentIndex` 已等于目标索引，`setCurrentIndex` 不再发信号，状态无法自行恢复。新增 `PrivateData::syncCurrentCategory()`，在 `insertCategoryPage`、`setCategoriesVisible`、`showContextCategory`、`setCurrentIndex` 和 `raiseCategory` 中补齐页面同步，并补充两个回归测试覆盖隐藏后新增/显示分类的场景。
- 修复：`SARibbonColorToolButton` 色块显示异常：
  - 高 DPI（dpr ≥ 1.5）下色块消失、图标被撑大压住色块：QPainter 在已设置 devicePixelRatio 的 QPixmap 上绘制时会自动按 dpr 缩放，而色块合成按设备像素计算坐标，形成二次放大。现在全程使用逻辑像素计算，并移除 `createColorIcon` 中多余的 `painter.scale`；布局改为图标等比缩放后底部对齐，色块紧随其下、与图标下边缘保持 1 像素间隔，色块宽度与图标同宽；
  - 3 行模式下色块被裁剪：色块原先被合成为比图标槽更大的 pixmap，而 `drawItemPixmap` 不缩放，按钮变矮后超出部分（即底部色块）被裁掉。改为严格合成到图标槽尺寸；
  - 大按钮模式下色块固定 5px、比例过小不明显：色块高度改为随图标等比缩放（最小 3px、不超过图标一半）；
  - 合成 pixmap 与颜色图标均设置 devicePixelRatio，色块缓存 key 加入 dpr，跨不同 DPI 屏幕时正确失效。
- 修复：225% 等非整数屏幕上大按钮文字不换行、按钮被拉宽后溢出可见区，面板标题被挤出。根因是字体/DPI 变化后 panel 控件可能保留旧字号对应的高度，而 panel 布局已经按更小的可见矩形排布，大按钮的换行阈值读取控件高度时按偏大的旧高度判定“单行放得下”。现在换行判断改用「控件高度与布局实际高度的较小值」，字体变化时强制 ribbon/category 重新布局，绘制矩形也会在字体/DPI 变化后的首次绘制前重算；已由 `SARibbonLargeButtonAspectRatioTest::testWrapUsesLayoutHeightWhenWidgetIsTaller` 固化。
- 修复：部分字体（Windows 下的回退字体等）两行文字的 boundingRect 高度接近 2×lineSpacing，而大按钮换行判定的两行预算只按「单行高度×2+2」计算，导致二分查找永远判定“超过两行”、宽度退化为单行全宽，`buttonMaximumAspectRatio` 上限静默失效。现在两行预算取「单行高度×2」与「lineSpacing×2」的较大值。
- 修复：`QEvent::DevicePixelRatioChange` 自 Qt 6.6 才引入，原判断写成 6.2，导致 Qt 6.2–6.5 编译失败（#158，感谢 @CokeStudios）。
- 构建：适配 macOS 26 SDK 移除 `AGL.framework`。Qt 6.8 及更早版本的 `FindWrapOpenGL.cmake` 仍会链接 AGL，导致 `ld: framework 'AGL' not found`；CMake 现在会在 SDK 缺少 AGL 时把 Qt 的 `WrapOpenGL_AGL` 指向 SDK 内已有的 `OpenGL.framework`（Qt 6.9 起不再依赖 AGL，此处理自动失效）。
- 测试：`SARibbonToolButtonColorTest` 的颜色断言改为纯离屏 `grab()` 渲染，不再创建/显示窗口、不参与焦点链；`:hover` 断言在无头平台（offscreen/minimal）跳过。此前在 Qt5 的 GitHub Actions 无头环境下，带 QSS 的按钮在窗口析构清理焦点时会崩溃（signal 11）。
- 构建：开启 `SARIBBON_USE_FRAMELESS_LIB` 后不再需要先单独编译安装 QWindowKit。顶层 CMake 会优先使用 `QWindowKit_DIR`/vcpkg 提供的包，否则直接把 `src/SARibbonBar/3rdparty/qwindowkit` 作为子目录编译；子模块未初始化时自动执行 `git submodule update --init --recursive`（可用 `SARIBBON_QWK_AUTO_INIT_SUBMODULE=OFF` 关闭）。QWindowKit 的输出目录与 SARibbon 统一，`cmake --install` 的安装布局与原来的两步法一致；内置 QWindowKit 更新到上游最新版本（1.5.0 发布前的提交）。
- 构建：示例和测试编译完成后会自动把 QWindowKit 的运行时库复制到自身输出目录（Windows），修复使用已安装的 QWindowKit 包时从 Qt Creator 直接运行示例弹出「缺少 QWKWidgets.dll」的问题：Windows 没有 RPATH，DLL 留在安装目录时进程找不到。逻辑封装在 `cmake/SARibbonQwkDeploy.cmake` 的 `saribbon_deploy_qwindowkit_runtime()`，源码构建与安装包两种来源行为一致；静态链接 QWindowKit 时不产生多余命令。
- 构建：没有 Qt 3D 模块的 Qt 也能配置编译，Qt 3D 示例只在模块可用时构建。
- 构建：MSVC 统一使用 `/utf-8` 解析源码，避免英文代码页的 CI 机器上中文字面量触发 C2001/C1057。
- CI：新增 Dependabot 依赖自动升级配置（GitHub Actions 与文档依赖）；升级全部 GitHub Actions；mkdocs-material 升级到 9.8.0 修复 CVE-2026-73295，并固定 mkdocs-with-pdf 与 pymdown-extensions 版本；文档站在针对 master 的 PR 上参与构建校验（不部署）。

## 2026-09-16 -> 2.9.5

- Fix #118：跨屏拖动到另一台显示器或改变系统缩放比例后，窗口右上角的最小化/最大化/关闭按钮可能停留在旧位置；现在窗口所在屏幕或缩放比例变化时会自动重新定位，主屏幕切换时也会同步刷新；
- 新增：Ribbon 按钮自动继承其关联动作的自动化标识（objectName/accessibleName），方便 Squish、TestComplete 等自动化测试工具定位按钮（用户显式指定的标识不会被覆盖）（Closes #121）；
- 新增：Gallery 拉伸系数 `setStretchFactor`，同一面板放置多个 Gallery 时可按权重分配水平空间（默认不设置时保持原有的均分行为不变）（Closes #47）；
- 新增：标题栏图标系统菜单的"移动"与"大小"功能，点击后可用方向键移动/缩放窗口（与 Windows 原生系统菜单一致；最大化状态下会先还原；非 Windows 平台这两项明确置灰）（关联 #130）；
- 新增：主窗口边框绘制开关与颜色属性，无边框窗口落在同色背景上时可开启 1px 边框区分边界（默认关闭不影响既有外观，颜色可跟随主题）（Closes #154）；
- 新增：无边框模式（Windows）下拖动标题栏可触发系统贴边行为——拖到屏幕左/右边缘半屏、拖到顶部最大化、拖离还原，与 Office/浏览器一致；标题栏上的按钮、页签等控件不受影响（Closes #31）；
- 新增：无边框窗口的系统阴影开关（Windows），开启后获得 DWM 系统阴影；最大化时系统不绘制阴影属正常行为（Closes #129）；
- 新增：快速访问工具栏的自定义支持——在"接口自定义"对话框中可把动作加入快速访问栏、移除、调整顺序，并可与 Ribbon 定制一起保存/加载（Closes #67，Gitee IA62AX）；
- 文档：补充"在 Gallery 与面板中放置自定义控件"的说明与可运行示例（复选框、下拉框等控件经面板小项或 Gallery 弹出视口放置，含所有权与尺寸约束说明）（Closes #78）；
- 确认 Gitee IBEIH9：按钮群与快速访问栏的动作插入顺序（追加、在任意位置插入、移除）已由回归测试固化，当前版本原生支持 `insertAction(before, ...)`，无需额外接口；
- 文档：补充按钮群与快速访问栏的动作顺序调整用法（插入/移除/移动用 Qt 原生接口组合即可，含自定义控件时的状态保留说明）（关联 #60）；
- 修复：非当前显示页签（category）里的大按钮宽度异常收缩的问题（2.9.4 引入的回归）。
  大按钮最小宽度的计算此前改为依赖面板的实时高度，而隐藏页签的面板在首次被访问前
  尚未获得真实几何（其尺寸提示被 Qt 布局系统提前查询并缓存），导致最小宽度退化为
  文字宽度——典型现象：程序启动后切换到第二个及以后的页签，其中不含 Gallery 的
  面板上大按钮被压得极窄（如单字符按钮仅约 17px），而主页与含 Gallery 的面板正常。
  现在最小宽度改回基于字体行高推算，与面板几何无关，脏缓存问题随之消失；
- 修复：大按钮宽高比（`buttonMaximumAspectRatio`）首次布局时不生效的问题（与上条同源）。
  宽度上限与是否换行取自「面板大按钮高度 × 宽高比」，而这个高度读的是面板的实时几何；
  若 category/panel 在加入 `SARibbonBar` 之前就被填充完毕（MainWindowExample 的 Other
  页签即如此，此时它们还是 640x480 的顶层窗口），sizeHint 会按 460 多的高度算出
  “不用换行 + 单行全宽”，并被按钮与面板布局两层缓存固化：面板拿到真实几何后不再重算，
  长文本大按钮因此单行显示、宽度远超上限，只有调整 Panel Title Height 或两个比例参数
  才会恢复。现在按钮的 sizeHint 与其所依据的大按钮高度绑定，面板布局的 sizeHint 缓存也
  按大按钮高度失效，高度一旦变化（首次真实布局、调整 category 高度、调整面板标题高度）
  就按新高度重算；已由回归测试固化（`SARibbonLargeButtonAspectRatioTest`）；
- 确认 #101：工具按钮文字颜色取自调色板前景角色，样式表中设置的 `color` 属性可正常生效，已由回归测试固化，防止后续改动破坏；
- 内部：新增系统按钮栏几何回归测试（最小化/最大化/关闭按钮在不同窗口宽度、极窄宽度、左右到右布局方向、最大化还原、宽度比例设置下的锚定边与顺序断言），防止后续边框与拖动相关改动复发历史按钮位置问题；
- 修复：`SARibbonCategoryLayout` 布局重排死循环（2.9.4 引入的回归，外部反馈于 CutMaster）。
  `doLayout()` 对 panel 分割线的显隐决策不唯一——最后一个可见 panel 的分割线同时进入
  show 与 hide 两个列表，每轮布局都对同一条分割线先 `show()` 再 `hide()`；而真实显隐
  迁移会经 `QWidgetPrivate::setVisible -> updateGeometry_helper` 同步 invalidate 父布局
  并立即触发 `QLayout::activate -> doResize -> setGeometry` 重入，形成
  `doLayout -> show -> activate -> setGeometry -> doLayout` 的自持循环（实测 MainWindowExample
  每秒重排数千次，日志量 130MB/12s，调用栈与外部反馈完全一致）。现对齐 QToolBarLayout
  的收敛语义：每轮布局中一个控件只进 show 或 hide 单个列表（最后可见 panel 的分割线固定
  只 hide）；并为 `SARibbonCategoryLayout/SARibbonPanelLayout` 的 `setGeometry()` 增加
  doLayout 重入守卫——布局执行期间的同步重入直接跳过，由 Qt 投递的 LayoutRequest 事件
  完成后续重排。修复后循环归零，每条分割线的显隐操作恰好一次（3 显示 + 1 隐藏，
  "最后 panel 无悬空分割线"语义不变）；2.9.4 修复的 action 隐藏残留问题不受影响
  （`isHidden()` 判断保留）；

## 2026-09-11 -> 2.9.4

- 修复：隐藏`QAction`后其面板按钮残留显示的问题。布局的显隐判断此前使用`isVisible()`，该状态受祖先控件可见性影响——在主窗口显示之前执行布局时`hide()`会被跳过，控件未打上显式隐藏标记，窗口显示后携带旧几何残留在界面上（典型现象：启动时隐藏某功能的action，对应按钮仍压在其他按钮之上）。`SARibbonPanelLayout`与`SARibbonCategoryLayout`的`doLayout()`统一改用`isHidden()`判断后再show/hide，启动阶段即可正确落显式标记，同时覆盖panel、分隔线及滚动按钮
- 修复：运行时切换action显隐后面板不重排的问题。`SARibbonPanel`收到`ActionChanged`事件此前仅通知父布局尺寸变化，面板自身布局不会失效；现在同时失效并激活面板布局（`invalidate()`会一并清除按钮sizeHint缓存）
- 修复：布局几何未变化时跳过重排的问题。`SARibbonPanelLayout`/`SARibbonCategoryLayout`的`setGeometry()`此前在新旧几何相同时直接返回，若期间布局已被标记为脏（如action显隐变化），重排会被错误跳过；现在几何相同但布局脏时仍会执行重排
- 新增`SARibbonBar::setLargeButtonMinimumWidthRatio`：设置大按钮最小宽度比例（相对于按钮高度，默认0.75）。此前短文字（如两个汉字）的`addLargeAction`大按钮会被硬编码的最小宽度（高度×0.75）撑宽，无法收紧；现在调小此比例可让短文字按钮更紧凑，设为0（或负值）则仅以icon宽度（加边距）作为下限。接口在Bar/Category/Panel/PanelLayout/ToolButton各层级均可用，且随新建category/panel/button自动传播
- `SARibbonToolButton::LayoutFactor`新增`largeButtonMinimumWidthRatio`字段，`calcLargeButtonSizeHint`改用该字段计算大按钮最小宽度（默认值与旧版一致）
- 修复：全仓库固化换行符策略，根治`core.autocrlf`引起的子模块假性修改。新增完整`.gitattributes`：文本文件入库统一归一化为LF，C++/Qt源码检出固定CRLF，`.sh`固定LF，`.bat`/`.cmd`固定CRLF，`.ts`沿用`eol=lf`策略，amalgamate合并文件（`src/SARibbon.cpp`、`src/SARibbon.h`）字节冻结，二进制资源显式标记；并对全仓库执行`git add --renormalize`（270个文件的换行符归一化，内容零变化）。此后任何`core.autocrlf`配置下、任何工具以任意换行重写文件，`git status`均不再产生换行符假性修改，以submodule引用本仓库的主仓库不再误报`modified content`
- MainWindowExample：dock参数设置区新增"Large Button Min Width Ratio"数值框，可实时调整验证
- 文档：`SARibbon-size-settings.md`（中英文）与`module-breakdown.md`补充新接口说明
- 新增`SA::setEnableSystemDarkModeAutoSwitch`/`SA::isEnableSystemDarkModeAutoSwitch`（`SARibbonUtil.h`）：开闭/查询系统暗色模式触发的默认主题自动切换。此前`SARibbonMainWindow`/`SARibbonWidget`构造时若检测到系统处于暗色模式且主题为默认的`RibbonThemeOffice2021Blue`，会自动切换至`RibbonThemeDark`且无法关闭；现在不希望主题跟随系统颜色模式的应用可在构造任何窗口之前调用`SA::setEnableSystemDarkModeAutoSwitch(false)`全局关闭（开关默认开启保持既有行为，为进程级设置，显式的`setRibbonTheme()`调用不受影响）。新增单元测试`SARibbonThemeAutoSwitchTest`，文档（中英文`SARibbon-theme.md`、`faq.md`）同步补充说明

## 2026-08-31 -> 2.9.3

- 全面性能优化：
  - `SARibbonToolButton`增加sizeHint缓存，`SARibbonStackedWidget`尺寸调整优化
  - `setRibbonStyle`新增`beginUpdate`/`endUpdate`批量更新机制，样式切换时一次性完成重排
  - Category滚动动画优化，不再每帧全量重算布局
  - Gallery支持批量`appendList`插入，绘制路径绕过QVariant转换
  - 无边框方案光标计算消除`QApplication::widgetAt`调用，窗口拖动时缓存屏幕列表避免频繁分配
  - paint事件裁剪优化，重排请求延迟合并，不可见子控件跳过布局与重绘
  - ThemeManager增加静态QSS缓存，ColorToolButton增加pixmap缓存
  - `SARibbonActionsManager`的removeTag和search改用QSet优化
- 修复约60个缺陷（B1~B67、R1~R6系列），主要覆盖：
  - `SARibbonActionsManager`数据损坏与空指针、`SARibbonBar`空指针崩溃与属性不同步
  - `SARibbonBarLayout`/`SARibbonCategoryLayout`空指针与布局计算错误
  - Gallery模型行计数与空指针、`SARibbonStackedWidget`在Qt6下的断言
  - `SARibbonToolButton`图标缓存失效与绘制状态错误、SAColorMenu/SAColorToolButton信号时序
  - 自定义（Customize）对话框方向错误、FramelessHelper静态成员等杂项问题
- 修复panel移除时的use-after-free以及doLayout重入导致的崩溃
- 修复启动时主题延迟应用导致的闪现
- 修复Qt6下MDI子窗口控制按钮显示模糊的问题
- 修复窗口系统按钮按下反馈与Office2016主题颜色不一致的问题
- Category滚动支持横向滚轮
- 修复PySide6绑定在Linux/macOS下的构建问题：RPATH设置、framework头文件路径、dynamic_lookup链接、wheel打包、绑定库补充主题源文件等（感谢[@MurzinR](https://github.com/MurzinR)的PR #151）
- CMake：安装时把翻译qm文件复制到`bin/translations`；修复SARibbonBar安装前缀在`find_dependency`之前被覆盖的问题
- CI矩阵精简并修复workflow共性问题
- 注释风格全库标准化，补全双语Doxygen注释
- 移除废弃代码`SARibbonButtonLayoutStrategy`及其测试
- MainWindowExample：完善ToolButton最大宽高比spinbox的交互
- 文档：readme更新DAWorkbench软件截图介绍，英文readme同步更新

## 2026-07-01 -> 2.9.2

- 新增Python绑定支持，提供三种绑定方案：
  - **PyQt5绑定**：基于SIP构建，提供完整的SARibbon API封装
  - **PyQt6绑定**：基于SIP构建，独立sip目录和pyproject配置
  - **PySide6绑定**：基于Shiboken6构建，提供typesystem XML和CMake构建脚本
- 新增PyPI发布支持，三种绑定均可通过GitHub Actions自动构建并发布到PyPI
- 新增Python示例程序（`pyexamples/`），覆盖PyQt5/PyQt6/PySide6三种绑定的完整演示
- 新增Python绑定文档（中英文），包含构建指南、使用指南、PySide6构建指南和PyPI发布指南
- 新增vcpkg工具链集成（`vcpkg.json`、`CMakePresets.json`），支持vcpkg manifest模式一键安装依赖
- 新增MSVC兼容性修复（`_HAS_AUTO_PTR_ETC=1`），解决Qt 6.5.3与新版MSVC STL的兼容问题
- 修复CMake每次构建后`.ts`翻译文件被git标记为已修改的问题（通过`.gitattributes`规范化行尾）
- 修复测试用例API不匹配及`initTestCase`中QApplication重复创建导致SEGFAULT的问题
- 修复RTL测试API不匹配导致CI编译失败的问题
- 修复CI流水线在macOS、Linux和MSVC环境下的构建问题
- 新增开发指南文档：架构设计、模块详解、贡献指南、开发者指南
- 完善中文构建文档和常见构建错误指南

## 2026-06-13 -> 2.9.0

- 新增Office 2016 Green/Dark和Office 2021 Green/Dark主题变体，内置主题总数扩展至6种
- 新增`SARibbonThemePalette`类，支持从JSON文件加载主题调色板，实现主题的外部配置和动态加载
- 新增基于模板的QSS主题系统，支持`{{token}}`占位符替换和透明度修饰符（`|opacity`）
- 新增`SARibbonBar::loadFromFile`接口，可从外部文件加载自定义主题
- 新增`SA::applyRibbonTheme()`统一主题应用逻辑，整合调色板、QSS模板和运行时调整
- 新增Office 2016 QSS模板（`office2016.qss`）和基础主题模板（`theme-base.qss`）
- 新增主题覆盖冒烟测试和`SARibbonThemePalette` JSON加载测试，集成CTest
- 新增ThemeDesignerExample示例程序，支持主题切分布局与QSS/JSON语法高亮
- MainWindowExample新增主题预览ComboBox，可实时切换内置主题
- 重构主题架构，统一`SARibbonTheme`枚举管理，移除旧的`SARibbonIconHelper`
- 重构`SARibbonMainWindowStyleFlag`和主题切换流程，支持深色模式自动检测
- 修复5个严重bug：`SARibbonGalleryGroup`除零崩溃、`SARibbonContextCategory::takeCategory`未发射信号、`SARibbonCustomizeDialog`析构内存泄漏、`SARibbonStackedWidget::showEvent`未调基类、objectName错误
- 修复11个中等严重度问题，涵盖信号缺失、布局计算和状态同步
- `Q_PROPERTY`全面补充`NOTIFY`信号，修正API拼写错误
- CMake构建系统优化，新增PowerShell自动化构建脚本（`scripts/build.ps1`）
- CI工作流启用`BUILD_TESTS`和ctest自动执行
- 更新构建文档和编码规范文档

## 2026-04-28 -> 2.8.0

- 新增`SingleRow`（单行）布局模式，Ribbon可在单行样式下展示按钮，图标在左侧文字在右侧，适合空间受限的场景
- 新增`SARibbonBar::enableIconRightText`属性及级联方法，启用后所有按钮使用SmallButton横向布局（图标左、文字右）
- 新增`isSingleRowStyle()`静态和实例辅助方法，便于判断当前是否为单行样式
- 新增`SingleRowMode`枚举扩展，完善单行模式的枚举定义
- `SARibbonPanelLayout`新增`SingleRowMode`布局计算，单行模式下按钮按横向排列
- `setRibbonStyle`的`SingleRow`级联设置，自动调整Gallery、BarLayout高度等
- MainWindowExample新增SingleRow样式切换演示

![single-style-loose](./docs/assets/screenshot/single-style-loose.png)

![single-style-compact](./docs/assets/screenshot/single-style-compact.png)

## 2026-04-19 -> 2.7.1

- 新增RTL（从右到左）布局支持，包括`saIsRTL`/`saMirrorX`辅助函数、`SARibbonAlignment::AlignRight`枚举值、`LayoutDirectionChange`事件处理
  ![SARibbon-RTL](./docs/assets/screenshot/SARibbon-RTL.png)
- `SARibbonBarLayout`新增RTL镜像绘制，支持loose/compact样式及标题区域的RTL适配
- `SARibbonCategoryLayout`新增RTL镜像滚动和布局反转
- `SARibbonPanelLayout`新增RTL镜像，按钮列、选项按钮和标题均支持RTL
- `SARibbonButtonLayoutStrategy`新增RTL绘制区域镜像
- `SARibbonToolButton`新增RTL指示器和图标位置镜像
- `SARibbonContextCategory`新增RTL适配，上下文标签绘制和标题区域计算支持RTL
- `SARibbonSystemButtonBar`新增RTL定位（按钮在左侧边缘）及`LayoutDirectionChange`事件处理
- `SARibbonGallery`修正`saIsRTL()`函数调用
- 新增`setCategoriesVisible`批量设置Category可见性API
- Fix #123：在`SARibbonBar::eventFilter`中添加`WindowStateChange`事件处理，修复MDI窗口最大化时右上角corner widget显示异常问题
  ![mdi-window](./docs/assets/screenshot/mdiwindow.png)
- Fix #147：在`hideCategory()`和`showCategory()`中添加`relayout()`和`update()`，修复批量隐藏/显示Category时的显示异常
- 优化：为`SARibbonCategoryLayout::setScrollPosition()`添加注释说明刷新模式正确性
- MainWindowExample新增RTL布局方向切换和样式/对齐方式循环演示
- 新增Qt Test框架及RTL布局单元测试
- 新增6个RTL单元测试文件覆盖LayoutDirectionChange、ToolButton、ButtonLayoutStrategy、Gallery、SystemButtonBar、ContextCategory


## 2026-04-18 -> 2.7.0 (docs)

- 大幅重写和扩展文档：zh/ribbon-interface-hierarchy.md（94→305行）、en/ribbon-interface-hierarchy.md（33→305行）
- 重写zh/SARibbon-size-settings.md（86→115行）、en/SARibbon-size-settings.md（35→115行）
- 重写zh/titlebar-setting.md（76→158行）、en/titlebar-setting.md（48→158行）
- 新增zh/en/SARibbonWidget-guide.md、zh/en/color-widgets.md文档页面
- 扩展zh/en/create-ribbon-ui.md、zh/en/create-ribbon-style-window.md文档
- 扩展theme/faq/build-guide页面（zh+en）
- 添加mkdocs.yml i18n配置修复和导航补全
- 修复8处跨语言文档错误

## 2026-04-02 ~ 2026-04-09 -> 2.6.2

- 移除qmake构建方式，彻底移除pri相关文件，删除qmake相关的安装配置
- 优化Ribbon按钮的渲染实现

## 2026-03-28 -> 2.6.1
- 增加`SARibbonCategory::insertPanel(SARibbonPanel*, int)`函数，支持在指定位置插入panel
- 添加ribbonbar的时候进行raise操作避免被其它窗口覆盖
- 修复panel下的title有些情况没有完全隐藏的问题
- 更新qwk到1.4.0
- 使用AI进行了大量Doxygen双语注释重构，完善API文档

## 2026-03-05 -> 2.6.0
- 使用AI进行了代码优化和重构
- 调整注释信息，完善文档

## 2026-02-28 -> 2.5.8
- 修正label text没有隐藏的问题
- 原生无边框方案增加对多屏幕的判断
- 修复MainWindowExample示例窗口缩放问题

## 2026-01-23 -> 2.5.7
- 完善对Qt6的支持，修复了一个潜在的重大异常
- 修复颜色按钮在大按钮模式下，在一些特殊情况图标不显示问题
- `SARibbonGalleryGroup`增加`removeItem`接口，支持移除gallery项(感谢[@AndyYangjd](https://github.com/AndyYangjd)的贡献)
- qwk更新到v1.4.0

## 2025-12-20 -> 2.5.6
- `SARibbonGallery`的窗口尺寸根据内容自适应
- `SARibbonGallery`的弹出菜单改为滚动区域，且增加尺寸调整功能，如果空间不够，用户可实时调整尺寸
- `SARibbonGallery`的弹出窗口可根据当前屏幕位置进行尺寸调整，不会超出屏幕尺寸范围，如果不够显示会显示滚动条
- `SARibbonGalleryGroup`针对流式布局的`heightForWidth`功能

## 2025-11-07 -> 2.5.5

- 增加setPanelLargeIconSize、setPanelSmallIconSize等接口，可设置按钮图标大小
- MainWindowExample例子修改，增加了ui文件
- 兼容Qt5.12

## 2025-10-15 -> 2.5.4

- 增加application button纵向扩展功能
- 修正了对不同屏幕的缩放比例的处理
- 添加matlab主题教程
- 增加多语言翻译
- 调整contents magins的默认值，ribbonbar的宽度适配主窗口的magins

## 2025-10-10 -> 2.5.2

- 增加标题栏图标隐藏的方法
- 添加英文文档
- 修正qmake的编译错误
- 增加了getBuiltInRibbonThemeQss方法，可获取主题的qss内容
- 增加了对不同屏幕的缩放比例的处理，`SARibbonToolButton`和`SARibbonColorToolButton`可以对不同屏幕比例进行自适应缩放绘制图标，不会应屏幕比例导致显示不清晰

## 2025-09-24 -> 2.5.1

- 调整了`SARibbonButtonGroupWidget`、`SARibbonQuickAccessBar`、`SARibbonSystemButtonBar`的实现方式，直接继承QToolBar，并通过`Qss`实现对应效果
- 针对`SARibbonButtonGroupWidget`调整，对应调整了布局
- 添加了`SARibbonTitleIconWidget`窗口，用于显示ribbon的图标，点击图标可以弹出系统菜单
- 调整了qss内容
- 完善了文档


## 2025-09-10 -> 2.5.0

- 修正了原来panel的拼写错误，原来所有pannel的拼写都改为panel
- 调整`SARibbonToolButton`的`setEnableWordWrap`方法，由原来静态方法调整为成员函数，避免跨库创建导致状态不同步问题
- `SARibbonToolButton`大按钮增加icononly和textonly模式
- 调整`SARibbonToolButton`的实现，调整了刷新策略，增加了sizehint的缓存，提升性能
- 把一些旧的c++方法改为cpp11
- [解决一个添加上下文标签问题](https://gitee.com/czyt1988/SARibbon/issues/IA45AU)
- doxygen文档添加例外，不导出内部类
- 调整`SARibbonToolButton`原来的静态方法，把静态变量调整为成员变量，避免跨库状态不一致
- 增加了`SARibbonBar::setButtonMaximumAspectRatio`方法，可以设置按钮的最大宽高比，从而调整按钮的文字显示效果
- 完善了类的注释

## 2025-07-31 -> 2.4.2

- 调整了`SARibbonApplicationButton`的布局比例，让其更协调
- 调整了文档

## 2025-07-14 -> 2.4.1

- 调整了SARibbonBar的布局方式，添加了SARibbonBarLayout类
- 调整了原来的代码格式化clang-format
- category的滚动增加动画效果，默认开启，添加了动画设置相关接口
- stackWidget的弹出模式添加了动画效果，默认不开启
- category在布局过程中，最后一个pannel后面不会增加分割线
- 修正了设置居中显示时，category不会立即布局的问题
- 修正了已知的一些bug

## 2025-03-12 -> 2.3.0

- 静态引入版本仅仅只需`SARibbon.h`和`SARibbon.cpp`两个文件，其他文件不需要
- 增加`SARibbonApplicationWidget`,可以方便快速实现类似office的文件窗口的效果，具体见MainWindow例子
- `SARibbonMainWindow`的构造函数第二个参数设置为枚举类
- 支持使用原生边框，不使用无边框的方案，具体见`example/UseNativeFrameExample`例子,效果如下：

![](./doc/screenshot/use-native-frame.png)


## 2025-02-05 -> 2.2.9

- `SARibbonBar`增加`setWindowTitleBackgroundBrush`/`windowTitleBackgroundBrush`函数，允许用户设置标题栏的背景色

![](./doc/screenshot/SARibbonBar-setWindowTitleBackgroundBrush.png)

- 修正了`SARibbonBar`针对标题的渲染方式，能根据父窗口的`isWindowModified`状态，针对`[*]`占位符进行渲染
- 例子中增加了标题栏背景颜色周期改变的示例

## 2025-01-04 -> 2.2.8 [hotfix]

- 修正合并文件会存在宏重复定义问题-2.2.7遗漏了一个调试宏
- `SARibbonSeparatorWidget`的宽度增加了最小1像素的判断
- `SARibbonToolButton`添加了`textEllipsisAspectFactor`相关函数，用户可以通过设置文字省略显示的长宽比，来调整按钮的最宽宽度
- 优化了一些cmake的内容

## 2024-12-23 -> 2.2.7 [hotfix]

- 修正合并文件会存在宏重复定义问题

## 2024-12-23 -> 2.2.6 

- 修正了category在滚动时，右边的滚动按钮不会随着滚动到最右边消失的问题
- 统一所有文件的换行为CRLF
- 调整cmake，qwk的依赖为private
- example的cmake添加静态编译的例子

## 2024-10-17 -> 2.2.5

- 原有的qt关键宏替换为`Q_SIGNAL` / `Q_SLOT` / `Q_EMIT`，以适应no_keywords设置
- 调整目录结构，单独把example提取出来
- 完善mdi窗口的例子，可以结合qwk实现mdi窗口的最大最小化按钮的显示

## 2024-09-12 -> 2.2.4

- 修正自定义`SARibbonMainWindow`调用`setRibbonBar`后，会导致最大最小化按钮被遮挡的问题
- 调整Mdi例子中cmake的文件大小写，避免在linux系统下大小写敏感
- 修正qwk开启后，`SARibbonMainWindow::eventfilter`没有捕获的问题

## 2024-07-25 -> 2.2.1

- 增加`setPannelSpacing`接口，可调节pannel按钮的间距
- `SARibbonToolButton`的icon尺寸可设置，在小按钮模式下，用户可指定icon尺寸
- 把`SARibbonMainWindow`的事件处理通过`eventfilter`实现，避免用户在重写事件时误操作
- 修正`SARibbonGalleryButton`的样式错误
- 修正SystemBar在qwk下会位置有偏离的问题

## 2024-07-15 -> 2.2.0

- 增加了mdi窗口的示例
- 增加了`SARibbonTabBar`的tab尺寸计算方式，可以让tab高度按照tabbar高度自动调整
- 示例增加了尺寸设置的配置，可以任意调整titlebar，tabbar，pannel title height的高度
- 修正调整category高度后，pannel高度不跟着改变的问题
- 添加snap layout的开关，在依赖qwk下，可以设置是否开启snap layout

## 2024-05-23 -> 2.1.0

- 添加`actionTriggered`信号
- 修正了滚动action显示效果
- 把`SARibbonTheme`从SARibbonMainWindow中转移到`SARibbonGloabls.h`中并作为枚举类(enum class)
- 添加`SARibbonWidget`，同时调整example/widget示例
- 调整了布局移动的实现方式，不会出现压缩式移动

## 2024-02-07 -> 2.0.3

- 调整`SAColorToolButton`的实现，使之更简单
- 修正qwk库引入的cmake
- 调整文档

## 2024-02-07 -> 2.0.2 

- 修正`SARibbonSystemButtonBar`的编码问题，可能会导致vs下无法编译成功
- `SARibbonContextCategory`的标签颜色调整

## 2024-01-27 -> 2.0.1【失效，请使用v2.0.2及以上版本】

- 调整qss，让`SARibbonApplicationButton`的下拉箭头不显示
- 文档添加gallery
- 修正了一个布局可能异常的点

## 2024-01-09 -> 2.0.0

- `SARibbonCategory`和`SARibbonPannel`可以通过qss定制
- `SARibbonPannel`的文字使用`SARibbonPannelLabel(QLabel)`显示，可以通过qss进行自定义
- `SARibbonSeparatorWidget`分割线也支持qss定制
- `SARibbonBar`的样式`RibbonStyle`改为`QFlags`
- `SARibbonBar`添加了相关的迭代函数，可快速遍历所有的category和pannel
- 尺寸的计算重新进行了调整
- 默认的qss进行了重新调整，适用更多的屏幕尺寸
- `SARibbonBar`添加了如下接口：
  1.`SARibbonBar::setCornerWidgetVisible` 可以设置`cornerwidget`的显示隐藏与否
  2.属性`enableShowPannelTitle`，控制是否显示pannel的标题
  3.属性`pannelTitleHeight`，控制pannel标题栏高度
  4.属性`pannelLayoutMode`，可控制pannel的布局方式
  5.属性`tabOnTitle`，可控制tab放置在title栏上
  6.`titleBarHeight`，`tabBarHeight`，`categoryHeight`这三个高度支持用户自定义，默认会根据字体大小计算
  7.`setTabBarBaseLineColor`控制tabbar下基线颜色，某些主题需要设置颜色（窗口标题栏和category区域颜色一样的情况下如office 2013主题）可通过此函数设置，传入`QColor()`取消颜色
- 添加了`SARibbonBar::initHighDpi()`静态函数，方便开启高分屏设置
- 【注意】frameless库更换为qwindowkit(https://github.com/stdware/qwindowkit)，qwindowkit源码不作为项目一部分，使用`git submodule`管理，因此，项目clone下来后，需要执行`git submodule update --init --recursive`
- 【注意】如果开启`SARIBBON_USE_FRAMELESS_LIB`（默认不开启），需要先构建`qwindowkit`，目前`qwindowkit`不提供qmake，只提供cmake，编译完`qwindowkit`后，SARibbon支持qmake和cmake
- `SARibbonMainWindow`支持非ribbon模式
- 原`SAWindowButtonGroup`改名为`SARibbonSystemButtonGroupBar`，同时支持添加action

【警告】编译过程会在当前目录下生成bin_qtx.x.x_[MSVC/GNU]_x[64/86]这样的文件夹，请确保有写入权限，否则执行qmake过程会报错

由于接口函数有明显调整，因此版本变更为2.0

## 2023-12-29 -> 1.1.2

- 合并了lixinchang的修改(https://gitee.com/lixinchang)
- 添加了`SARibbonControlToolButton`，ControlBar不再使用QToolButton，避免和QToolButton的qss冲突
- ControlBar支持按钮菜单样式的指定
- 调整了默认样式的内容

## 2023-12-25 -> 1.1.1

- 修正了`SARibbonBar`的布局过程对窗体隐藏的判断方式，使得在窗口没显示时也能正确布局

## 2023-12-25 -> 1.1.0

- 修正了尺寸刷新的问题，在首次显示不会出现控件跳动的状态
- 修正了一些问题
- 调整了创建RibbonButton的方式
- 调整了`SARibbonPannel`一些接口，使得创建更加规范
- 调整了ToolButton的渲染方式

  ------------------------

## 2023-11-19 -> 1.0.6

- 添加Office2016主题
- Category可以居中对齐
- QuickAccessBar的图标调小一像素，且用户可设置

## 2023-11-10 -> 1.0.5

- 自动根据Qt版本来适配是否加载frameless库

## 2023-11-02 -> 1.0.4

cn:因为引入了framelss库，导致很多版本的qt无法编译，为了兼容不同版本的qt编译问题，进行了版本自适应，
不符合framelss的qt版本自动使用原来的framelss方案，从而实现了qt5.9到qt6的完全支持

en:Because of the introduction of the framelss library, many versions of qt cannot be compiled.
In order to be compatible with different versions of qt compilation, version adaptation is carried out.
The qt version that does not conform to the framelss automatically uses the original framelss scheme, thus realizing full support for qt5.9 to qt6

## 2023-10-26 -> 1.0.2

- 添加了SARibbonBar在QWidget窗口上使用的例子
- 整理了SARibbon.h和SARibbon.cpp,调整了静态使用的例子
- frameless库更新到c4a7bc8版本（20231022）

## 2023-10-14 -> 1.0.1

cn:
- 引入第三方库frameless
- 支持ubuntu和macos
- 解决windwos系统的多屏幕移动问题
- 依赖frameless，实现windows系统的一些界面操作，如边缘触发半屏
- 添加深色主题
- 优化了一些界面刷新逻辑
- 最低C++版本要求为c++17
- 一些接口的调整和一些枚举名称的调整
- 添加了QWidget使用SARibbonBar的例子
- 同步把自定义ribbon的SARibbonMainWindow的依赖去除
- 完善了文档包括高分屏问题和linux编译的方法

en(machine translation):
- import third-party library:frameless
- Supports ubuntu and macos
- Solving the problem of multi screen movement in Windwos system
- Relying on frameless library to implement some interface operations in Windows systems, such as edge triggered half screen
- Add a dark theme
- Optimized some interface refresh logic
- The minimum C++version requirement is c++17
- Some interface adjustments and some enumeration name adjustments
- Added an example of using SARibbonBar for QWidgets
- Synchronize the removal of dependencies on SARibbonMainWindow for custom ribbons
- Improved documentation including high resolution issues and methods for compiling Linux

## 2023-10-09 -> 0.7.1

- 增加了深色主题
- 调整了枚举的命名方式
- 增加了一些重绘方式

## 2023-10-09 -> 0.7.0

- 修正了category的布局问题

## 2023-09-27 -> 0.6.0

- 添加了Amalgamate，修正了一些显示的bug，修正cmake的异常
- 添加了上下文标签中category标题名字改变的信号

## 2023-05-28 -> 0.5.0

- 调整了大按钮模式下的显示方案，去除了原来`SARibbonToolButton`的Lite和Normal模式，以WordWrap来表征
- 支持文字自定义换行
- 调整了RibbonPannel的标题栏的高度计算方案

## 0.5.1

- 不使用`QString::simplified`,而是简单的仅仅替换\n的simplified，这样中文换行不会多出空格

## 0.5.2

- `SARibbonColorToolButton` / `SARibbonToolButton`修正&操作在三项表达式未加括号问题
- `SARibbonStyleOption`添加虚析构函数
- 原来`SARibbonElementCreateDelegate`类改名为`SARibbonElementFactory`
