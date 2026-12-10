#include "SARibbonThemePalette.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QStringList>

namespace {
// Apply a lighten/darken derive operation to a base color; reverses direction for dark themes
QColor deriveColor(const QColor& base, const QString& fn, int amount, bool isDark)
{
    if (isDark) {
        // Reverse direction for dark themes
        if (fn == "darken") {
            return base.lighter(100 + amount);
        } else if (fn == "lighten") {
            return base.darker(100 + amount);
        }
    } else {
        if (fn == "darken") {
            return base.darker(100 + amount);
        } else if (fn == "lighten") {
            return base.lighter(100 + amount);
        }
    }
    return base;
}

// Mix `tint` into `base`: percent 0 keeps base, 100 returns tint. The mix is a plain RGB lerp
// (alpha is not consulted), so a hover fill can be a light accent wash on a dark surface and vice
// versa without any luminance guessing.
QColor blendColor(const QColor& base, const QColor& tint, int percent)
{
    if (!base.isValid() || !tint.isValid()) {
        return base;
    }
    const qreal t = qBound(0.0, percent / 100.0, 1.0);
    auto mix      = [ t ](int a, int b) { return qRound(a * (1.0 - t) + b * t); };
    return QColor(mix(base.red(), tint.red()),
                  mix(base.green(), tint.green()),
                  mix(base.blue(), tint.blue()));
}

// QSS color string for a token. Alpha must survive: a palette can opt a frame out with
// "transparent", and QColor::name() alone would silently turn it into opaque black (#000000) in
// the generated stylesheet.
QString cssColorName(const QColor& color)
{
    return color.alpha() < 255 ? color.name(QColor::HexArgb) : color.name();
}

// Built-in indicator glyphs used when a palette does not name its own asset. The white variants are
// drawn for dark surfaces, so every dark palette gets legible combo/spin arrows without carrying a
// token for them; a theme can still override any of the three tokens in its JSON "fixed" block.
QString defaultIndicatorAsset(const QString& tokenName, bool isDark)
{
    const QString prefix = QStringLiteral(":/SARibbon/image/resource/");
    const QString suffix = isDark ? QStringLiteral("Dark.png") : QStringLiteral(".png");
    if (tokenName == QLatin1String("arrow-down")) {
        return prefix + QStringLiteral("ArrowDown") + suffix;
    }
    if (tokenName == QLatin1String("arrow-up")) {
        return prefix + QStringLiteral("ArrowUp") + suffix;
    }
    if (tokenName == QLatin1String("arrow-more")) {
        return prefix + QStringLiteral("ArrowMore") + suffix;
    }
    return QString();
}

// Text color that stays readable on top of an arbitrary surface (used for selection text when the
// palette does not provide a dedicated "on brand" token).
QColor readableTextColor(const QColor& background)
{
    return background.lightness() < 128 ? QColor(Qt::white) : QColor(Qt::black);
}
} // anonymous namespace

namespace SA {

/**
 * \if ENGLISH
 * @brief Default constructor
 * @details Creates an empty palette. Call loadFromJson() or loadFromFile() to populate it.
 * \endif
 *
 * \if CHINESE
 * @brief 默认构造函数
 * @details 创建一个空调色板。调用loadFromJson()或loadFromFile()来填充颜色数据。
 * \endif
 */
SARibbonThemePalette::SARibbonThemePalette() = default;

/**
 * \if ENGLISH
 * @brief Load palette from a JSON file
 * @param[in] jsonPath Filesystem path or Qt resource path (e.g. ":/themes/light.json")
 * @return true if the file was read and parsed successfully, false otherwise
 * @details Opens the file in read-only text mode, reads all content, then delegates to loadFromJson().
 * \endif
 *
 * \if CHINESE
 * @brief 从JSON文件加载调色板
 * @param[in] jsonPath 文件系统路径或Qt资源路径（例如":/themes/light.json"）
 * @return 文件读取并解析成功返回true，否则返回false
 * @details 以只读文本模式打开文件，读取全部内容后委托给loadFromJson()处理。
 * \endif
 */
bool SARibbonThemePalette::loadFromFile(const QString& jsonPath)
{
    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }
    QByteArray data = file.readAll();
    file.close();
    return loadFromJson(data);
}

/**
 * \if ENGLISH
 * @brief Load palette from a JSON byte array
 * @param[in] json Raw JSON data containing the palette definition
 * @return true if the JSON was parsed successfully, false on parse or format error
 * @details The JSON object must contain the following top-level keys:
 * - "isDark": boolean indicating dark theme mode
 * - "keyColors": object mapping token names to hex color strings
 * - "derived": object mapping token names to derive rules (fn, base, amount)
 * - "fixed": object mapping token names to hex color strings
 * \endif
 *
 * \if CHINESE
 * @brief 从JSON字节数组加载调色板
 * @param[in] json 包含调色板定义的原始JSON数据
 * @return JSON解析成功返回true，解析或格式错误返回false
 * @details JSON对象必须包含以下顶层键：
 * - "isDark"：布尔值，表示是否为深色主题
 * - "keyColors"：将标记名映射到十六进制颜色字符串的对象
 * - "derived"：将标记名映射到派生规则（fn、base、amount）的对象
 * - "fixed"：将标记名映射到十六进制颜色字符串的对象
 * \endif
 */
bool SARibbonThemePalette::loadFromJson(const QByteArray& json)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(json, &error);
    if (error.error != QJsonParseError::NoError) {
        return false;
    }

    QJsonObject obj = doc.object();
    m_isDark = obj.value("isDark").toBool(false);

    m_keyColors.clear();
    m_deriveRules.clear();
    m_derivedColors.clear();
    m_fixedColors.clear();
    m_rawStrings.clear();

    QJsonObject keyColors = obj.value("keyColors").toObject();
    for (auto it = keyColors.begin(); it != keyColors.end(); ++it) {
        m_keyColors.insert(it.key(), QColor(it.value().toString()));
    }

    // Parse derived colors
    QJsonObject derived = obj.value("derived").toObject();
    for (auto it = derived.begin(); it != derived.end(); ++it) {
        QJsonObject rule = it.value().toObject();
        QString fn = rule.value("fn").toString();
        QString baseName = rule.value("base").toString();
        QString withName = rule.value("with").toString();
        int amount = rule.value("amount").toInt(10);

        m_deriveRules.insert(it.key(), { fn, baseName, withName, amount });
        const QColor derivedC = deriveColor(m_deriveRules.value(it.key()));
        if (derivedC.isValid()) {
            m_derivedColors.insert(it.key(), derivedC);
        }
    }

    // Parse fixed colors — store non-color values (e.g. qlineargradient) as raw strings
    QJsonObject fixed = obj.value("fixed").toObject();
    for (auto it = fixed.begin(); it != fixed.end(); ++it) {
        QString value = it.value().toString();
        QColor c(value);
        if (c.isValid()) {
            m_fixedColors.insert(it.key(), c);
        } else if (!value.isEmpty()) {
            m_rawStrings.insert(it.key(), value);
        }
    }

    return true;
}

/**
 * \if ENGLISH
 * @brief Get a color by token name
 * @param[in] tokenName The color token name to look up
 * @return The resolved QColor, or an invalid QColor if the token is not found
 * @details Lookup order: derived colors first, then key colors, then fixed colors.
 * Derived colors take precedence so that overrides via derive rules always win.
 * \endif
 *
 * \if CHINESE
 * @brief 按标记名获取颜色
 * @param[in] tokenName 要查找的颜色标记名
 * @return 解析后的QColor，如果标记未找到则返回无效的QColor
 * @details 查找顺序：先查派生色，再查键色，最后查固定色。
 * 派生色优先，以确保通过派生规则设置的覆盖始终生效。
 * \endif
 */
QColor SARibbonThemePalette::color(const QString& tokenName) const
{
    if (m_derivedColors.contains(tokenName)) {
        return m_derivedColors.value(tokenName);
    }
    if (m_keyColors.contains(tokenName)) {
        return m_keyColors.value(tokenName);
    }
    if (m_fixedColors.contains(tokenName)) {
        return m_fixedColors.value(tokenName);
    }
    return QColor();
}

/**
 * \if ENGLISH
 * @brief Get a raw string value for a token name, supporting non-color CSS values
 * @param[in] tokenName The token name to look up
 * @return The raw string value (e.g. "qlineargradient(...)"), or the hex color name
 *         if the token is a color, or an empty QString if the token is not found
 * @details Lookup order: raw strings first, then derived colors, then key colors,
 * then fixed colors. Raw strings take highest priority since they represent
 * complex CSS values that cannot be expressed as a single color.
 * @note The built-in indicator asset tokens (arrow-up, arrow-down, arrow-more) resolve to the
 *       light or dark glyph variant according to isDark() when the palette does not define them,
 *       and selection-text resolves to a foreground that stays readable on selection-bg.
 * \endif
 *
 * \if CHINESE
 * @brief 获取标记名的原始字符串值，支持非颜色CSS值
 * @param[in] tokenName 要查找的标记名
 * @return 原始字符串值（例如"qlineargradient(...)"），如果标记是颜色则返回十六进制颜色名，
 *         如果标记未找到则返回空QString
 * @details 查找顺序：先查原始字符串，再查派生色，再查键色，最后查固定色。
 * 原始字符串优先级最高，因为它们代表无法用单一颜色表达的复杂CSS值。
 * @note 内置指示器资源标记（arrow-up、arrow-down、arrow-more）在调色板未定义时按 isDark()
 *       解析为浅色或深色字形资源；selection-text 解析为在 selection-bg 上仍可读的前景色。
 * \endif
 */
QString SARibbonThemePalette::rawValue(const QString& tokenName) const
{
    if (m_rawStrings.contains(tokenName)) {
        return m_rawStrings.value(tokenName);
    }
    if (m_derivedColors.contains(tokenName)) {
        return cssColorName(m_derivedColors.value(tokenName));
    }
    if (m_keyColors.contains(tokenName)) {
        return cssColorName(m_keyColors.value(tokenName));
    }
    if (m_fixedColors.contains(tokenName)) {
        return cssColorName(m_fixedColors.value(tokenName));
    }
    // Theme-independent defaults for the built-in indicator glyphs. They are resolved last so a
    // theme palette can override them with its own asset in the "fixed" block.
    const QString asset = defaultIndicatorAsset(tokenName, m_isDark);
    if (!asset.isEmpty()) {
        return asset;
    }
    // Foreground that stays readable on the selection surface. Light palettes use a pale
    // selection-bg, so a hard-coded white text would disappear; the application QSS uses this token
    // for selected tabs, menu items and item views.
    if (tokenName == QLatin1String("selection-text")) {
        const QColor selectionBg = color(QStringLiteral("selection-bg"));
        if (selectionBg.isValid()) {
            return cssColorName(readableTextColor(selectionBg));
        }
        const QColor text = color(QStringLiteral("text-color"));
        if (text.isValid()) {
            return cssColorName(text);
        }
    }
    return QString();
}

/**
 * \if ENGLISH
 * @brief Get all color variables as name-to-hex-string pairs
 * @return A hash mapping token names to their hex color strings (e.g. "#ff0000")
 * @details Merges all three layers (key, derived, fixed) into a single hash.
 * Insertion order ensures derived colors take priority over key colors, and
 * key colors over fixed colors, matching the color() lookup order.
 * \endif
 *
 * \if CHINESE
 * @brief 获取所有颜色变量（名称到十六进制字符串的映射）
 * @return 将标记名映射到其十六进制颜色字符串（例如"#ff0000"）的哈希表
 * @details 将三个层（键色、派生色、固定色）合并到单个哈希表中。
 * 插入顺序确保派生色优先于键色，键色优先于固定色，与color()查找顺序一致。
 * \endif
 */
QHash<QString, QString> SARibbonThemePalette::variables() const
{
    QHash<QString, QString> vars;
    // Insert order matters for conflicts: last writer wins
    // Priority: rawStrings > derived > key > fixed (matches rawValue() lookup order)
    for (auto it = m_fixedColors.cbegin(); it != m_fixedColors.cend(); ++it) {
        vars.insert(it.key(), cssColorName(it.value()));
    }
    for (auto it = m_keyColors.cbegin(); it != m_keyColors.cend(); ++it) {
        vars.insert(it.key(), cssColorName(it.value()));
    }
    for (auto it = m_derivedColors.cbegin(); it != m_derivedColors.cend(); ++it) {
        vars.insert(it.key(), cssColorName(it.value()));
    }
    for (auto it = m_rawStrings.cbegin(); it != m_rawStrings.cend(); ++it) {
        vars.insert(it.key(), it.value());
    }
    return vars;
}

/**
 * \if ENGLISH
 * @brief Check if this palette represents a dark theme
 * @return true if the palette was loaded with "isDark": true, false otherwise
 * \endif
 *
 * \if CHINESE
 * @brief 检查此调色板是否表示深色主题
 * @return 如果加载的调色板中"isDark"为true，则返回true，否则返回false
 * \endif
 */
bool SARibbonThemePalette::isDark() const
{
    return m_isDark;
}

/**
 * \if ENGLISH
 * @brief Build a QPalette for ordinary widgets from the palette tokens
 * @details The ribbon QSS only covers ribbon widgets. Dock contents, MDI document widgets, dialogs
 *          and other non-ribbon windows take their colors from the QPalette, so a theme switch
 *          leaves them light unless the same tokens are translated into palette roles. This maps
 *          the tokens onto the standard roles: Window/Button/ButtonText from content-bg and
 *          text-color, Base/Text from input-bg and text-color, Highlight/HighlightedText from
 *          selection-bg with a readable foreground, and the frame roles (Light/Midlight/Mid/Dark/
 *          Shadow) derived from the window color. Tokens a palette does not define fall back to a
 *          near equivalent or to the corresponding role already in @p base, so a partial or
 *          user-defined palette still produces a usable palette.
 * @param base Starting palette; roles the token set cannot fill are kept from it (defaults to the
 *             application palette).
 * @return A QPalette whose enabled, disabled and inactive color groups match the theme.
 * \endif
 *
 * \if CHINESE
 * @brief 使用调色板标记为普通控件构建 QPalette
 * @details ribbon 的 QSS 只覆盖 ribbon 控件。停靠窗口内容、MDI 文档控件、对话框等非 ribbon 窗口
 *          的颜色来自 QPalette，如果不把同一套标记翻译成调色板角色，切换主题后它们仍是浅色。
 *          本函数把标记映射到标准角色：Window/Button/ButtonText 取 content-bg 与 text-color，
 *          Base/Text 取 input-bg 与 text-color，Highlight/HighlightedText 取 selection-bg 与
 *          可读的前景色，边框角色（Light/Midlight/Mid/Dark/Shadow）由窗口色派生。调色板未定义的
 *          标记会退回近似值或 @p base 中对应角色，因此不完整或用户自定义的调色板依然可用。
 * @param base 起始调色板；标记无法填充的角色从它保留（默认为应用调色板）。
 * @return 一组 enabled/disabled/inactive 三个颜色组都与主题匹配的 QPalette。
 * \endif
 */
QPalette SARibbonThemePalette::toQPalette(const QPalette& base) const
{
    QPalette pal = base;
    auto pick    = [ this ](const QStringList& names, const QColor& fallback) -> QColor {
        for (const QString& name : names) {
            const QColor c = color(name);
            if (c.isValid()) {
                return c;
            }
        }
        return fallback;
    };

    const QColor windowBg = pick({ QStringLiteral("content-bg") }, base.color(QPalette::Window));
    const QColor text     = pick({ QStringLiteral("text-color") }, base.color(QPalette::WindowText));
    const QColor accent   = pick({ QStringLiteral("accent") }, windowBg);
    const QColor onAccent = pick({ QStringLiteral("titlebar-icon"), QStringLiteral("accent-text") },
                                 readableTextColor(accent));
    const QColor brand    = pick({ QStringLiteral("brand"), QStringLiteral("tab-accent") }, accent);
    const QColor selectionBg = pick({ QStringLiteral("selection-bg"), QStringLiteral("tab-accent") }, brand);
    const QColor selectionText = readableTextColor(selectionBg);
    const QColor inputBg       = pick({ QStringLiteral("input-bg") }, windowBg);
    const QColor inputBorder =
        pick({ QStringLiteral("border-color"), QStringLiteral("menu-border") }, windowBg.darker(130));
    const QColor hover = pick({ QStringLiteral("sys-button-hover"), QStringLiteral("content-hover-bg") },
                              m_isDark ? windowBg.lighter(115) : windowBg.darker(105));
    const QColor disabled = pick({ QStringLiteral("text-disabled"), QStringLiteral("subtitle") },
                                 QColor(text.red(), text.green(), text.blue(), 110));

    pal.setColor(QPalette::Window, windowBg);
    pal.setColor(QPalette::WindowText, text);
    pal.setColor(QPalette::Base, inputBg);
    pal.setColor(QPalette::AlternateBase, hover);
    pal.setColor(QPalette::Text, text);
    pal.setColor(QPalette::Button, windowBg);
    pal.setColor(QPalette::ButtonText, text);
    pal.setColor(QPalette::BrightText, onAccent);
    pal.setColor(QPalette::ToolTipBase, inputBg);
    pal.setColor(QPalette::ToolTipText, text);
    pal.setColor(QPalette::Highlight, selectionBg);
    pal.setColor(QPalette::HighlightedText, selectionText);
    pal.setColor(QPalette::Link, brand);
    pal.setColor(QPalette::LinkVisited, m_isDark ? brand.lighter(125) : brand.darker(125));
    pal.setColor(QPalette::Light, windowBg.lighter(150));
    pal.setColor(QPalette::Midlight, windowBg.lighter(120));
    pal.setColor(QPalette::Mid, windowBg.darker(130));
    pal.setColor(QPalette::Dark, windowBg.darker(160));
    pal.setColor(QPalette::Shadow, Qt::black);
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
    pal.setColor(QPalette::PlaceholderText, disabled);
#endif

    // Disabled group: keep surfaces so disabled controls still read as part of the theme, but mute
    // every foreground role.
    pal.setColor(QPalette::Disabled, QPalette::Window, windowBg);
    pal.setColor(QPalette::Disabled, QPalette::Base, inputBg);
    pal.setColor(QPalette::Disabled, QPalette::Button, windowBg);
    pal.setColor(QPalette::Disabled, QPalette::ToolTipBase, inputBg);
    pal.setColor(QPalette::Disabled, QPalette::ToolTipText, disabled);
    pal.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    pal.setColor(QPalette::Disabled, QPalette::Text, disabled);
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    pal.setColor(QPalette::Disabled, QPalette::Highlight, selectionBg.darker(m_isDark ? 80 : 120));
    pal.setColor(QPalette::Disabled, QPalette::HighlightedText, disabled);

    // Inactive group mirrors the enabled group; only the highlight is muted so an unfocused window
    // does not keep the full brand color.
    pal.setColor(QPalette::Inactive, QPalette::Window, windowBg);
    pal.setColor(QPalette::Inactive, QPalette::WindowText, text);
    pal.setColor(QPalette::Inactive, QPalette::Base, inputBg);
    pal.setColor(QPalette::Inactive, QPalette::Text, text);
    pal.setColor(QPalette::Inactive, QPalette::Button, windowBg);
    pal.setColor(QPalette::Inactive, QPalette::ButtonText, text);
    pal.setColor(QPalette::Inactive, QPalette::Highlight, selectionBg);
    pal.setColor(QPalette::Inactive, QPalette::HighlightedText, selectionText);

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    pal.setColor(QPalette::Accent, brand);
#endif
    return pal;
}

/**
 * \if ENGLISH
 * @brief Recalculate all derived colors from stored rules and current key colors
 * @details Iterates over all derivation rules, resolves each derived color from the current
 * key colors and fixed colors, and refreshes the internal derived color cache.
 * \endif
 *
 * \if CHINESE
 * @brief 根据存储的规则和当前关键色重新计算所有派生颜色
 * @details 遍历所有派生规则，依据当前关键色和固定色解析每个派生颜色，并刷新内部派生颜色缓存。
 * \endif
 */
void SARibbonThemePalette::recalculateDerived()
{
    m_derivedColors.clear();
    for (auto it = m_deriveRules.cbegin(); it != m_deriveRules.cend(); ++it) {
        const QColor derivedC = deriveColor(it.value());
        if (derivedC.isValid()) {
            m_derivedColors.insert(it.key(), derivedC);
        }
    }
}

/**
 * \if ENGLISH
 * @brief Resolve one derive rule into a color
 * @details "lighten"/"darken" scale the base color (and reverse direction on dark palettes, so a
 *          rule reads the same for light and dark variants); "blend" mixes a second token into the
 *          base, which is how the hover fills and hover frames follow the theme accent instead of
 *          being hard-coded per palette. Returns an invalid color when the base token is missing.
 * \endif
 *
 * \if CHINESE
 * @brief 把一条派生规则解析为颜色
 * @details "lighten"/"darken" 按比例缩放基色（深色调色板自动反向，因此同一条规则在浅色/深色
 *          变体里读法一致）；"blend" 把第二个标记色混入基色，悬停填充与悬停边框因此跟随主题
 *          强调色，而不是在每套调色板里硬编码。基色标记缺失时返回无效颜色。
 * \endif
 */
QColor SARibbonThemePalette::deriveColor(const DeriveRule& rule) const
{
    const QColor base = m_keyColors.value(rule.base);
    if (!base.isValid()) {
        return QColor();
    }
    if (rule.fn == QLatin1String("blend")) {
        QColor tint = m_keyColors.value(rule.with);
        if (!tint.isValid()) {
            tint = m_fixedColors.value(rule.with);
        }
        return ::blendColor(base, tint, rule.amount);
    }
    return ::deriveColor(base, rule.fn, rule.amount, m_isDark);
}

/**
 * \if ENGLISH
 * @brief Set the accent key color
 * @param[in] color The new accent color
 * @details Overwrites the "accent" entry in the key colors layer.
 * \endif
 *
 * \if CHINESE
 * @brief 设置强调色（键色层）
 * @param[in] color 新的强调色
 * @details 覆盖键色层中的"accent"条目。
 * \endif
 */
void SARibbonThemePalette::setAccentColor(const QColor& color)
{
    m_keyColors.insert("accent", color);
    recalculateDerived();
}

/**
 * \if ENGLISH
 * @brief Set the content background key color
 * @param[in] color The new content background color
 * @details Overwrites the "content-bg" entry in the key colors layer.
 * \endif
 *
 * \if CHINESE
 * @brief 设置内容背景色（键色层）
 * @param[in] color 新的内容背景色
 * @details 覆盖键色层中的"content-bg"条目。
 * \endif
 */
void SARibbonThemePalette::setContentBgColor(const QColor& color)
{
    m_keyColors.insert("content-bg", color);
    recalculateDerived();
}

/**
 * \if ENGLISH
 * @brief Set the text key color
 * @param[in] color The new text color
 * @details Overwrites the "text-color" entry in the key colors layer.
 * \endif
 *
 * \if CHINESE
 * @brief 设置文字颜色（键色层）
 * @param[in] color 新的文字颜色
 * @details 覆盖键色层中的"text-color"条目。
 * \endif
 */
void SARibbonThemePalette::setTextColor(const QColor& color)
{
    m_keyColors.insert("text-color", color);
    recalculateDerived();
}

} // namespace SA
