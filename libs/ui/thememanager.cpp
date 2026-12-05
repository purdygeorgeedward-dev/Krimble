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
#include <QStandardPaths>
#include <QDir>
#include <QImage>

#include <klocalizedstring.h>
#include <kcolorscheme.h>
#include <kactioncollection.h>
#include <KoResourcePaths.h>
#include <kactionmenu.h>
#include <kconfig.h>
#include <kconfiggroup.h>

#include <kis_icon.h>
#include <kis_config_notifier.h>
#include "KrimbleVisualStyle.h"
// #include "KrimbleAquaPaint.h"   (2026-12-01: no aqua)
#include "KrimbleCommonStyle.h"
#include "KrimbleVisualStylePainted.h"
#include "KrimbleCyberTheme.h"
#include "KrimbleModernStyle.h"   // 2026-11-29: Dark Modern (from fork-1.0.71)
#include "KrimbleModernLightStyle.h"   // 2026-11-29: Light Modern
#include "KrimbleCharcoalStyle.h"   // 2026-11-29: Charcoal (from fork-1.0.71)
#include "KrimbleBlackWhiteStyle.h"   // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so.")
#include "KrimbleBrimstoneStyle.h"   // 2026-12-04 (.85, from .86; George, Dec 1: "I'd also like to try the Brimstone theme concept again. The grey shaded buttons in toolbox would be ideal for that." Dec 4: "Go. Do it all.")
#include <QFontDatabase>
#include <QMdiArea>
#include <QFontInfo>
#include <QFontMetrics>

#ifdef __APPLE__
#include <QStyle>
#endif

namespace Digikam
{

class ThemeManager::ThemeManagerPriv
{
public:

    ThemeManagerPriv()
        : themeMenuActionGroup(0)
        , themeMenuAction(0)
    {
    }

    QString                currentThemeName;
    QMap<QString, QString> themeMap;

    QActionGroup*          themeMenuActionGroup;
    KActionMenu*           themeMenuAction;
};

ThemeManager::ThemeManager(const QString &theme, QObject *parent)
    : QObject(parent)
    , d(new ThemeManagerPriv)
{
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
    return id;
}
static QString krimbleThemeId(const QString &label)
{
    if (label == QStringLiteral("Mauve")) return QStringLiteral("Blue-Gray");
    if (label == QStringLiteral("True Blue")) return QStringLiteral("Painted");
    return label;
}

QString ThemeManager::currentThemeName() const
{
    QString themeName;
    if (d->themeMenuAction && d->themeMenuActionGroup) {

        QAction* action = d->themeMenuActionGroup->checkedAction();
        if (action) {
            // themeName = action->text().remove('&');
            themeName = krimbleThemeId(action->text().remove('&'));   // 2026-12-05 1:10 AM MST (George: "Mauve and True Blue."): the shown name back to the theme's own name
        }

    }
    else if (!d->currentThemeName.isEmpty()) {

        themeName = d->currentThemeName;
    }
    if (themeName.isEmpty()) {
        // themeName = "Krimble Blue-Gray";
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

static QString krimbleLightSheet(const QString &sheet)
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
        if (h >= 180 && h <= 260 && sat > 140 && v > 90) {
            out += m.captured();
        } else {
            int nv;
            if (v <= 12) nv = 120;
            else if (v < 60) nv = 247;
            else if (v < 150) nv = qMin(250, v + 140);
            else nv = qMax(20, 275 - v);
            out += QColor::fromHsv(215, qMin(sat, 10), nv).name();
        }
        last = m.capturedEnd();
    }
    out += sheet.mid(last);
    out.replace(QRegularExpression(QStringLiteral("color:\\s*white\\b")), QStringLiteral("color: #1c1f2e"));
    out += QStringLiteral("\nQPushButton, QPushButton:hover, QPushButton:pressed, QPushButton:default, QPushButton:checked { color: #ffffff; }"
                          "\nQPushButton:disabled { color: #7a7f95; }"
                          "\nQAbstractItemView::item:selected, QMenu::item:selected { color: #ffffff; }\n");
    return out;
}

void ThemeManager::setCurrentTheme(const QString& name)
{
    // d->currentThemeName = (name == QStringLiteral("Krimble dark") || name == QStringLiteral("Krimble Blue") || name.contains(QStringLiteral("Krita"), Qt::CaseInsensitive)) ? QStringLiteral("Krimble Blue-Gray") : name;
    // Krimble 2026-11-29 10:54 MST (George: "Kill it. Novelty crap."): Cyber is gone; anyone who had it saved gets Blue-Gray
    // d->currentThemeName = (name == QStringLiteral("Krimble dark") || name == QStringLiteral("Krimble Blue") || name == QStringLiteral("Krimble Cyber") || name.contains(QStringLiteral("Krita"), Qt::CaseInsensitive)) ? QStringLiteral("Krimble Blue-Gray") : name;
    // Krimble 2026-11-29 11:05 MST (George: "no theme should have the word Krimble in the title."): theme names without "Krimble", as on fork-1.0.71
    // QString krimbleName = name;
    QString krimbleName = krimbleThemeId(name);   // 2026-12-05 1:10 AM MST (George: "Mauve and True Blue."): a shown name (Mauve, True Blue) is taken as its theme
    if (krimbleName.startsWith(QStringLiteral("Krimble ")) && krimbleName != QStringLiteral("Krimble dark")) krimbleName = krimbleName.mid(8);
    d->currentThemeName = (krimbleName == QStringLiteral("Krimble dark") || krimbleName == QStringLiteral("Blue") || krimbleName == QStringLiteral("Cyber") || krimbleName.contains(QStringLiteral("Krita"), Qt::CaseInsensitive)) ? QStringLiteral("Blue-Gray") : krimbleName;
    // 2026-11-30 12:40 MST (.86, George: "charcoal is not a perfect fit as a name. It's not that dark. How about Cat Grey?"):
    // the theme is now "Cat Grey"; a saved "Charcoal" opens as Cat Grey (brought to .85 on 2026-12-01: "the same features")
    if (d->currentThemeName == QStringLiteral("Charcoal")) d->currentThemeName = QStringLiteral("Cat Grey");

    if (d->themeMenuAction  && d->themeMenuActionGroup) {
        QList<QAction*> list = d->themeMenuActionGroup->actions();
        Q_FOREACH (QAction* action, list) {
            // if (action->text().remove('&') == d->currentThemeName) {
            if (krimbleThemeId(action->text().remove('&')) == d->currentThemeName) {   // 2026-12-05 1:10 AM MST (George: "Mauve and True Blue."): compared by the theme's own name
                action->setChecked(true);
            }
        }
    }
    slotChangePalette();
}

void ThemeManager::slotChangePalette()
{
    if (currentThemeName() == "System") {
        qApp->setPalette(QPalette());
        Q_EMIT signalThemeChanged();
        return;
    }

    KisIconUtils::clearIconCache();

    QString theme(currentThemeName());
    // if (!d->themeMap.contains(theme) && theme != QStringLiteral("System")) theme = QStringLiteral("Krimble Blue-Gray");
    if (!d->themeMap.contains(theme) && theme != QStringLiteral("System")) theme = QStringLiteral("Blue-Gray");
    QString filename        = d->themeMap.value(theme);
    KSharedConfigPtr config = KSharedConfig::openConfig(filename);

    QPalette palette               = qApp->palette();
    QPalette::ColorGroup states[3] = { QPalette::Active, QPalette::Inactive, QPalette::Disabled };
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
        // 2026-12-04 (George, Dec 1: "Offer a raised button option that is agnostic and works with any theme, not just one."): the raised toolbox buttons take their edges
        // from the theme's own shades, kept before the Android Light override below (that override is the Blue-Gray color in every theme)
        if (state == QPalette::Active) {
            qApp->setProperty("krimbleRaisedHi", schemeWindow.shade(KColorScheme::LightShade));
            qApp->setProperty("krimbleRaisedLo", schemeWindow.shade(KColorScheme::DarkShade));
        }
#ifdef Q_OS_ANDROID
        palette.setColor(state, QPalette::Light,           QColor(0x4A, 0x50, 0x74));
        palette.setColor(state, QPalette::Midlight,        QColor(0x41, 0x46, 0x6A));
#endif

        palette.setBrush(state, QPalette::AlternateBase,   schemeView.background(KColorScheme::AlternateBackground));
        palette.setBrush(state, QPalette::Link,            schemeView.foreground(KColorScheme::LinkText));
        palette.setBrush(state, QPalette::LinkVisited,     schemeView.foreground(KColorScheme::VisitedText));
    }

    qApp->setProperty("KDE_COLOR_SCHEME_PATH", filename);
    qApp->setPalette(palette);
#ifdef Q_OS_ANDROID
    // const bool krimbleCyber = theme == QStringLiteral("Krimble Cyber");
    const bool krimbleCyber = theme == QStringLiteral("Cyber");
    const bool krimbleCharcoal = theme == QStringLiteral("Cat Grey") || theme == QStringLiteral("Charcoal");   // 2026-12-01 (.86 Nov 30 12:40 MST): renamed Cat Grey
    qApp->setProperty("krimbleCyberTheme", krimbleCyber);
    const bool krimbleBW = theme == QStringLiteral("Black and White");   // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so.")
    qApp->setProperty("krimbleBWTheme", krimbleBW);
    const bool krimbleBrim = theme == QStringLiteral("Brimstone");   // 2026-12-04 (.85, from .86; George, Dec 1: "I'd also like to try the Brimstone theme concept again. The grey shaded buttons in toolbox would be ideal for that." Dec 4: "Go. Do it all.")
    qApp->setProperty("krimbleBrimstoneTheme", krimbleBrim);
    qApp->setProperty("krimbleSeeThroughMenus", krimbleCyber);
    // qApp->setProperty("krimblePaintedTheme", theme == QStringLiteral("Krimble Painted") || krimbleCyber);
    qApp->setProperty("krimblePaintedTheme", theme == QStringLiteral("Painted") || krimbleCyber);
    // qApp->setProperty("krimbleFlatTheme", theme == QStringLiteral("Krimble Dark Gray") || !theme.startsWith(QStringLiteral("Krimble")));
    // Krimble 2026-11-29 11:05 MST (George: "no theme should have the word Krimble in the title."): theme names without "Krimble", as on fork-1.0.71
    const bool krimbleOwn = theme == QStringLiteral("Blue") || theme == QStringLiteral("Blue-Gray") || theme == QStringLiteral("Dark Gray") || theme == QStringLiteral("Light") || theme == QStringLiteral("Painted") || theme == QStringLiteral("Cyber");
    qApp->setProperty("krimbleFlatTheme", theme == QStringLiteral("Dark Gray") || !krimbleOwn);
    // 2026-12-04 (George, Dec 1: "Just the panel and menu outlines." "Like you showed. Everything was good."; colors sampled from his Ps toolbars image, v4): the gray themes outline
    // their panels and menus with the Ps v4 outline color #514F50 (KrimbleBevelsAndTabs.inc)
    qApp->setProperty("krimblePsEdges", theme == QStringLiteral("Dark Gray") || theme == QStringLiteral("Light") || theme == QStringLiteral("Cat Grey") || theme == QStringLiteral("Charcoal") || theme == QStringLiteral("Dark Modern") || theme == QStringLiteral("Light Modern"));
    // qApp->setProperty("krimbleNoRaisedButtons", theme == QStringLiteral("Krimble Dark Gray") || krimbleCyber);
    qApp->setProperty("krimbleNoRaisedButtons", theme == QStringLiteral("Dark Gray") || krimbleCyber);
    // qApp->setProperty("krimbleSelectionGradient", theme.startsWith(QStringLiteral("Krimble")) && theme != QStringLiteral("Krimble Dark Gray"));
    qApp->setProperty("krimbleSelectionGradient", krimbleOwn && theme != QStringLiteral("Dark Gray"));
    QString krimbleSheet;
    // if (theme == QStringLiteral("Krimble Blue")) {
    if (theme == QStringLiteral("Blue")) {
        krimbleSheet = (krimbleVisualStyleSheet());
    // } else if (theme == QStringLiteral("Krimble Blue-Gray")) {
    } else if (theme == QStringLiteral("Blue-Gray")) {
        krimbleSheet = (krimbleRecolorSheet(krimbleVisualStyleSheet(), 236, 33));
    // } else if (theme == QStringLiteral("Krimble Dark Gray")) {
    } else if (theme == QStringLiteral("Dark Gray")) {
        krimbleSheet = (krimbleGraySheet(krimbleVisualStyleSheet()));
    // } else if (theme == QStringLiteral("Krimble Light")) {
    } else if (theme == QStringLiteral("Light")) {
        krimbleSheet = (krimbleLightSheet(krimbleVisualStyleSheet()));
    // } else if (theme == QStringLiteral("Krimble Painted") || krimbleCyber) {
    } else if (theme == QStringLiteral("Painted") || krimbleCyber) {
        krimbleSheet = (krimblePaintedStyleSheet());
        if (krimbleCyber) krimbleSheet += QStringLiteral(
            "\nQScrollBar:vertical { background: #03050a; width: 18px; margin: 0px; border: 1px solid #000000; }\n"
            "QScrollBar:horizontal { background: #03050a; height: 18px; margin: 0px; border: 1px solid #000000; }\n"
            "QScrollBar::handle:vertical { background: palette(button); min-height: 36px; margin: 1px; border: 1px solid palette(mid); border-radius: 3px; }\n"
            "QScrollBar::handle:horizontal { background: palette(button); min-width: 36px; margin: 1px; border: 1px solid palette(mid); border-radius: 3px; }\n"
            "QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; border: none; background: none; }\n"
            "QScrollBar::add-page, QScrollBar::sub-page { background: none; }\n");
    } else {
        krimbleSheet = (QString());
    }
    if (!krimbleSheet.isEmpty()) {
        const QString baseColor = qApp->palette().color(QPalette::Window).darker(135).name();
        krimbleSheet = (krimbleSheet + QStringLiteral("\nQMdiArea { background: %1; }\nKisWelcomePageWidget { background: %1; }\n").arg(baseColor));
        const QString recentColor = qApp->palette().color(QPalette::Window).darker(200).name();
        krimbleSheet = (krimbleSheet + QStringLiteral("\nKisWelcomePageWidget QListView#recentDocumentsListView { background: %1; border: 1px solid %2; }\n").arg(recentColor, baseColor));
    }
    // if (!krimbleSheet.isEmpty()) krimbleSheet += (theme == QStringLiteral("Krimble Light") ? krimbleLightSheet(krimbleCommonStyleSheet()) : krimbleCommonStyleSheet());
    if (!krimbleSheet.isEmpty()) krimbleSheet += (theme == QStringLiteral("Light") ? krimbleLightSheet(krimbleCommonStyleSheet()) : krimbleCommonStyleSheet());
    // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): Black and White has no base sheet; the common sheet,
    // then its own sheet after it so it wins (as .86)
    if (krimbleBW) krimbleSheet += krimbleCommonStyleSheet() + krimbleBlackWhiteStyleSheet();
    if (krimbleBrim) krimbleSheet += krimbleCommonStyleSheet() + krimbleBrimstoneStyleSheet();   // 2026-12-04 (.85, from .86): Brimstone, its sheet after the common one
    // if (theme == QStringLiteral("Krimble Blue-Gray")) krimbleSheet = krimbleRecolorSheet(krimbleSheet, 236, 33);
    if (theme == QStringLiteral("Blue-Gray")) krimbleSheet = krimbleRecolorSheet(krimbleSheet, 236, 33);
    // else if (theme == QStringLiteral("Krimble Dark Gray")) krimbleSheet = krimbleGraySheet(krimbleSheet);
    else if (theme == QStringLiteral("Dark Gray")) krimbleSheet = krimbleGraySheet(krimbleSheet);
    // Krimble 2026-12-01 (George, .85 c66ebcb: "6. There should be no trace of aqua!!!!!!! No buttons. No hilights. No Aqua!!!
    // Remove it!!"): the glossy aqua pictures for checked boxes, slider fills and progress fills (percentage sliders such as
    // Opacity and Quality) are no longer made or used. The sheet's own flat #0b87dd rules draw them, as on .86.
//     if (!krimbleSheet.isEmpty()) {
//         const QString aquaDir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
//         QDir().mkpath(aquaDir);
//         const QString aquaSquare = aquaDir + QStringLiteral("/krimble-aqua-square.png");
//         const QString aquaWide = aquaDir + QStringLiteral("/krimble-aqua-wide.png");
//         QImage square(48, 48, QImage::Format_ARGB32_Premultiplied);
//         square.fill(Qt::transparent);
//         { QPainter p(&square); krimblePaintAqua(p, QRectF(1, 1, 46, 46), 5); }
//         square.save(aquaSquare);
//         QImage wide(192, 24, QImage::Format_ARGB32_Premultiplied);
//         wide.fill(Qt::transparent);
//         { QPainter p(&wide); krimblePaintAqua(p, QRectF(0, 0, 192, 24), 3); }
//         wide.save(aquaWide);
//         krimbleSheet += QStringLiteral(
//             "\nQCheckBox::indicator:checked { background: none; border: none; border-image: url(%1) 0 0 0 0 stretch; }"
//             "\nQSlider::sub-page:horizontal { background: none; border: none; border-image: url(%2) 0 0 0 0 stretch; }"
//             "\nQProgressBar::chunk { background: none; border: none; border-image: url(%2) 0 0 0 0 stretch; }\n").arg(aquaSquare, aquaWide);
//     }
    if (!krimbleSheet.isEmpty()) {
        // const QColor panel = theme == QStringLiteral("Krimble Painted") ? QColor(0x35, 0x42, 0x65) : qApp->palette().color(QPalette::Window);
        const QColor panel = theme == QStringLiteral("Painted") ? QColor(0x35, 0x42, 0x65) : qApp->palette().color(QPalette::Window);
        // const QColor behind = panel.darker(200);
        // 2026-11-30 12:40 MST (.86, George's Cat Grey values from the regular Ps: "Large UI areas show as #535353"): in Cat Grey the
        // strip behind the document tabs is #535353, as in his screenshot; other themes as before
        const QColor behind = krimbleCharcoal ? QColor(0x53, 0x53, 0x53) : panel.darker(200);
        const QColor unselected = panel.darker(120);
        krimbleSheet += QStringLiteral("\nQMainWindow > QTabBar { background: %1; }\nQMainWindow > QTabBar::tab:!selected { background: %2; }\n")
                            .arg(behind.name(), unselected.name());
        // if (theme == QStringLiteral("Krimble Painted")) {
        if (theme == QStringLiteral("Painted")) {
            krimbleSheet += QStringLiteral("\nQMainWindow > QTabBar::tab:selected { background: %1; }\n").arg(panel.name());
            // Krimble 2026-11-30 05:46 MST (George, start-screen shot: "Arrows point to menu bar which has nothing to separate it
            // from the gradient below. It needs a shadow line in painted theme." "Both."): a dark shadow line under the menu bar,
            // Painted only (Cyber keeps its own menu bar, KrimbleCyberTheme.h). Black, as the other shadow edges in Painted
            // (tab right edges, menu separators). Set once with the sheet; no watcher, no event filter.
            krimbleSheet += QStringLiteral("\nQMenuBar { border-bottom: 1px solid #000000; }\n");
        }
        // if (theme == QStringLiteral("Krimble Light")) {
        if (theme == QStringLiteral("Light")) {
            krimbleSheet += QStringLiteral("\nQMainWindow > QTabBar::tab:!selected { background: %2; border: 2px solid %2; border-bottom: none; }\n"
                                           "QMainWindow > QTabBar::tab:selected { border-top: 2px solid #ffffff; border-left: 2px solid #ffffff; border-right: none; border-bottom: none; }\n"
                                           "QMainWindow > QTabBar::tab:previous-selected { border-left: 4px solid %1; }\n")
                                .arg(panel.darker(170).name(), panel.darker(130).name());
        }
        QString tabLine = QStringLiteral("#5d6a9c");
        int tabLineWidth = 1;
        // if (theme == QStringLiteral("Krimble Blue-Gray")) tabLine = krimbleRecolorSheet(tabLine, 236, 33);
        if (theme == QStringLiteral("Blue-Gray")) tabLine = krimbleRecolorSheet(tabLine, 236, 33);
        // else if (theme == QStringLiteral("Krimble Dark Gray")) tabLine = krimbleGraySheet(tabLine);
        else if (theme == QStringLiteral("Dark Gray")) tabLine = krimbleGraySheet(tabLine);
        // else if (theme == QStringLiteral("Krimble Painted")) tabLine = QStringLiteral("#8a9acd");
        else if (theme == QStringLiteral("Painted")) tabLine = QStringLiteral("#8a9acd");
        // else if (theme == QStringLiteral("Krimble Light")) { tabLine = QStringLiteral("#ffffff"); tabLineWidth = 2; }
        else if (theme == QStringLiteral("Light")) { tabLine = QStringLiteral("#ffffff"); tabLineWidth = 2; }
        krimbleSheet += QStringLiteral("\nQMainWindow > QTabBar::tab:!selected { border-bottom: %2px solid %1; }\nQMainWindow > QTabBar { border-bottom: %2px solid %1; }\n")
                            .arg(tabLine).arg(tabLineWidth);
        // 2026-12-01 (George: "There's a pixel out of place. The dark shadow pixel intrudes into the hilight below. It must die."):
        // the selected panel tab's black right edge (KrimbleVisualStyle.h, QTabBar::tab:selected) ran down through the tab
        // row's bottom unit, cutting the light line under the next tab. The selected panel tab now has no right edge; the
        // dark gap beside it marks its side, and the light line runs unbroken up to the tab
        krimbleSheet += QStringLiteral("\nQMainWindow > QTabBar::tab:selected { border-right: none; }\n");
        // 2026-12-04 9:05 PM MST (George, 1.0.87 list: "5. Selected image tab title looks weird. Very thick black shadow on right." "Fix it."):
        // the image tabs (the tab bar inside the image area) still had the selected tab's black right edge, which with the dark gap
        // beside it read as a thick black shadow. The selected image tab has no right edge either, like the panel tabs above
        krimbleSheet += QStringLiteral("\nQMdiArea > QTabBar::tab:selected { border-right: none; }\n");
        // 2026-11-30 10:15 MST (.86, George: "marked the top of the panel area for one long hilight if possible"):
        // dialog tabs (QTabWidget) get the same light line as the panel tabs (design rule 5): the top edge of the
        // panel area, one unbroken line under the whole tab row. The pane is pulled up 1 unit under the tabs, and the
        // selected tab's bottom edge is already the pane's color (KrimbleCommonStyle.h), so the line stays open only
        // where the selected tab merges into the panel. Never black, never on the unselected tabs themselves (RULE, Nov 29).
        // The unselected dialog tabs stop 1 unit short (margin), so the line shows under them instead of being covered.
        krimbleSheet += QStringLiteral("\nQTabWidget::pane { border-top: %2px solid %1; top: -%2px; }\nQTabWidget > QTabBar::tab:!selected { margin-bottom: %2px; }\n")
                            .arg(tabLine).arg(tabLineWidth);
    }
    if (krimbleCyber) {
        const int basePx = QFontInfo(qApp->font()).pixelSize();
        krimbleSheet += krimbleCyberStyleSheet(qRound(basePx * 0.66), qRound(basePx * 0.85));
    }
    // Krimble 2026-11-29 (George, build 84 list 7: "The orange K in the corner has to go." "I just want the big one in the
    // top corner gone"): Qt's corner icon in the menu bar for a full-size image window (class QMdi::ControlLabel) gets
    // no width, so it shows nothing. The K on the image tabs stays. Set once with the sheet; no watcher.
    // Krimble 2026-11-29 (George, Nov 29 2026: "We need dark modern, light modern, and charcoal. These need to be tweaked." "Both forks." "Yes"): the themes Dark Modern, Light Modern
    // and Charcoal, ported from fork-1.0.71: their own sheet after the common sheet, the Open Sans font, flat look, their own
    // image-area color, outlined pill buttons (KrimbleScrollBarStyle.h). Set once here; no watcher.
    {
        const bool krimbleModernLight = theme == QStringLiteral("Light Modern");
        const bool krimbleModern = theme == QStringLiteral("Dark Modern") || krimbleModernLight;
        // const bool krimbleCharcoal = theme == QStringLiteral("Charcoal");   (2026-12-01: set above, as Cat Grey or Charcoal)
        qApp->setProperty("krimbleModernTheme", krimbleModern || krimbleCharcoal);   // Charcoal uses Modern's pill buttons
        // 2026-11-30 1:05 PM MST (George: "I think the core is #2C2C2C and selection in toolbox is #A9A9A9. Icons are #DCDCDC." "Change dark modern to the new values if they're not already correct."): Dark Modern alone (not Light Modern, which shares the Modern code) gets his toolbox values
        qApp->setProperty("krimbleDarkModernTheme", krimbleModern && !krimbleModernLight);
        // qApp->setProperty("krimbleModernLightTheme", krimbleModernLight);
        // 2026-11-29 (ref 1000445754.jpg): Light Modern is medium gray, so buttons and the selected tool are drawn as in Dark Modern
        qApp->setProperty("krimbleModernLightTheme", false);
        qApp->setProperty("krimbleCharcoalTheme", krimbleCharcoal);
        if (!qApp->property("krimbleFontBefore").isValid()) qApp->setProperty("krimbleFontBefore", qApp->font());
        if (krimbleModern || krimbleCharcoal) {
            qApp->setProperty("krimbleFlatTheme", true);
            qApp->setProperty("krimbleNoRaisedButtons", true);
            qApp->setProperty("krimbleSelectionGradient", false);
            krimbleSheet += krimbleCommonStyleSheet();
            krimbleSheet += krimbleCharcoal ? krimbleCharcoalStyleSheet() : (krimbleModernLight ? krimbleModernLightStyleSheet() : krimbleModernStyleSheet());
            // const QColor area = krimbleCharcoal ? QColor(0x28, 0x28, 0x28) : (krimbleModernLight ? QColor(0x24, 0x24, 0x24) : QColor(0x1e, 0x1e, 0x1e));
            // 2026-11-30 1:05 PM MST (George: "I think the core is #2C2C2C and selection in toolbox is #A9A9A9. Icons are #DCDCDC." "Change dark modern to the new values if they're not already correct.") Dark Modern image area #222222 from his screenshot
            const QColor area = krimbleCharcoal ? QColor(0x28, 0x28, 0x28) : (krimbleModernLight ? QColor(0x24, 0x24, 0x24) : QColor(0x22, 0x22, 0x22));
            krimbleSheet += QStringLiteral("\nQMdiArea { background: %1; }\nKisWelcomePageWidget { background: %1; }\n").arg(area.name());
            Q_FOREACH (QWidget *w, QApplication::allWidgets()) {
                if (QMdiArea *mdi = qobject_cast<QMdiArea *>(w)) mdi->setBackground(area);
            }
            QString family;
            QStringList candidates;
            Q_FOREACH (const QString &dir, KoResourcePaths::assetDirs("data")) candidates << dir + QStringLiteral("/fonts/OpenSans-Regular.ttf");
            candidates << QStringLiteral("assets:/krita/fonts/OpenSans-Regular.ttf");
            Q_FOREACH (const QString &path, candidates) {
                if (!QFile::exists(path)) continue;
                const int id = QFontDatabase::addApplicationFont(path);
                if (id >= 0) { family = QFontDatabase::applicationFontFamilies(id).value(0); break; }
            }
            if (!family.isEmpty()) {
                QFont f = qApp->property("krimbleFontBefore").value<QFont>();
                f.setFamily(family);
                qApp->setFont(f);
            }
        } else if (krimbleBW) {
            // 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): flat look, no raised buttons, the ChicagoFLF font for
            // the whole interface, and the image area a 50% black-and-white dither (as .86)
            qApp->setProperty("krimbleFlatTheme", true);
            qApp->setProperty("krimbleNoRaisedButtons", true);
            qApp->setProperty("krimbleSelectionGradient", false);
            Q_FOREACH (QWidget *w, QApplication::allWidgets()) {
                if (QMdiArea *mdi = qobject_cast<QMdiArea *>(w)) {
                    QImage dot(2, 2, QImage::Format_RGB32);
                    dot.setPixel(0, 0, 0xff000000); dot.setPixel(1, 1, 0xff000000);
                    dot.setPixel(1, 0, 0xffffffff); dot.setPixel(0, 1, 0xffffffff);
                    QPixmap pattern = QPixmap::fromImage(dot);
                    pattern.setDevicePixelRatio(mdi->devicePixelRatioF());
                    mdi->setBackground(QBrush(pattern));
                }
            }
            QString family;
            QStringList candidates;
            Q_FOREACH (const QString &dir, KoResourcePaths::assetDirs("data")) candidates << dir + QStringLiteral("/fonts/ChicagoFLF.ttf");
            candidates << QStringLiteral("assets:/krita/fonts/ChicagoFLF.ttf");
            Q_FOREACH (const QString &path, candidates) {
                if (!QFile::exists(path)) continue;
                const int id = QFontDatabase::addApplicationFont(path);
                if (id >= 0) { family = QFontDatabase::applicationFontFamilies(id).value(0); break; }
            }
            if (!family.isEmpty()) {
                QFont f = qApp->property("krimbleFontBefore").value<QFont>();
                f.setFamily(family);
                qApp->setFont(f);
            }
        } else if (krimbleBrim) {
            // 2026-12-04 (.85, from .86; George, Dec 1: "I'd also like to try the Brimstone theme concept again. The grey shaded buttons in toolbox would be ideal for that." Dec 4: "Go. Do it all."): flat look, the toolbox drawn raised by KoToolBoxButton,
            // a cream image area and the bundled Arimo Bold for the whole interface (as .86)
            qApp->setProperty("krimbleFlatTheme", true);
            qApp->setProperty("krimbleNoRaisedButtons", true);
            qApp->setProperty("krimbleSelectionGradient", false);
            Q_FOREACH (QWidget *w, QApplication::allWidgets()) {
                if (QMdiArea *mdi = qobject_cast<QMdiArea *>(w)) mdi->setBackground(QColor(0xff, 0xfb, 0xf0));
            }
            QString family;
            QStringList candidates;
            Q_FOREACH (const QString &dir, KoResourcePaths::assetDirs("data")) candidates << dir + QStringLiteral("/fonts/Arimo-Bold.ttf");
            candidates << QStringLiteral("assets:/krita/fonts/Arimo-Bold.ttf");
            Q_FOREACH (const QString &path, candidates) {
                if (!QFile::exists(path)) continue;
                const int id = QFontDatabase::addApplicationFont(path);
                if (id >= 0) { family = QFontDatabase::applicationFontFamilies(id).value(0); break; }
            }
            if (!family.isEmpty()) {
                QFont f = qApp->property("krimbleFontBefore").value<QFont>();
                f.setFamily(family);
                f.setBold(true);
                qApp->setFont(f);
            }
        } else {
            qApp->setFont(qApp->property("krimbleFontBefore").value<QFont>());
        }
    }
    krimbleSheet += QStringLiteral("\nQMdi--ControlLabel { max-width: 0px; min-width: 0px; }\n");
    // 2026-12-04 9:05 PM MST (George, 1.0.87 list: "2. Orange K icon on top of File menu title." "Good fix."): the K is painted at the
    // menu bar's far left (KrimbleBevelsAndTabs.inc). The menu bar watcher that pushed "File" past it was removed in build 84, so "File"
    // sat under the K. Now a fixed left padding in the sheet, no watcher: the K's size (as painted, the font's height, at least 14)
    // plus 2 before it and the same 70 real pixel gap the watcher used, less the 9 of the item's own left padding (KrimbleCommonStyle.h).
    // Only where the K is painted: not Cyber (its own menu bar), Black and White, or the flat themes.
    if (!krimbleCyber && !krimbleBW && !qApp->property("krimbleFlatTheme").toBool()) {
        const int krimbleKSize = qMax(14, QFontMetrics(qApp->font("QMenuBar")).height());
        const int krimbleKPad = qMax(0, 2 + krimbleKSize + qRound(70.0 / qMax<qreal>(1.0, qApp->devicePixelRatio())) - 9);
        krimbleSheet += QStringLiteral("\nQMenuBar { padding-left: %1px; }\n").arg(krimbleKPad);
    }
    qApp->setStyleSheet(krimbleSheet);
#endif
    KisConfigNotifier::instance()->notifyColorThemeChanged(filename);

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
            this, SLOT(slotChangePalette()));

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
    action = new QAction("System", d->themeMenuActionGroup);
    action->setCheckable(true);
    actionMap.insert("System", action);
#endif

    QStringList actionMapKeys = actionMap.keys();
    actionMapKeys.sort();

    // const QString requestedThemeName = d->currentThemeName.isEmpty() ? QStringLiteral("Krimble Blue-Gray")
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
    const uchar bits1[] = { 0xff, 0xff, 0xff, 0x2c, 0x16, 0x0b };
    const uchar bits2[] = { 0x68, 0x34, 0x1a, 0xff, 0xff, 0xff };
    const QSize bitsSize(24, 2);
    const QBitmap b1    = QBitmap::fromData(bitsSize, bits1);
    const QBitmap b2    = QBitmap::fromData(bitsSize, bits2);

    QPixmap pixmap(23, 16);
    pixmap.fill(Qt::black);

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

}
