/* ============================================================
 *
 * This file is a part of digiKam project
 * https://www.digikam.org
 *
 * Date        : 2004-08-02
 * Description : theme manager
 *
 * SPDX-FileCopyrightText: 2006-2011 Gilles Caulier <caulier dot gilles at gmail dot com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * ============================================================ */

#include "thememanager.h"
#include "krimble/KrimbleMenuBarMetrics.h"
// Qt includes

#include <QStringList>
#include <QRegularExpression>
#include <QFileInfo>
#include <QFile>
#include <QApplication>
#include <QPalette>
#include <QColor>
#include <QActionGroup>
#include <QBitmap>
#include <QPainter>
#include <QPixmap>
#include <QDate>
#include <QScreen>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>
#include <QDebug>
#include <QAction>
#include <QMessageBox>
#include <QPointer>
#include <QScopedValueRollback>
#include <KisUsageLogger.h>

// KDE includes

#include <klocalizedstring.h>
#include <kcolorscheme.h>
#include <kactioncollection.h>
#include <KoResourcePaths.h>
#include <kactionmenu.h>
#include <kconfig.h>
#include <kconfiggroup.h>

// Calligra
#include <kis_icon.h>
#include <kis_config_notifier.h>
#include "KrimbleVisualStyle.h"
#include "KrimbleBlackWhiteStyle.h"   // 2026-11-29: back (George: "The two I want to develop are black&white and modern.")
// #include "KrimbleBrimstoneStyle.h"   // 2026-11-28: theme parked on branch themes-parked
#include "KrimbleBrimstoneStyle.h"   // 2026-12-04 (George, Dec 1: "I'd also like to try the Brimstone theme concept again. The grey shaded buttons in toolbox would be ideal for that." Dec 4: "Go. Do it all.")
#include "KrimbleModernStyle.h"   // 2026-11-29: back
#include "KrimbleModernLightStyle.h"   // 2026-11-29: Light Modern
#include "KrimbleCharcoalStyle.h"   // 2026-11-29: back
#include <QFontDatabase>
#include <QFontMetrics>
#include <QMdiArea>
#include "KrimbleCommonStyle.h"
#include "KrimbleVisualStylePainted.h"

#ifdef __APPLE__
#include <QStyle>
#endif

namespace Digikam
{

// ---------------------------------------------------------------


class ThemeManager::ThemeManagerPriv
{
public:

    ThemeManagerPriv()
        : themeMenuActionGroup(0)
        , themeMenuAction(0)
    {
    }

    QString                currentThemeName;
    QString                appliedThemeName;
    QMap<QString, QString> themeMap;            // map<theme name, theme config path>

    QActionGroup*          themeMenuActionGroup;
    KActionMenu*           themeMenuAction;
};

ThemeManager::ThemeManager(const QString &theme, QObject *parent)
    : QObject(parent)
    , d(new ThemeManagerPriv)
{
    //qDebug() << "Creating theme manager with theme" << theme;
    d->currentThemeName = theme;
    populateThemeMap();
}

ThemeManager::~ThemeManager()
{
    delete d;
}

// 2026-12-05 1:10 AM MST (George: "I think mauve is okay, but the pained one is true blue." "They just need name changes." "Mauve and True Blue."): the
// themes Blue-Gray and Painted are shown as "Mauve" and "True Blue". Only the shown name changes: inside the app, in saved settings and
// in the theme files they keep their old names, so every theme check and every saved choice keeps working.
static QString krimbleThemeLabel(const QString &id)
{
    if (id == QStringLiteral("Blue-Gray")) return QStringLiteral("Mauve");
    if (id == QStringLiteral("Painted")) return QStringLiteral("True Blue");
    // 2026-12-06 1:08 PM MST ("Venus in Furs is a cool name, and we already have a cat." / "Should I rename Brimstone to Venus in Furs?" "Yes"): Brimstone is shown as "Venus in Furs" (name only).
    if (id == QStringLiteral("Brimstone")) return QStringLiteral("Venus in Furs");
    // 2026-12-06 2:25 PM MST ("Should I change the name of the black and white theme to Nostalgia? Or leave it?" / "I could call it Chicago." / "Chicago. People know."): Black and White is shown as "Chicago" (name only).
    if (id == QStringLiteral("Black and White")) return QStringLiteral("Chicago");
    return id;
}
static QString krimbleThemeId(const QString &label)
{
    if (label == QStringLiteral("Mauve")) return QStringLiteral("Blue-Gray");
    if (label == QStringLiteral("True Blue")) return QStringLiteral("Painted");
    // 2026-12-06 1:08 PM MST ("Venus in Furs is a cool name, and we already have a cat." / "Should I rename Brimstone to Venus in Furs?" "Yes"): Brimstone is shown as "Venus in Furs" (name only).
    if (label == QStringLiteral("Venus in Furs")) return QStringLiteral("Brimstone");
    // 2026-12-06 2:25 PM MST ("Should I change the name of the black and white theme to Nostalgia? Or leave it?" / "I could call it Chicago." / "Chicago. People know."): Black and White is shown as "Chicago" (name only).
    if (label == QStringLiteral("Chicago")) return QStringLiteral("Black and White");
    return label;
}

QString ThemeManager::appliedThemeName() const
{
    return d->appliedThemeName;
}

QString ThemeManager::currentThemeName() const
{
    //qDebug() << "getting current themename";
    QString themeName;
    if (d->themeMenuAction && d->themeMenuActionGroup) {

        QAction* action = d->themeMenuActionGroup->checkedAction();
        if (action) {
            // themeName = action->text().remove('&');
            themeName = krimbleThemeId(action->text().remove('&'));   // 2026-12-05 1:10 AM MST (George: "Mauve and True Blue."): the shown name back to the theme's own name
        }

        //qDebug() << "\tthemename from action" << themeName;
    }
    else if (!d->currentThemeName.isEmpty()) {

        //qDebug() << "\tcurrent themename" << d->currentThemeName;
        themeName = d->currentThemeName;
    }
    if (themeName.isEmpty()) {
        themeName = "Blue-Gray";
    }
    return themeName;
}


Q_DECL_UNUSED static QString krimbleRecolorSheet(const QString &sheet, int hue, int saturationPercent)
{
    static const QRegularExpression colorRx(QStringLiteral("#[0-9a-fA-F]{6}\\b"));
    QString out;
    out.reserve(sheet.size());
    int last = 0;
    QRegularExpressionMatchIterator it = colorRx.globalMatch(sheet);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += sheet.mid(last, m.capturedStart() - last);
        QColor c(m.captured());
        int h = 0, sat = 0, v = 0;
        c.getHsv(&h, &sat, &v);
        if (h >= 221 && h <= 233 && sat >= 102 && sat <= 153) {
            c.setHsv(hue, saturationPercent * 255 / 100, v);
            out += c.name();
        } else {
            out += m.captured();
        }
        last = m.capturedEnd();
    }
    out += sheet.mid(last);
    return out;
}

Q_DECL_UNUSED static QString krimbleSameHueSheet(const QString &sheet, int hue, int saturationPercent)
{
    static const QRegularExpression colorRx(QStringLiteral("#[0-9a-fA-F]{6}\\b"));
    QString out;
    out.reserve(sheet.size());
    int last = 0;
    QRegularExpressionMatchIterator it = colorRx.globalMatch(sheet);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += sheet.mid(last, m.capturedStart() - last);
        QColor c(m.captured());
        int h = 0, sat = 0, v = 0;
        c.getHsv(&h, &sat, &v);
        if (h >= 219 && h <= 237 && sat >= 64 && sat <= 166) {
            c.setHsv(hue, saturationPercent * 255 / 100, v);
            out += c.name();
        } else {
            out += m.captured();
        }
        last = m.capturedEnd();
    }
    out += sheet.mid(last);
    return out;
}

static QString krimbleGraySheet(const QString &sheet)
{
    static const QRegularExpression colorRx(QStringLiteral("#[0-9a-fA-F]{6}\\b"));
    QString out;
    out.reserve(sheet.size());
    int last = 0;
    QRegularExpressionMatchIterator it = colorRx.globalMatch(sheet);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += sheet.mid(last, m.capturedStart() - last);
        const QColor c(m.captured());
        int h = 0, sat = 0, v = 0;
        c.getHsv(&h, &sat, &v);
        if (h >= 180 && h <= 260 && sat > 140) {
            out += m.captured();
        } else if ((h >= 180 && h <= 260 && sat > 26) || (sat <= 26 && v >= 12 && v <= 243)) {
            const int y = qRound(0.299 * c.red() + 0.587 * c.green() + 0.114 * c.blue());
            out += QColor(qMin(255, y + 4), y, qMax(0, y - 4)).name();
        } else {
            out += m.captured();
        }
        last = m.capturedEnd();
    }
    out += sheet.mid(last);
    out.replace(QRegularExpression(QStringLiteral("border-radius:\\s*[0-9.]+px")), QStringLiteral("border-radius: 0px"));
    return out;
}

void ThemeManager::setCurrentTheme(const QString& name)
{
    // QString krimbleName = name;
    QString krimbleName = krimbleThemeId(name);   // 2026-12-05 1:10 AM MST (George: "Mauve and True Blue."): a shown name (Mauve, True Blue) is taken as its theme
    if (krimbleName.startsWith(QStringLiteral("Krimble ")) && krimbleName != QStringLiteral("Krimble dark")) krimbleName = krimbleName.mid(8);
    d->currentThemeName = (krimbleName == QStringLiteral("Krimble dark") || krimbleName == QStringLiteral("Blue") || krimbleName.contains(QStringLiteral("Krita"), Qt::CaseInsensitive)) ? QStringLiteral("Blue-Gray") : krimbleName;
    // 2026-11-30 12:40 MST (.86, George: "charcoal is not a perfect fit as a name. It's not that dark. How about Cat Grey?"):
    // the theme is now "Cat Grey"; a saved "Charcoal" opens as Cat Grey
    if (d->currentThemeName == QStringLiteral("Charcoal")) d->currentThemeName = QStringLiteral("Cat Grey");

    if (d->themeMenuAction  && d->themeMenuActionGroup) {
        QList<QAction*> list = d->themeMenuActionGroup->actions();
        Q_FOREACH (QAction* action, list) {
            // if (action->text().remove('&') == name) {
            // if (action->text().remove('&') == d->currentThemeName) {   // 695th: the mapped name, so the default's entry is checked when an old name was saved
            if (krimbleThemeId(action->text().remove('&')) == d->currentThemeName) {   // 2026-12-05 1:10 AM MST (George: "Mauve and True Blue."): compared by the theme's own name
                action->setChecked(true);
            }
        }
    }
    slotChangePalette();
}

void ThemeManager::slotChangePalette()
{
#ifdef Q_OS_ANDROID
    // Palette/font/style changes synchronously notify widgets. A callback can
    // request another theme during that notification; serialize on the GUI
    // thread and keep only the latest pending manager, not a stale QAction.
    static bool applyingPalette = false;
    static QString applyingTheme;
    static QPointer<ThemeManager> pendingManager;
    const QString requested = currentThemeName();
    if (applyingPalette) {
        // A same-theme refresh is already in progress. A later different user
        // choice still wins; clearing here also handles switching back.
        pendingManager = requested == applyingTheme ? nullptr : this;
        KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME nested request: %1").arg(requested));
        return;
    }
    {
        QScopedValueRollback<bool> applying(applyingPalette, true);
        QScopedValueRollback<QString> applyingName(applyingTheme, requested);
        applyPalette();
    }
    if (pendingManager) {
        QPointer<ThemeManager> pending = pendingManager;
        pendingManager.clear();
        QMetaObject::invokeMethod(pending.data(), "slotChangePalette", Qt::QueuedConnection);
    }
#else
    applyPalette();
#endif
}

void ThemeManager::applyPalette()
{
    if (currentThemeName() == "System") {
        d->appliedThemeName = QStringLiteral("System");
        qApp->setPalette(QPalette());
        Q_EMIT signalThemeChanged();
        return;
    }

    //qDebug() << "slotChangePalette" << sender();

    // We must clear the icon cache before the palette is changed. That way
    // The widgets can change the icons properly when they receive the
    // PaletteChange event if needed.
    KisIconUtils::clearIconCache();

    QString theme(currentThemeName());
    if (!d->themeMap.contains(theme) && theme != QStringLiteral("System")) theme = QStringLiteral("Blue-Gray");
    QString filename        = d->themeMap.value(theme);
#ifdef Q_OS_ANDROID
    QPointer<ThemeManager> self(this);
    KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME apply begin: %1").arg(theme));
#endif
    KSharedConfigPtr config = KSharedConfig::openConfig(filename);

    QPalette palette               = qApp->palette();
    QPalette::ColorGroup states[3] = { QPalette::Active, QPalette::Inactive, QPalette::Disabled };
    // TT thinks tooltips shouldn't use active, so we use our active colors for all states
    KColorScheme schemeTooltip(QPalette::Active, KColorScheme::Tooltip, config);

    for ( int i = 0; i < 3 ; ++i ) {

        QPalette::ColorGroup state = states[i];
        KColorScheme schemeView(state,      KColorScheme::View,      config);
        KColorScheme schemeWindow(state,    KColorScheme::Window,    config);
        KColorScheme schemeButton(state,    KColorScheme::Button,    config);
        KColorScheme schemeSelection(state, KColorScheme::Selection, config);

        palette.setBrush(state, QPalette::WindowText,      schemeWindow.foreground());
        palette.setBrush(state, QPalette::Window,          schemeWindow.background());
        palette.setBrush(state, QPalette::Base,            schemeView.background());
        palette.setBrush(state, QPalette::Text,            schemeView.foreground());
        palette.setBrush(state, QPalette::Button,          schemeButton.background());
        palette.setBrush(state, QPalette::ButtonText,      schemeButton.foreground());
        palette.setBrush(state, QPalette::Highlight,       schemeSelection.background());
        palette.setBrush(state, QPalette::HighlightedText, schemeSelection.foreground());
        palette.setBrush(state, QPalette::ToolTipBase,     schemeTooltip.background());
        palette.setBrush(state, QPalette::ToolTipText,     schemeTooltip.foreground());
        palette.setBrush(state, QPalette::PlaceholderText, schemeView.foreground(KColorScheme::InactiveText));

        palette.setColor(state, QPalette::Light,           schemeWindow.shade(KColorScheme::LightShade));
        palette.setColor(state, QPalette::Midlight,        schemeWindow.shade(KColorScheme::MidlightShade));
        palette.setColor(state, QPalette::Mid,             schemeWindow.shade(KColorScheme::MidShade));
        palette.setColor(state, QPalette::Dark,            schemeWindow.shade(KColorScheme::DarkShade));
        palette.setColor(state, QPalette::Shadow,          schemeWindow.shade(KColorScheme::ShadowShade));
#ifdef Q_OS_ANDROID
        palette.setColor(state, QPalette::Light,           QColor(0x4A, 0x50, 0x74));
        palette.setColor(state, QPalette::Midlight,        QColor(0x41, 0x46, 0x6A));
#endif

        palette.setBrush(state, QPalette::AlternateBase,   schemeView.background(KColorScheme::AlternateBackground));
        palette.setBrush(state, QPalette::Link,            schemeView.foreground(KColorScheme::LinkText));
        palette.setBrush(state, QPalette::LinkVisited,     schemeView.foreground(KColorScheme::VisitedText));
    }
    
    //qDebug() << ">>>>>>>>>>>>>>>>>> going to set palette on app" << theme;
    // hint for the style to synchronize the color scheme with the window manager/compositor
    qApp->setProperty("KDE_COLOR_SCHEME_PATH", filename);
#ifdef Q_OS_ANDROID
    // Venus uses its existing palette; only the approved window chrome is specialized.
    qApp->setProperty("krimbleVenusTheme", theme == QStringLiteral("Brimstone"));
    qApp->setProperty("krimblePaintedTheme", theme == QStringLiteral("Painted"));
    qApp->setProperty("krimbleMauveTheme", theme == QStringLiteral("Blue-Gray"));   // Krimble 2026-12-08: 1.0.91 list 8, Mauve's wider panel shadow (KrimbleBevelsAndTabs.inc)
    const bool krimbleOwn = theme == QStringLiteral("Blue") || theme == QStringLiteral("Blue-Gray") || theme == QStringLiteral("Warm Gray") || theme == QStringLiteral("Painted");
    qApp->setProperty("krimbleFlatTheme", theme == QStringLiteral("Warm Gray") || !krimbleOwn);
    // 2026-12-04 (George, Dec 1: "Just the panel and menu outlines." "Like you showed. Everything was good."; colors sampled from his Ps toolbars image, v4): the gray themes outline
    // their panels and menus with the Ps v4 outline color #514F50 (KrimbleBevelsAndTabs.inc)
    qApp->setProperty("krimblePsEdges", theme == QStringLiteral("Warm Gray") || theme == QStringLiteral("Cat Grey") || theme == QStringLiteral("Charcoal") || theme == QStringLiteral("Dark Modern") || theme == QStringLiteral("Modern") || theme == QStringLiteral("Light Modern"));
    // 2026-12-05 1:40 AM MST (George, 1.0.88: "Cat grey has no defining lines or bevels around anything." "Fix it." "Light modern needs edges."):
    // #514F50 sits two shades from Cat Grey's #535353 panels and Light Modern's #4c4c4c, so the outline vanished there. Those two themes
    // outline in the dark line their own style sheets already give panels (Cat Grey #282828, Light Modern #333333), with a one-line highlight
    // inside on the top and left, drawn from the panel color (KrimbleBevelsAndTabs.inc)
    // qApp->setProperty("krimblePsEdgeColor", (theme == QStringLiteral("Cat Grey") || theme == QStringLiteral("Charcoal")) ? QColor(0x28, 0x28, 0x28) : (theme == QStringLiteral("Light Modern") ? QColor(0x33, 0x33, 0x33) : QColor(0x51, 0x4f, 0x50)));
    // 2026-12-25: Light Modern remains a light theme, but use the softer gray sheet's #999999 panel border.
    qApp->setProperty("krimblePsEdgeColor", (theme == QStringLiteral("Cat Grey") || theme == QStringLiteral("Charcoal")) ? QColor(0x28, 0x28, 0x28) : (theme == QStringLiteral("Light Modern") ? QColor(0x99, 0x99, 0x99) : QColor(0x51, 0x4f, 0x50)));
    qApp->setProperty("krimblePsEdgeBevel", theme == QStringLiteral("Cat Grey") || theme == QStringLiteral("Charcoal") || theme == QStringLiteral("Light Modern"));
    qApp->setProperty("krimbleNoRaisedButtons", theme == QStringLiteral("Warm Gray"));
    qApp->setProperty("krimbleSelectionGradient", krimbleOwn && theme != QStringLiteral("Warm Gray"));
    QString krimbleSheet;
    if (theme == QStringLiteral("Blue")) {
        krimbleSheet = (krimbleVisualStyleSheet());
    } else if (theme == QStringLiteral("Blue-Gray")) {
        krimbleSheet = (krimbleRecolorSheet(krimbleVisualStyleSheet(), 236, 33));
    } else if (theme == QStringLiteral("Warm Gray")) {
        krimbleSheet = (krimbleGraySheet(krimbleVisualStyleSheet()));
    } else if (theme == QStringLiteral("Painted")) {
        // krimbleSheet = (krimblePaintedStyleSheet() + QStringLiteral(
        // "\nQScrollBar:vertical { background: #03050a; width: 18px; margin: 0px; border: 1px solid #000000; }\n"
            // "QScrollBar:horizontal { background: #0e1226; height: 16px; margin: 0px; border: 1px solid #05070f; }\n"
        // "QScrollBar:horizontal { background: #03050a; height: 18px; margin: 0px; border: 1px solid #000000; }\n"
        // "QScrollBar::handle:vertical { background: palette(button); min-height: 36px; margin: 1px; border: 1px solid palette(mid); border-radius: 3px; }\n"
        // "QScrollBar::handle:horizontal { background: palette(button); min-width: 36px; margin: 1px; border: 1px solid palette(mid); border-radius: 3px; }\n"
        // "QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; border: none; background: none; }\n"
        // "QScrollBar::add-page, QScrollBar::sub-page { background: none; }\n"));
        // Krimble 2026-11-29: scroll bars are drawn by the app style now (half-length beveled handle, darker track)
        krimbleSheet = (krimblePaintedStyleSheet());
    } else {
        krimbleSheet = (QString());
    }
    // const bool krimbleBW = theme == QStringLiteral("Black and White");
    // 2026-11-28 (George: "Remove all new themes. It's just more unnecessary stress." "I didn't say delete."): Black and White,
    // Brimstone, Modern and Charcoal are parked on branch themes-parked; here they are always off.
    // const bool krimbleBW = false;
    const bool krimbleBW = theme == QStringLiteral("Black and White");   // 2026-11-29: back
    qApp->setProperty("krimbleBWTheme", krimbleBW);
    // const bool krimbleBrim = theme == QStringLiteral("Brimstone");
    // const bool krimbleBrim = false;
    // const bool krimbleBrim = theme == QStringLiteral("Brimstone");   // 2026-12-04 (George, Dec 1: "I'd also like to try the Brimstone theme concept again. The grey shaded buttons in toolbox would be ideal for that." Dec 4: "Go. Do it all.")
    // 2026-12-07 5:40 PM MST ("Venus in Furs sucks. Remove it."): Venus in Furs (Brimstone) is removed from the theme list; its code is always off.
    const bool krimbleBrim = false;
    qApp->setProperty("krimbleBrimstoneTheme", krimbleBrim);
    // const bool krimbleModern = theme == QStringLiteral("Modern");
    // const bool krimbleModern = false;
    // const bool krimbleModern = theme == QStringLiteral("Modern");   // 2026-11-29: back
    // 2026-11-29: Modern is now "Dark Modern", with "Light Modern" beside it (both drawn by the Modern code; "Modern" kept for a saved choice)
    const bool krimbleModernLight = theme == QStringLiteral("Light Modern");
    const bool krimbleModern = theme == QStringLiteral("Dark Modern") || theme == QStringLiteral("Modern") || krimbleModernLight;
    // qApp->setProperty("krimbleModernLightTheme", krimbleModernLight);
        // 2026-11-29 (ref 1000445754.jpg): Light Modern is medium gray, so buttons and the selected tool are drawn as in Dark Modern
        // qApp->setProperty("krimbleModernLightTheme", false);
        // 2026-12-07 5:45 PM MST ("Show me an actual light modern instead of a second dark modern."): Light Modern is light again, so its
        // buttons and selected tool are drawn light (the Nov 29 light drawing in KrimbleButtonStyle.h and KoToolBoxButton.cpp)
        qApp->setProperty("krimbleModernLightTheme", krimbleModernLight);
    // const bool krimbleCharcoal = theme == QStringLiteral("Charcoal");
    // const bool krimbleCharcoal = false;
    // const bool krimbleCharcoal = theme == QStringLiteral("Charcoal");   // 2026-11-29: back
    const bool krimbleCharcoal = theme == QStringLiteral("Cat Grey") || theme == QStringLiteral("Charcoal");   // 2026-11-30 12:40 MST: renamed Cat Grey
    qApp->setProperty("krimbleModernTheme", krimbleModern || krimbleCharcoal);   // Charcoal uses Modern's outlined pill buttons
    // 2026-11-30 1:05 PM MST (George: "I think the core is #2C2C2C and selection in toolbox is #A9A9A9. Icons are #DCDCDC." "Change dark modern to the new values if they're not already correct."): Dark Modern alone (not Light Modern, which shares the Modern code) gets his toolbox values
    qApp->setProperty("krimbleDarkModernTheme", krimbleModern && !krimbleModernLight);
    qApp->setProperty("krimbleCharcoalTheme", krimbleCharcoal);
    if (krimbleBW || krimbleBrim || krimbleModern || krimbleCharcoal) {
        qApp->setProperty("krimbleFlatTheme", true);
        qApp->setProperty("krimbleNoRaisedButtons", true);
        qApp->setProperty("krimbleSelectionGradient", false);
    }

    // Publish the final theme flags before the synchronous PaletteChange event.
    KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME palette begin: %1").arg(theme));
    qApp->setPalette(palette);
    if (!self) return;
    KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME font begin: %1").arg(theme));
    {
        // these themes use a bundled font for the whole interface (Black and White: ChicagoFLF; Brimstone: Arimo Bold; Modern and Charcoal: Open Sans); other themes get the font they had before
        if (!qApp->property("krimbleFontBeforeBW").isValid()) qApp->setProperty("krimbleFontBeforeBW", qApp->font());
        const QString fontFile = krimbleBW ? QStringLiteral("ChicagoFLF.ttf") : (krimbleBrim ? QStringLiteral("Arimo-Bold.ttf") : ((krimbleModern || krimbleCharcoal) ? QStringLiteral("OpenSans-Regular.ttf") : QString()));
        if (!fontFile.isEmpty()) {
            QString family;
            QStringList candidates;
            Q_FOREACH (const QString &dir, KoResourcePaths::assetDirs("data")) candidates << dir + QStringLiteral("/fonts/") + fontFile;
            candidates << QStringLiteral("assets:/krita/fonts/") + fontFile;
            Q_FOREACH (const QString &path, candidates) {
                if (!QFile::exists(path)) continue;
                const int id = QFontDatabase::addApplicationFont(path);
                if (id >= 0) { family = QFontDatabase::applicationFontFamilies(id).value(0); break; }
            }
            if (!family.isEmpty()) {
                QFont f = qApp->property("krimbleFontBeforeBW").value<QFont>();
                f.setFamily(family);
                f.setBold(krimbleBrim);
                // 2026-12-05 1:45 AM MST (George, 1.0.88: "Brimstone needs larger text."): Brimstone's words a size larger everywhere
                if (krimbleBrim && f.pointSizeF() > 0) f.setPointSizeF(f.pointSizeF() * 1.15);
                qApp->setFont(f);
                // 2026-12-05 1:45 AM MST (George: "Cat grey ... Fonts in menus too thin. Fix it."): no Open Sans between Regular and Bold is bundled,
                // so Cat Grey's menus use the bundled Open Sans Bold
                QFont krimbleMenuFont = f;
                if (krimbleCharcoal) {
                    QStringList krimbleBoldFiles;
                    Q_FOREACH (const QString &dir, KoResourcePaths::assetDirs("data")) krimbleBoldFiles << dir + QStringLiteral("/fonts/OpenSans-Bold.ttf");
                    krimbleBoldFiles << QStringLiteral("assets:/krita/fonts/OpenSans-Bold.ttf");
                    Q_FOREACH (const QString &path, krimbleBoldFiles) {
                        if (QFile::exists(path) && QFontDatabase::addApplicationFont(path) >= 0) break;
                    }
                    krimbleMenuFont.setBold(true);
                }
                // 2026-12-05 1:45 AM MST (George: "In black and white theme ... Menu text should be a little larger."): Black and White menus a size larger
                // if (krimbleBW && krimbleMenuFont.pointSizeF() > 0) krimbleMenuFont.setPointSizeF(krimbleMenuFont.pointSizeF() * 1.15);
                // 2026-12-07 3:38 PM MST (1.0.91 list 21: "Chicago menu text should be bigger."): another step larger
                if (krimbleBW && krimbleMenuFont.pointSizeF() > 0) krimbleMenuFont.setPointSizeF(krimbleMenuFont.pointSizeF() * 1.3);
                QApplication::setFont(krimbleMenuFont, "QMenuBar");
                QApplication::setFont(krimbleMenuFont, "QMenu");
            }
        } else {
            qApp->setFont(qApp->property("krimbleFontBeforeBW").value<QFont>());
            // 2026-12-05 1:45 AM MST: menus go back to the app font when leaving a theme that changed them
            QApplication::setFont(qApp->property("krimbleFontBeforeBW").value<QFont>(), "QMenuBar");
            QApplication::setFont(qApp->property("krimbleFontBeforeBW").value<QFont>(), "QMenu");
        }
    }
    if (!self) return;
    KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME mdi background begin: %1").arg(theme));
    // Snapshot guarded MDI windows before any background change can cause a
    // synchronous layout/event callback. Do not iterate a raw allWidgets list
    // across widget mutations.
    QList<QPointer<QMdiArea>> mdiAreas;
    Q_FOREACH (QWidget *w, QApplication::allWidgets()) {
        if (QMdiArea *area = qobject_cast<QMdiArea *>(w)) mdiAreas.append(area);
    }
    for (const QPointer<QMdiArea> &area : mdiAreas) {
        if (!self) return;
        if (area) {
            if (krimbleBW) {
                QImage dot(2, 2, QImage::Format_RGB32);
                dot.setPixel(0, 0, 0xff000000); dot.setPixel(1, 1, 0xff000000);
                dot.setPixel(1, 0, 0xffffffff); dot.setPixel(0, 1, 0xffffffff);
                QPixmap pattern = QPixmap::fromImage(dot);
                pattern.setDevicePixelRatio(area->devicePixelRatioF());
                area->setBackground(QBrush(pattern));
            } else if (krimbleBrim) {
                area->setBackground(QColor(0xff, 0xfb, 0xf0));
            } else if (krimbleModernLight) {
                // area->setBackground(QColor(0x24, 0x24, 0x24));   // 2026-11-29: Light Modern image area (ref 1000445754.jpg)
                area->setBackground(QColor(0xa8, 0xa8, 0xa8));   // 2026-12-25: softer gray workspace; still distinct from Dark Modern
            } else if (krimbleModern) {
                // area->setBackground(QColor(0x1e, 0x1e, 0x1e));
                // 2026-11-30 1:05 PM MST (George: "I think the core is #2C2C2C and selection in toolbox is #A9A9A9. Icons are #DCDCDC." "Change dark modern to the new values if they're not already correct.") image area #222222 from his screenshot
                area->setBackground(QColor(0x22, 0x22, 0x22));
            } else if (krimbleCharcoal) {
                area->setBackground(QColor(0x28, 0x28, 0x28));
            } else {
                area->setBackground(qApp->palette().color(QPalette::Window).darker(135));
            }
        }
    }
    if (!krimbleSheet.isEmpty()) {
        const QString baseColor = qApp->palette().color(QPalette::Window).darker(135).name();
        krimbleSheet = (krimbleSheet + QStringLiteral("\nQMdiArea { background: %1; }\nKisWelcomePageWidget { background: %1; }\n").arg(baseColor));
        const QString recentColor = qApp->palette().color(QPalette::Window).darker(200).name();
        krimbleSheet = (krimbleSheet + QStringLiteral("\nKisWelcomePageWidget QListView#recentDocumentsListView { background: %1; border: 1px solid %2; }\n").arg(recentColor, baseColor));
    }
    if (!krimbleSheet.isEmpty() || krimbleBW || krimbleBrim || krimbleModern || krimbleCharcoal) krimbleSheet += krimbleCommonStyleSheet();
    // if (krimbleBW) krimbleSheet += krimbleBlackWhiteStyleSheet();
    if (krimbleBW) krimbleSheet += krimbleBlackWhiteStyleSheet();   // 2026-11-29: back
    // if (krimbleBrim) krimbleSheet += krimbleBrimstoneStyleSheet();
    if (krimbleBrim) krimbleSheet += krimbleBrimstoneStyleSheet();   // 2026-12-04: back
    // if (krimbleModern) krimbleSheet += krimbleModernStyleSheet();
    // if (krimbleModern) krimbleSheet += krimbleModernStyleSheet();   // 2026-11-29: back
    if (krimbleModern) krimbleSheet += krimbleModernLight ? krimbleModernLightStyleSheet() : krimbleModernStyleSheet();   // 2026-11-29: Dark or Light Modern
    // if (krimbleCharcoal) krimbleSheet += krimbleCharcoalStyleSheet();
    if (krimbleCharcoal) krimbleSheet += krimbleCharcoalStyleSheet();   // 2026-11-29: back
    if (theme == QStringLiteral("Blue-Gray")) {
        // Set the Recent Files page background, not the window or the toolbar.
        // The more specific selector wins over the generic transparent scroll content.
        krimbleSheet += QStringLiteral(
            "\nQScrollArea > QWidget#qt_scrollarea_viewport > QWidget#KisWelcomePage { background: #232438; }\n");
        krimbleSheet = krimbleRecolorSheet(krimbleSheet, 236, 33);
    } else if (theme == QStringLiteral("Warm Gray")) {
        krimbleSheet = krimbleGraySheet(krimbleSheet);
    }
    // 2026-11-29 00:05 (build 83 list 16, 21, 29; George: "We had a whole session about tabs and you threw it away"):
    // the panel tabs of build 80 (thememanager.cpp, v1.0.80-beta), brought back. Theme names without "Krimble"
    // (picklist 45); Krimble Light and Cyber are not in this branch.
    if (!krimbleSheet.isEmpty()) {
        const QColor panel = theme == QStringLiteral("Painted") ? QColor(0x35, 0x42, 0x65) : qApp->palette().color(QPalette::Window);
        // const QColor behind = panel.darker(200);
        // 2026-11-30 12:40 MST (.86, George's Cat Grey values from the regular Ps: "Large UI areas show as #535353"): in Cat Grey the
        // strip behind the document tabs is #535353, as in his screenshot; other themes as before
        const QColor behind = krimbleCharcoal ? QColor(0x53, 0x53, 0x53) : panel.darker(200);
        // Match the flat dock fill as painted by the theme, not the underlying palette.
        QColor dockFace = panel;
        QString dockSheet = krimbleSheet;
        dockSheet.remove(QRegularExpression(QStringLiteral("/\\*.*?\\*/"), QRegularExpression::DotMatchesEverythingOption));
        auto dockRules = QRegularExpression(QStringLiteral("QMainWindow\\s*,\\s*QDockWidget\\s*\\{([^}]*)\\}")).globalMatch(dockSheet);
        const QRegularExpression dockFill(QStringLiteral("(?:^|;)\\s*background\\s*:\\s*(#[0-9a-fA-F]{6})\\s*(?:;|$)"));
        while (dockRules.hasNext()) {
            const auto fill = dockFill.match(dockRules.next().captured(1));
            if (fill.hasMatch()) dockFace = QColor(fill.captured(1));
        }
        const QColor dockInactive = dockFace.darker(135);
        // Dock tabs use a raised top/left and shaded right edge. Keep both states
        // the same thickness so selecting a tab doesn't move its label or neighbors.
        // The active tab's bottom edge is its own fill, open to the panel below.
        krimbleSheet += QStringLiteral(
            "\nQMainWindow > QTabBar { background: %1; border-bottom: none; }\n"
            "QMainWindow > QTabBar::tab { border: 1px solid transparent; margin-top: 0px; margin-bottom: 0px; }\n"
            "QMainWindow > QTabBar::tab:selected { background: %2; border-top-color: %4; border-left-color: %4; "
            "border-right-color: %6; border-bottom-color: %2; }\n"
            "QMainWindow > QTabBar::tab:!selected { background: %3; border-top-color: %5; border-left-color: %5; "
            "border-right-color: %7; border-bottom-color: %7; }\n")
            .arg(dockFace.darker(118).name(), dockFace.name(), dockInactive.name(),
                 dockFace.lighter(140).name(), dockInactive.lighter(115).name(),
                 dockFace.darker(165).name(), dockInactive.darker(165).name());
        if (theme == QStringLiteral("Painted")) {
            // Krimble 2026-11-30 05:46 MST (George, start-screen shot: "Arrows point to menu bar which has nothing to separate it
            // from the gradient below. It needs a shadow line in painted theme." "Both."): a dark shadow line under the menu bar,
            // Painted only (Cyber keeps its own menu bar, KrimbleCyberTheme.h). Black, as the other shadow edges in Painted
            // (tab right edges, menu separators). Set once with the sheet; no watcher, no event filter.
            krimbleSheet += QStringLiteral("\nQMenuBar { border-bottom: 1px solid #000000; }\n");
        }
        QString tabLine = QStringLiteral("#5d6a9c");
        const int tabLineWidth = 1;
        if (theme == QStringLiteral("Blue-Gray")) tabLine = krimbleRecolorSheet(tabLine, 236, 33);
        else if (theme == QStringLiteral("Warm Gray")) tabLine = krimbleGraySheet(tabLine);
        else if (theme == QStringLiteral("Painted")) tabLine = QStringLiteral("#8a9acd");
        // 2026-12-06 9:26 PM MST ("Can you fix the other issues you cited?": the other themes got Mauve's blue line): the gray and
        // Modern themes take their tab line from their own panel color, the panel bevel's highlight (Window lighter 150,
        // KrimbleBevelsAndTabs.inc); Chicago and Venus in Furs take black, the color of their own tab edges
        else if (krimbleBW || krimbleBrim) tabLine = QStringLiteral("#000000");
        else if (krimbleModern || krimbleCharcoal) tabLine = panel.lighter(150).name();
        // 2026-12-05 12:30 AM MST (George, 1.0.88 list: "Same visual issues as the other build."; 1.0.87 list: "5. Selected image tab title
        // looks weird. Very thick black shadow on right." "Fix it."): the image tabs (the tab bar inside the image area) still had the
        // selected tab's black right edge, which with the dark gap beside it read as a thick black shadow. The selected image tab has
        // no right edge either, like the panel tabs above
        krimbleSheet += QStringLiteral("\nQMdiArea > QTabBar::tab:selected { border-right: none; }\n");
        // 2026-11-30 10:15 MST (.86, George: "marked the top of the panel area for one long hilight if possible"):
        // dialog tabs (QTabWidget) get the same light line as the panel tabs (design rule 5): the top edge of the
        // panel area, one unbroken line under the whole tab row. The pane is pulled up 1 unit under the tabs, and the
        // selected tab's bottom edge is already the pane's color (KrimbleCommonStyle.h), so the line stays open only
        // where the selected tab merges into the panel. Never black, never on the unselected tabs themselves (RULE, Nov 29).
        // The unselected dialog tabs stop 1 unit short (margin), so the line shows under them instead of being covered.
        krimbleSheet += QStringLiteral("\nQTabWidget::pane { border-top: %2px solid %1; top: -%2px; }\nQTabWidget > QTabBar::tab:!selected { margin-bottom: %2px; }\n")
                            .arg(tabLine).arg(tabLineWidth);
        // 2026-12-06 9:22 PM MST (.90 list 1: "The unselected tab needs a hilights line, but nowhere near as bright as the selected tab."):
        // the unselected dialog tabs (Preferences, Document Information, New) get a highlight along their top edge, the selected tab's
        // light line at 40% strength over the tab's own color, so it follows every theme. Still nothing under them (RULE, Nov 29).
        if (!krimbleBW && !krimbleBrim) {   // 9:26 PM: Chicago and Venus in Furs keep their own black tab edges
            QColor krimbleDimLine(tabLine);
            krimbleDimLine.setAlphaF(0.4);
            const QString dim = QStringLiteral("rgba(%1, %2, %3, 40%)").arg(krimbleDimLine.red()).arg(krimbleDimLine.green()).arg(krimbleDimLine.blue());
            krimbleSheet += QStringLiteral("\nQTabWidget > QTabBar::tab:!selected, QTabBar#krimbleNewDialogTabs::tab:!selected { border-top: %2px solid %1; }\n")
                                .arg(dim).arg(tabLineWidth);
        }
        // 2026-12-06 9:31 PM MST (.90 list 3: "Put hilight along top edge of area to match top of tab. Don't put it under the selected tab.
        // Only the unselected tabs."): the New dialog's tabs (a plain tab bar over a page area, not a QTabWidget) get the selected tab's light
        // line under each unselected tab, which is the top edge of the page area there; none under the selected tab
        krimbleSheet += QStringLiteral("\nQTabBar#krimbleNewDialogTabs::tab:!selected { border-bottom: %2px solid %1; }\nQTabBar#krimbleNewDialogTabs::tab:selected { border-bottom: none; }\n")
                            .arg(tabLine).arg(tabLineWidth);
        // Krimble 2026-12-08 (1.0.91 list 9: "Preferences needs dark area above tabs on top."; 11: "File - New dialog needs dark above
        // tabs."): the top row of tabs in Preferences (its own tab widget, marked krimbleTopTabs in kis_dlg_preferences.cc) and in New
        // stands on a dark band, the same dark as the strip behind the image tabs (behind, above), with 6 of it showing above the tabs.
        // The rows of tabs inside a page are not touched.
        krimbleSheet += QStringLiteral("\nQTabWidget[krimbleTopTabs=\"true\"] > QTabBar, QTabBar#krimbleNewDialogTabs { background: %1; }\n"
                                       "QTabWidget[krimbleTopTabs=\"true\"] > QTabBar::tab, QTabBar#krimbleNewDialogTabs::tab { margin-top: 6px; }\n")
                            .arg(behind.name());
    }
    // Krimble 2026-11-28 (George: "the scrollbar on the layers is too small and has no grips. Check all scroll bars in
    // the app for size and grips." "Big enough for a finger" "Middle"): every scroll bar, every theme, 40 units thick
    // krimbleSheet += QStringLiteral("\nQScrollBar:vertical { width: 40px; }\nQScrollBar:horizontal { height: 40px; }\n");
    // 2026-11-28 23:50 (George, build 83: "Giant scrollbars double what they should be." "Fix the scroll bars."): half of 40
    // krimbleSheet += QStringLiteral("\nQScrollBar:vertical { width: 20px; }\nQScrollBar:horizontal { height: 20px; }\n");
    // 2026-11-29 (build 84 list 2, poo1: "Scroll bar is too thin"): 24, the same as the app style (this sheet rule wins over it)
    krimbleSheet += QStringLiteral("\nQScrollBar:vertical { width: 24px; }\nQScrollBar:horizontal { height: 24px; }\n");
    // Krimble 2026-11-29 (George: "Stop using watchers." "move the menu look into the app style"): the menu colors are
    // read from this theme's sheet once, handed to the app style (KrimbleButtonStyle draws every menu with them and with
    // the column dividers), and the menu rules are taken out of the sheet, so the sheet no longer draws menus.
    {
        auto krimbleTake = [&krimbleSheet](const QString &pattern) {
            QString block;
            QRegularExpression re(pattern);
            QRegularExpressionMatch m = re.match(krimbleSheet);
            while (m.hasMatch()) {
                // if (block.isEmpty()) block = m.captured(0);
                // 2026-11-30 12:10 MST (.86, George: "the charcoal theme has dark menus that are unreadable and everything looks
                // ghosted." "Themes are universal."): keep every block, in sheet order, not only the first. The shared rules
                // (KrimbleCommonStyle.h) come before Charcoal's own, and their colorless QMenu block was the one kept, so Charcoal's
                // light menu color was thrown away and its dark menu words were drawn on the dark panel gray.
                block += m.captured(0) + QLatin1Char('\n');
                krimbleSheet.remove(m.capturedStart(0), m.capturedLength(0));
                m = re.match(krimbleSheet);
            }
            return block;
        };
        auto krimbleValue = [](const QString &block, const QString &name) {
            const QString clean = QString(block).remove(QRegularExpression(QStringLiteral("/\\*.*?\\*/")));
            // QRegularExpressionMatch m = QRegularExpression(QStringLiteral("(?:^|[\\s;{])") + name + QStringLiteral("\\s*:\\s*([^;}]+)")).match(clean);
            // return m.hasMatch() ? QColor(m.captured(1).trimmed()) : QColor();
            // 2026-11-30 12:10 MST (.86, Charcoal menus): the last value wins, as it does in a style sheet
            QColor found;
            QRegularExpressionMatchIterator it = QRegularExpression(QStringLiteral("(?:^|[\\s;{])") + name + QStringLiteral("\\s*:\\s*([^;}]+)")).globalMatch(clean);
            while (it.hasNext()) {
                const QColor c(it.next().captured(1).trimmed());
                if (c.isValid()) found = c;
            }
            return found;
        };
        const QString menuBlock = krimbleTake(QStringLiteral("(?<![>\\w#.:-])(?<!>\\s)QMenu\\s*\\{[^}]*\\}"));
        const QString selectedBlock = krimbleTake(QStringLiteral("(?<![>\\w#.:-])QMenu::item:selected\\s*\\{[^}]*\\}"));
        krimbleTake(QStringLiteral("(?<![>\\w#.:-])QMenu::separator\\s*\\{[^}]*\\}"));
        const QColor menuBack = krimbleValue(menuBlock, QStringLiteral("background"));
        // const QColor menuText = krimbleValue(menuBlock, QStringLiteral("color"));
        // 2026-11-30 12:10 MST (.86, Charcoal menus): a theme may give its menu words on QMenu::item (Charcoal does: #1a1a1a);
        // read that block too, without taking it out, so the words get that color and not the light panel text
        QColor menuText = krimbleValue(menuBlock, QStringLiteral("color"));
        if (!menuText.isValid()) {
            QString itemBlocks;
            QRegularExpressionMatchIterator it = QRegularExpression(QStringLiteral("(?<![>\\w#.:-])QMenu::item\\s*\\{[^}]*\\}")).globalMatch(krimbleSheet);
            while (it.hasNext()) itemBlocks += it.next().captured(0) + QLatin1Char('\n');
            menuText = krimbleValue(itemBlocks, QStringLiteral("color"));
        }
        const QColor menuSelected = krimbleValue(selectedBlock, QStringLiteral("background"));
        qApp->setProperty("krimbleMenuBack", menuBack.isValid() ? menuBack : QColor());
        qApp->setProperty("krimbleMenuText", menuText.isValid() ? menuText : QColor());
        qApp->setProperty("krimbleMenuSelected", menuSelected.isValid() ? menuSelected : QColor(0x0b, 0x87, 0xdd));
        QColor menuEdge;
        {
            const QString clean = QString(menuBlock).remove(QRegularExpression(QStringLiteral("/\\*.*?\\*/")));
            QRegularExpressionMatchIterator it = QRegularExpression(QStringLiteral("border(?:-color)?\\s*:[^;}]*?(#[0-9a-fA-F]{6})")).globalMatch(clean);
            while (it.hasNext()) menuEdge = QColor(it.next().captured(1));
        }
        // Keep the Black and White menu frame as-is. Other themes use an outline darker than the menu fill.
        if (!krimbleBW) {
            const QColor fill = menuBack.isValid() ? menuBack : palette.color(QPalette::Window);
            if (theme == QStringLiteral("Blue-Gray") || theme == QStringLiteral("Blue")) {
                menuEdge = QColor(0x1b, 0x21, 0x34);
            } else if (theme == QStringLiteral("Cat Grey") || theme == QStringLiteral("Charcoal")) {
                menuEdge = QColor(0x28, 0x28, 0x28);
            } else if (krimbleModern && !krimbleModernLight && fill == QColor(Qt::black)) {
                // A pure-black menu needs a visible edge on dark panels.
                if (!menuEdge.isValid() || menuEdge == QColor(Qt::black)) menuEdge = QColor(0x3f, 0x3f, 0x3f);
            } else if (fill.lightness() < 128 || !menuEdge.isValid() || menuEdge == QColor(Qt::black)
                       || menuEdge.lightness() >= fill.lightness()) {
                menuEdge = fill.darker(130);
            }
        }
        qApp->setProperty("krimbleMenuEdge", menuEdge.isValid() ? menuEdge : QColor(0, 0, 0));
        // 2026-12-07 5:12 PM MST (1.0.91 list 4, his arrows at the top left corner of the open Image menu; "3. Right."): the menu's
        // edge line stopped where the menu starts, under the title. The open title now has the same line down its left and right
        // sides, so the line runs up from the menu into the title as one shape. Every title keeps a clear 1 unit line on each side so
        // nothing moves when one opens; where a theme had no line there, the room comes out of the title's padding (12 -> 11), and
        // Mauve and True Blue, which had a line and a 1 unit gap on each side of the title, lose the gap and get it back as padding
        // (12 -> 13), so the open title starts exactly where its menu starts. Not Brimstone (its menus have a bevel, no line).
        if (!krimbleBrim && menuEdge.isValid()) {
            QString barItems;
            QRegularExpressionMatchIterator it = QRegularExpression(QStringLiteral("QMenuBar::item\\s*\\{[^}]*\\}")).globalMatch(krimbleSheet);
            while (it.hasNext()) barItems += it.next().captured(0) + QLatin1Char('\n');
            barItems.remove(QRegularExpression(QStringLiteral("/\\*.*?\\*/"), QRegularExpression::DotMatchesEverythingOption));
            const bool krimbleItemHadLine = barItems.contains(QRegularExpression(QStringLiteral("border\\s*:\\s*1px")));
            const bool krimbleItemHadGap = barItems.contains(QRegularExpression(QStringLiteral("margin\\s*:\\s*1px\\s+1px")));
            const int krimbleSidePad = 6 - (krimbleItemHadLine ? 0 : 1) + (krimbleItemHadGap ? 1 : 0);
            krimbleSheet += QStringLiteral("\nQMenuBar::item { border-left: 1px solid transparent; border-right: 1px solid transparent;"
                                           " margin-left: 0px; margin-right: 0px; padding-left: %1px; padding-right: %1px; }\n"
                                           "QMenuBar::item:pressed { border-left: 1px solid %2; border-right: 1px solid %2; }\n")
                                .arg(krimbleSidePad).arg(menuEdge.name());
        }
    }
    // 2026-12-05 12:30 AM MST (George, 1.0.88 list: "Same visual issues as the other build."; 1.0.87 list: "2. Orange K icon on top of
    // File menu title." "Good fix."): the K is painted at the menu bar's far left (KrimbleBevelsAndTabs.inc), but the menu bar's own
    // padding is only set once an image is open (KrimbleMenuBarFilter::placeK, installed when the first image window is added), so
    // on the start screen "File" sat under the K. Now a fixed left padding in the sheet from the start, no new watcher: the same room
    // placeK gives (the K's size, the font's height, at least 14, plus 2, less 8; George Nov 28: "13 then."). Only where the K is
    // painted from the start: not Black and White or the flat themes.
    if (!krimbleBW && !qApp->property("krimbleFlatTheme").toBool()) {
        const int krimbleKSize = krimbleMenuKSizeHint(qApp->font("QMenuBar"));
        // krimbleSheet += QStringLiteral("\nQMenuBar { padding-left: %1px; }\n").arg(qMax(0, 2 + krimbleKSize - 8));
        // 2026-12-07 3:38 PM MST (1.0.91 list 1: "Pre-load still maps orange K onto File menu title. Scoot."): the 8 taken back is
        // given back, so File starts clear of the K before an image is open
        krimbleSheet += QStringLiteral("\nQMenuBar { padding-left: %1px; }\n").arg(qMax(0, 2 + krimbleKSize));
    }
    if (qApp->property("krimbleVenusTheme").toBool()) {
        krimbleSheet += QStringLiteral(
            "\nQWidget#krimbleWindowTitleBar, QToolBar#krimbleWindowChromeToolbar, KisUtilityTitleBar { background: #000080; }\n"
            "QWidget#krimbleWindowTitleBar QLabel, KoDockWidgetTitleBar QLabel, KisUtilityTitleBar > QLabel { color: #ffffff; background: transparent; }\n"
            "QStatusBar { padding: 0px; min-height: 0px; max-height: 28px; }\n"
            "QStatusBar QToolButton, QStatusBar QPushButton, QStatusBar QLabel, QStatusBar QProgressBar, QStatusBar QSlider, "
            "QStatusBar QSpinBox, QStatusBar QDoubleSpinBox, QStatusBar QComboBox, QStatusBar KisAngleSelector, "
            "QStatusBar KisSliderSpinBox, QStatusBar KisDoubleSliderSpinBox { min-height: 0px; max-height: 24px; padding: 0px; }\n"
            "QStatusBar > QFrame { min-height: 0px; max-height: 24px; }\n");
    }
    KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME stylesheet begin: %1").arg(theme));
    qApp->setStyleSheet(krimbleSheet);   // 696th: the one and only call
    if (!self) return;
    KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME notifier begin: %1").arg(theme));
#else
    qApp->setPalette(palette);
#endif
    KisConfigNotifier::instance()->notifyColorThemeChanged(filename);
#ifdef Q_OS_ANDROID
    if (!self) return;
    KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME apply complete: %1").arg(theme));
#endif
    // The checked menu action may already represent a later queued request.
    // Publish what was actually applied, not that pending selection.
    d->appliedThemeName = theme;

    Q_EMIT signalThemeChanged();
}

void ThemeManager::setThemeMenuAction(KActionMenu* const action)
{
    d->themeMenuAction = action;
    populateThemeMenu();
}

void ThemeManager::registerThemeActions(KisKActionCollection *actionCollection)
{
    if (!d->themeMenuAction) return;
    actionCollection->addAction("theme_menu", d->themeMenuAction);
}

void ThemeManager::populateThemeMenu()
{
    if (!d->themeMenuAction) return;

    d->themeMenuAction->menu()->clear();
    delete d->themeMenuActionGroup;

    d->themeMenuActionGroup = new QActionGroup(d->themeMenuAction);
    connect(d->themeMenuActionGroup, SIGNAL(triggered(QAction*)),
            this, SLOT(slotChangePalette())
#ifdef Q_OS_ANDROID
            // Let the menu action and its popup input dispatch unwind before
            // repolishing the entire open editor.
            , Qt::QueuedConnection
#endif
            );

    QAction * action;
    QStringList schemeFiles = KoResourcePaths::findAllAssets("data", "color-schemes/*.colors");
    schemeFiles += KoResourcePaths::findAllAssets("genericdata", "color-schemes/*.colors");

    QMap<QString, QAction*> actionMap;
    for (int i = 0; i < schemeFiles.size(); ++i) {
        const QString filename  = schemeFiles.at(i);
        const QFileInfo info(filename);
        KSharedConfigPtr config = KSharedConfig::openConfig(filename);
        QIcon icon = createSchemePreviewIcon(config);
        KConfigGroup group(config, "General");
        const QString name = group.readEntry("Name", info.completeBaseName());
        // action = new QAction(name, d->themeMenuActionGroup);
        action = new QAction(krimbleThemeLabel(name), d->themeMenuActionGroup);   // 2026-12-05 1:10 AM MST (George: "Mauve and True Blue."): the shown name
        action->setIcon(icon);
        action->setCheckable(true);
        // actionMap.insert(name, action);
        actionMap.insert(krimbleThemeLabel(name), action);   // 2026-12-05 1:10 AM MST (George: "Mauve and True Blue."): listed in order of the shown names
    }

#ifdef Q_OS_MAC
    // Add a "System" theme, which resets the palette to system colors
    // It only seems to work as expected on macOS.
    action = new QAction("System", d->themeMenuActionGroup);
    action->setCheckable(true);
    actionMap.insert("System", action);
#endif

    // sort the list
    QStringList actionMapKeys = actionMap.keys();
    actionMapKeys.sort();

    const QString requestedThemeName = d->currentThemeName.isEmpty() ? QStringLiteral("Blue-Gray")
                                                                     : d->currentThemeName;
    Q_FOREACH (const QString& name, actionMapKeys) {
        // if (name == requestedThemeName) {
        if (krimbleThemeId(name) == requestedThemeName) {   // 2026-12-05 1:10 AM MST (George: "Mauve and True Blue."): compared by the theme's own name
            actionMap.value(name)->setChecked(true);
        }
        d->themeMenuAction->addAction(actionMap.value(name));
    }
}

QPixmap ThemeManager::createSchemePreviewIcon(const KSharedConfigPtr& config)
{
    // code taken from kdebase/workspace/kcontrol/colors/colorscm.cpp
    const uchar bits1[] = { 0xff, 0xff, 0xff, 0x2c, 0x16, 0x0b };
    const uchar bits2[] = { 0x68, 0x34, 0x1a, 0xff, 0xff, 0xff };
    const QSize bitsSize(24, 2);
    const QBitmap b1    = QBitmap::fromData(bitsSize, bits1);
    const QBitmap b2    = QBitmap::fromData(bitsSize, bits2);

    QPixmap pixmap(23, 16);
    pixmap.fill(Qt::black); // FIXME use some color other than black for borders?

    KConfigGroup group(config, "WM");
    QPainter p(&pixmap);
    KColorScheme windowScheme(QPalette::Active, KColorScheme::Window, config);
    p.fillRect(1,  1, 7, 7, windowScheme.background());
    p.fillRect(2,  2, 5, 2, QBrush(windowScheme.foreground().color(), b1));

    KColorScheme buttonScheme(QPalette::Active, KColorScheme::Button, config);
    p.fillRect(8,  1, 7, 7, buttonScheme.background());
    p.fillRect(9,  2, 5, 2, QBrush(buttonScheme.foreground().color(), b1));

    p.fillRect(15,  1, 7, 7, group.readEntry("activeBackground", QColor(96, 148, 207)));
    p.fillRect(16,  2, 5, 2, QBrush(group.readEntry("activeForeground", QColor(255, 255, 255)), b1));

    KColorScheme viewScheme(QPalette::Active, KColorScheme::View, config);
    p.fillRect(1,  8, 7, 7, viewScheme.background());
    p.fillRect(2, 12, 5, 2, QBrush(viewScheme.foreground().color(), b2));

    KColorScheme selectionScheme(QPalette::Active, KColorScheme::Selection, config);
    p.fillRect(8,  8, 7, 7, selectionScheme.background());
    p.fillRect(9, 12, 5, 2, QBrush(selectionScheme.foreground().color(), b2));

    p.fillRect(15,  8, 7, 7, group.readEntry("inactiveBackground", QColor(224, 223, 222)));
    p.fillRect(16, 12, 5, 2, QBrush(group.readEntry("inactiveForeground", QColor(20, 19, 18)), b2));

    p.end();
    return pixmap;
}

void ThemeManager::populateThemeMap()
{
    QStringList schemeFiles = KoResourcePaths::findAllAssets("data", "color-schemes/*.colors");
    schemeFiles += KoResourcePaths::findAllAssets("genericdata", "color-schemes/*.colors");
    
    for (int i = 0; i < schemeFiles.size(); ++i) {
        const QString filename  = schemeFiles.at(i);
        const QFileInfo info(filename);
        KSharedConfigPtr config = KSharedConfig::openConfig(filename);
        KConfigGroup group(config, "General");
        const QString name = group.readEntry("Name", info.completeBaseName());
        d->themeMap.insert(name, filename);
    }


}

}  // namespace Digikam
