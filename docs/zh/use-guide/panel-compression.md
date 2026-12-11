# 面板压缩（Panel Compression）

当 Ribbon 的宽度不足以显示全部面板时，SARibbon 默认采用 **面板压缩** 策略：放不下的完整面板会被替换成一个
显示面板图标与名称的大按钮，点击该按钮后，原面板会以弹出面板的形式显示在按钮下方。该行为与 Microsoft Office、
MFC Ribbon、WPF Ribbon 一致；全部面板都压缩后仍放不下时，才回退到原有的水平滚动。

## 1. 开启与关闭

压缩模式默认开启。可以全局关闭，也可以只让某个面板不参与压缩：

```cpp
SARibbonBar* ribbon = ribbonBar();

// 全局开关，默认 true
ribbon->setPanelCompressionEnabled(true);
bool enabled = ribbon->isPanelCompressionEnabled();

SARibbonPanel* panel = category->addPanel(tr("Editing"));
// 单个面板退出压缩，宽度不足时它会保持完整显示并交给滚动处理
panel->setCanCompress(false);
```

压缩策略最终由 `SARibbonCategoryLayout` 执行，`SARibbonCategory` 与 `SARibbonBar` 上的同名接口只是逐级下发；
如果单独使用一个 `SARibbonCategory`（不放在 `SARibbonBar` 里），直接调用
`category->setPanelCompressionEnabled(bool)` 即可。

## 2. 面板图标

压缩后的按钮显示面板图标。图标通过 `SARibbonPanel::setPanelIcon()` 设置，正常展开时不显示：

```cpp
panel->setPanelIcon(QIcon(":/icons/clipboard.svg"));
```

如果没有设置，`SARibbonPanel::effectivePanelIcon()` 会回退到面板内第一个大按钮的图标，再退到第一个带图标的
action。因此已有的面板即使不设置图标，压缩后也不会出现空白按钮。

## 3. 压缩顺序

默认排序是 **从右往左**：最后一个面板最先被压缩，窗口变宽时按相反方向恢复。这符合 Office/WPF 的行为。

如果业务上某些面板应优先压缩，可以用 `SARibbonCategory::setPanelCollapseOrder()` 指定：

```cpp
category->setPanelCollapseOrder({ category->panelByName(tr("Clipboard")),
                                  category->panelByName(tr("Font")) });
```

列表里的面板按顺序优先压缩，未列出的面板排在后面继续从右往左压缩。不属于该 category 的面板会被忽略。

## 4. 交互行为

- 压缩按钮是 **Large Button** 外观：图标在上、面板名称在下，右下角带有下拉指示箭头。
- 点击按钮后，面板以弹出窗口显示在按钮下方；弹窗内容就是原面板本身（包括 combo、Gallery 等自定义控件）。
- 弹窗在以下情况关闭：点击面板内任意 action、按 `Esc`、点击弹窗外部；切换标签页或进入 Ribbon 最小化模式时
  也会自动关闭。
- 宽度恢复后，压缩按钮隐藏、面板恢复原样。

## 5. 与滚动的取舍

压缩始终优先于滚动：只有所有可压缩面板都压成按钮后仍然超宽，才显示左右滚动按钮。这样可以保证命令优先
以「可见」的方式存在，而不是一开始就要求用户滚动。

如果面板的压缩按钮并不比完整面板窄（例如只有一个很窄的按钮），该面板会被视为不可压缩，避免出现「压缩后
反而更占宽度」的情况。

## 6. 主题与样式

内置主题通过 QSS 选择器为弹窗提供背景和边框，所有模板都已包含：

```css
SARibbonPanelPopup {
    background-color: {{content-bg}};
    border: 1px solid {{border-color}};
}
```

自定义主题若自行接管了 `SARibbonWidget` 的样式表，建议同样补上 `SARibbonPanelPopup` 规则；否则弹窗会退回
使用 `QPalette::Window` 绘制背景。

## 7. 完整示例

```cpp
SARibbonCategory* category = ribbonBar()->addCategoryPage(tr("Home"));

SARibbonPanel* panel = category->addPanel(tr("Clipboard"));
panel->setPanelIcon(QIcon(":/icons/clipboard.svg"));
panel->addLargeAction(actionPaste);
panel->addLargeAction(actionCopy);
panel->addLargeAction(actionCut);

// 默认开启压缩；缩窄窗口即可看到该面板压缩成按钮
```

`examples/widgets/MainWindowExample` 中的 **Compress** 标签页是可直接运行的演示：缩小窗口观察压缩、点击按钮查看弹出
面板，并可在第一个面板中勾选 `Panel compression` 运行时开关。
