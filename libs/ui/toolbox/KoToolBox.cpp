/*
 * SPDX-FileCopyrightText: 2005-2009 Thomas Zander <zander@kde.org>
 * SPDX-FileCopyrightText: 2009 Peter Simonsson <peter.simonsson@gmail.com>
 * SPDX-FileCopyrightText: 2010 Cyrille Berger <cberger@cberger.net>
 * SPDX-FileCopyrightText: 2022 Alvin Wong <alvin@alvinhc.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "KoToolBox_p.h"
#include "KoToolBoxLayout_p.h"
#include "KoToolBoxButton_p.h"
#include "KrimbleToolboxIcons.h"
#include "KrimbleToolFlyout.h"
#ifdef Q_OS_ANDROID
#include "KrimbleBrushResizeOverlay.h"
#include <brushengine/kis_paintop_preset.h>
#include <kis_canvas2.h>
#include <kis_canvas_resource_provider.h>
#include <kis_coordinates_converter.h>
#include <kis_image_config.h>
#endif
#include "kis_assert.h"

#include <QButtonGroup>
#include <QToolButton>
#include <QStyleOption>
#include <QActionGroup>
#include <QPainter>
#include <QHash>
#include <QApplication>
#include <QStyle>
#include <QTimer>
#include <QMenu>
#include <QAction>
#include <QScreen>
#include <QDynamicPropertyChangeEvent>
#include <QPointer>
#include <kis_icon_utils.h>

#include <klocalizedstring.h>
#include <WidgetsDebug.h>
#include <kconfiggroup.h>
#include <ksharedconfig.h>
#include <KisPortingUtils.h>

#include <kactioncollection.h>
#include <KisViewManager.h>
#include <kis_paintop_box.h>
#include <KoCanvasController.h>
#include <KoShapeLayer.h>

#define BUTTON_MARGIN 10

// Krimble 2026-11-30 12:25 MST (.86, George: "Note the enlarged lighter rounded box selection in the toolbox in the new Ps UI while
// the old one was smaller and darker." "But I think we have a smaller than needed selection box for modern currently."): in Dark and
// Light Modern each tool cell is 2.1 times the symbol, so the selected tile (KoToolBoxButton.cpp) can be 1.75 times the symbol, as in
// George's screenshot of the new toolbox (cell 36, tile 30, symbol 17 pixels). Every other theme keeps BUTTON_MARGIN.
static int krimbleButtonMargin(int iconSize)
{
    const bool spectrum = qApp->property("krimbleModernTheme").toBool() && !qApp->property("krimbleCharcoalTheme").toBool();
    return spectrum ? qRound(iconSize * 1.1) : BUTTON_MARGIN;
}

static int buttonSize(int screen)
{
    KIS_SAFE_ASSERT_RECOVER_RETURN_VALUE(screen < QGuiApplication::screens().size() && screen >= 0, 16);

#ifdef Q_OS_ANDROID
    Q_UNUSED(screen);
    return 16;
#else
    QRect rc = QGuiApplication::screens().at(screen)->availableGeometry();
    if (rc.width() <= 1024) {
        return 12;
    }
    else if (rc.width() <= 1377) {
        return 14;
    }
    else  if (rc.width() <= 1920 ) {
        return 16;
    }
    else {
        return 22;
    }
#endif
}

static const QList<QStringList> &krimbleToolGroupIds()
{
    static const QList<QStringList> groups = {
        { QStringLiteral("KisToolSelectRectangular"), QStringLiteral("KisToolSelectElliptical"), QStringLiteral("KisToolSelectHexagon") },
                                                 // Marquee
        { QStringLiteral("KisToolSelectOutline"), QStringLiteral("KisToolSelectPolygonal"), QStringLiteral("KisToolSelectMagnetic"), QStringLiteral("KisToolSelectPath") },   // Lasso
        { QStringLiteral("KisToolSelectContiguous"), QStringLiteral("KisToolSelectSimilar") },                                              // Wand
        { QStringLiteral("KritaShape/KisToolRectangle"), QStringLiteral("KritaShape/KisToolEllipse"), QStringLiteral("KritaShape/KisToolPolygonStar"), QStringLiteral("KritaShape/KisToolLine") },
        { QStringLiteral("KritaFill/KisToolGradient"), QStringLiteral("KritaFill/KisToolFill"), QStringLiteral("KisToolEncloseAndFill") },                  // Fill
        { QStringLiteral("KisToolPath"), QStringLiteral("KisToolPolyline"), QStringLiteral("KisToolPolygon"), QStringLiteral("KisToolPencil") },           // Pen
        { QStringLiteral("KisToolTransform"), QStringLiteral("KisToolFreeRotate") },                                                                         // Transform
        { QStringLiteral("KritaShape/KisToolSmudge"), QStringLiteral("KritaShape/KisToolSoften"), QStringLiteral("KritaShape/KisToolSharpen") },                // Smudge (Blur and Sharpen in its flyout)
        { QStringLiteral("KritaSelected/KisToolColorSampler"), QStringLiteral("KritaShape/KisToolMeasure"), QStringLiteral("ToolReferenceImages"), QStringLiteral("KisAssistantTool") },   // Sampler
        { QStringLiteral("KrimbleTextTool"), QStringLiteral("SvgTextTool") },                                                                                // Type
        // { QStringLiteral("PanTool"), QStringLiteral("ZoomTool") },                                                                                           // Navigation (722nd: each has its own button)
    };
    return groups;
}

static int krimbleGroupIndexOf(const QString &toolId)
{
    const QList<QStringList> &groups = krimbleToolGroupIds();
    for (int i = 0; i < groups.size(); ++i) {
        if (groups.at(i).contains(toolId)) return i;
    }
    return -1;
}

// the same ordering number that addButton() gives a tool (the old group of its section, then its priority)
static int krimbleRankedPriority(KoToolAction *toolAction)
{
    const QString section = toolAction->section();
    QString sectionToBeAddedTo;
    if (section.contains(qApp->applicationName())) sectionToBeAddedTo = "main";
    else if (section.contains("main")) sectionToBeAddedTo = "main";
    else if (section.contains("dynamic")) sectionToBeAddedTo = "dynamic";
    else sectionToBeAddedTo = section;
    int groupRank = 12;
    if (sectionToBeAddedTo == QLatin1String("main")) groupRank = 0;
    else if (sectionToBeAddedTo == QLatin1String("dynamic")) groupRank = 1;
    else if (!sectionToBeAddedTo.isEmpty() && sectionToBeAddedTo.at(0).isDigit()) groupRank = 2 + sectionToBeAddedTo.at(0).digitValue();
    return groupRank * 1000000 + toolAction->toolBoxPriority();
}

class KoToolBox::Private
{
public:
    void addSection(Section *section, const QString &name);

    QList<QToolButton*> buttons;
    KoToolBoxButton *selectedButton {nullptr};
    QHash<QString, KoToolBoxButton*> buttonsByToolId;
    QMap<QString, Section*> sections;
    KoToolBoxLayout *layout {0};
    QButtonGroup *buttonGroup {0};
    QHash<QToolButton*, QString> visibilityCodes;
    struct KrimbleGroup {
        QList<KoToolBoxButton*> buttons;
        KoToolBoxButton *shown {nullptr};   // the one button of the group that is visible
    };
    QList<KrimbleGroup> groups;
    bool floating {false};
    int iconSize {0};
    int appliedCellSize {0};
    QMap<QAction*,int> contextIconSizes;
    QAction *defaultIconSizeAction {0};
#ifdef Q_OS_ANDROID
    QPointer<KisViewManager> viewManager;
#endif
};

void KoToolBox::Private::addSection(Section *section, const QString &name)
{
    section->setName(name);
    layout->addSection(section);
    sections.insert(name, section);
}

KoToolBox::KoToolBox()
    : d(new Private)
{
    d->layout = new KoToolBoxLayout(this);
    // add defaults
    d->addSection(new Section(this), "main");
    d->addSection(new Section(this), "dynamic");

    d->buttonGroup = new QButtonGroup(this);
    qApp->installEventFilter(this);   // the Transform mode in use (the qApp property krimbleTransformMode, set by the Transform Tool Options)

    // Get screen the widget exists in, but fall back to primary screen if invalid.
    const int widgetsScreen = KisPortingUtils::getScreenNumberForWidget(QApplication::activeWindow());
    const int primaryScreen = 0; //In QT, primary screen should always be the first index of QGuiApplication::screens()
    const int screen = (widgetsScreen >= 0 && widgetsScreen < QGuiApplication::screens().size()) ? widgetsScreen : primaryScreen;
    const int toolbuttonSize = buttonSize(screen);
    KConfigGroup cfg =  KSharedConfig::openConfig()->group("KoToolBox");
    d->iconSize = cfg.readEntry("iconSize", toolbuttonSize);

    Q_FOREACH (KoToolAction *toolAction, KoToolManager::instance()->toolActionList()) {
        addButton(toolAction);
    }

    applyIconSize();

    // Update visibility of buttons
    setButtonsVisible(QList<QString>());   // (it ends with krimbleApplyGroups(): the tool groups)

    setCompact(cfg.readEntry<bool>("compact", false));

    connect(KoToolManager::instance(), SIGNAL(changedTool(KoCanvasController*)),
            this, SLOT(setActiveTool(KoCanvasController*)));
    connect(KoToolManager::instance(), SIGNAL(currentLayerChanged(const KoCanvasController*,const KoShapeLayer*)),
            this, SLOT(setCurrentLayer(const KoCanvasController*,const KoShapeLayer*)));
    connect(KoToolManager::instance(), SIGNAL(toolCodesSelected(QList<QString>)), this, SLOT(setButtonsVisible(QList<QString>)));
    connect(KoToolManager::instance(),
            SIGNAL(addedTool(KoToolAction*,KoCanvasController*)),
            this, SLOT(toolAdded(KoToolAction*,KoCanvasController*)));

}

KoToolBox::~KoToolBox()
{
    delete d;
}

void KoToolBox::applyIconSize()
{
    Q_FOREACH (QToolButton *button, d->buttons) {
        button->setIconSize(QSize(d->iconSize, d->iconSize));
    }

    const int previousCellSize = d->appliedCellSize;
    d->appliedCellSize = d->iconSize + krimbleButtonMargin(d->iconSize);
    Q_FOREACH (Section *section, d->sections.values()) {
        section->setButtonSize(QSize(d->appliedCellSize, d->appliedCellSize));
    }
    d->layout->invalidate();
    updateGeometry();
    if (previousCellSize != d->appliedCellSize) Q_EMIT cellSizeChanged();
}


void KoToolBox::setViewManager(KisViewManager *viewManager)
{
#ifdef Q_OS_ANDROID
    d->viewManager = viewManager;
#endif
    KisKActionCollection *actionCollection = viewManager->actionCollection();
    Q_FOREACH(KoToolAction *toolAction, KoToolManager::instance()->toolActionList()) {
        QAction *toolQAction = actionCollection->action(toolAction->id());
        auto button = d->buttonsByToolId.find(toolAction->id());
        if (button == d->buttonsByToolId.end()) {
            qWarning() << "Toolbox is missing button for tool" << toolAction->id();
            continue;
        }
        (*button)->attachAction(toolQAction);
    }
}

void KoToolBox::addButton(KoToolAction *toolAction)
{
    if (toolAction->id() == QLatin1String("PathTool")) {
        return;
    }
    if (toolAction->id() == QLatin1String("KisToolFreeRotate")) {
        return;
    }

#ifdef Q_OS_ANDROID
    {
        static const QStringList krimbleHiddenOnMobile = {
            QStringLiteral("KritaShape/KisToolLazyBrush"),   // Colorize Mask Editing Tool
            QStringLiteral("KisToolEncloseAndFill"),         // Enclose and Fill Tool
        };
        if (krimbleHiddenOnMobile.contains(toolAction->id())) {
            return;
        }
    }
#endif

    KoToolBoxButton *button = new KoToolBoxButton(toolAction, this);

    d->buttons << button;

    QString sectionToBeAddedTo;
    const QString section = toolAction->section();
    if (section.contains(qApp->applicationName())) {
        sectionToBeAddedTo = "main";
    } else if (section.contains("main")) {
        sectionToBeAddedTo = "main";
    }  else if (section.contains("dynamic")) {
        sectionToBeAddedTo = "dynamic";
    } else {
        sectionToBeAddedTo = section;
    }

    int groupRank = 12;
    if (sectionToBeAddedTo == QLatin1String("main")) {
        groupRank = 0;
    } else if (sectionToBeAddedTo == QLatin1String("dynamic")) {
        groupRank = 1;
    } else if (!sectionToBeAddedTo.isEmpty() && sectionToBeAddedTo.at(0).isDigit()) {
        groupRank = 2 + sectionToBeAddedTo.at(0).digitValue();
    }
    // (old: the tool went into its own section)
    // Section *sectionWidget = d->sections.value(sectionToBeAddedTo);
    // if (sectionWidget == 0) { sectionWidget = new Section(this); d->addSection(sectionWidget, sectionToBeAddedTo); }
    // sectionWidget->addButton(button, toolAction->toolBoxPriority());
    Section *sectionWidget = d->sections.value(QStringLiteral("main"));
    if (sectionWidget == 0) {
        sectionWidget = new Section(this);
        d->addSection(sectionWidget, QStringLiteral("main"));
    }
    int krimblePriority = groupRank * 1000000 + toolAction->toolBoxPriority();
    const int krimbleGroup = krimbleGroupIndexOf(toolAction->id());
    if (krimbleGroup >= 0) {
        const QString leaderId = krimbleToolGroupIds().at(krimbleGroup).first();
        Q_FOREACH (KoToolAction *other, KoToolManager::instance()->toolActionList()) {
            if (other->id() == leaderId) { krimblePriority = krimbleRankedPriority(other); break; }
        }
    }
    sectionWidget->addButton(button, krimblePriority);

    d->buttonGroup->addButton(button);
    d->buttonsByToolId.insert(toolAction->id(), button);
    if (krimbleGroup >= 0) {
        while (d->groups.size() <= krimbleGroup) d->groups.append(Private::KrimbleGroup());
        d->groups[krimbleGroup].buttons << button;
        button->krimbleSetLongPress(true);
        connect(button, &KoToolBoxButton::krimbleLongPressed, this, [this, krimbleGroup]() { krimbleShowFlyout(krimbleGroup); });
    }

#ifdef Q_OS_ANDROID
    if (toolAction->id() == QLatin1String("KritaShape/KisToolBrush")) {
        button->krimbleSetLongPress(true);
        connect(button, &KoToolBoxButton::krimbleLongPressed, this, [this, button]() {
            if (!d->viewManager || !d->viewManager->image()) return;
            const QPointer<KisPaintopBox> paintOpBox = d->viewManager->paintOpBox();
            if (!paintOpBox) return;
            auto *flyout = new KrimbleToolFlyout({}, nullptr, this);
            const QPointer<KisViewManager> view = d->viewManager;
            flyout->addRow(KisIconUtils::loadIcon("view-refresh"), i18n("Reset Brush"), button->iconSize(),
                           button->height(), false, [paintOpBox, button]() {
                button->click();
                if (paintOpBox) paintOpBox->resetBrushToDefault();
            });
            flyout->addRow(button->icon(), i18n("Pinch to Resize Brush"), button->iconSize(), button->height(),
                           false, [button, view]() {
                button->click();
                if (!view) return;
                KisCanvas2 *canvas = view->canvasBase();
                KisCanvasResourceProvider *resources = view->canvasResourceProvider();
                QWidget *canvasWidget = canvas ? canvas->canvasWidget() : nullptr;
                if (!canvasWidget || !canvas->coordinatesConverter() || !resources
                    || !resources->currentPreset() || resources->size() <= 0.0) return;
                const auto preset = resources->currentPreset();
                const QTransform imageTransform = canvas->coordinatesConverter()->imageToWidgetTransform();
                const qreal screenScale = QLineF(imageTransform.map(QPointF()), imageTransform.map(QPointF(1, 0))).length();
                const QPointer<KisCanvasResourceProvider> provider(resources);
                const auto stillCurrent = [provider, preset]() {
                    return provider && provider->currentPreset() == preset;
                };
                auto *overlay = new KrimbleBrushResizeOverlay(
                    canvasWidget, resources->size(), KisImageConfig(true).maxBrushSize(), screenScale,
                    stillCurrent, [provider, stillCurrent](qreal size) {
                        if (stillCurrent()) provider->setSize(size);
                    });
                overlay->show();
                overlay->raise();
                overlay->setFocus(Qt::OtherFocusReason);
            });
            flyout->showBeside(button);
        });
    }
#endif

    d->visibilityCodes.insert(button, toolAction->visibilityCode());
}

void KoToolBox::addActionButton(QToolButton *button, int priority)
{
    d->buttons << button;
    Section *sectionWidget = d->sections.value(QStringLiteral("main"));
    if (sectionWidget == 0) {
        sectionWidget = new Section(this);
        d->addSection(sectionWidget, QStringLiteral("main"));
    }
    sectionWidget->addButton(button, priority);
    button->setIconSize(QSize(d->iconSize, d->iconSize));
    // sectionWidget->setButtonSize(QSize(d->iconSize + BUTTON_MARGIN, d->iconSize + BUTTON_MARGIN));
    sectionWidget->setButtonSize(QSize(d->iconSize + krimbleButtonMargin(d->iconSize), d->iconSize + krimbleButtonMargin(d->iconSize)));   // 2026-11-30: Modern cells
}

void KoToolBox::setActiveTool(KoCanvasController *canvas)
{
    Q_UNUSED(canvas);

    QString id = KoToolManager::instance()->activeToolId();
    if (id == QLatin1String("KisToolFreeRotate")) id = QStringLiteral("KisToolTransform");   // Rotate is a Transform mode: it has no button of its own
    KoToolBoxButton *button = d->buttonsByToolId.value(id);
    if (button) {
        for (int g = 0; g < d->groups.size(); ++g) {
            Private::KrimbleGroup &group = d->groups[g];
            if (group.buttons.contains(button) && group.shown != button) {
                group.shown = button;
                button->setVisible(true);
                krimbleApplyGroups();
                layout()->invalidate();
                update();
            }
        }
        button->setChecked(true);
        button->setHighlightColor();
        if (d->selectedButton) {
            d->selectedButton->setHighlightColor();
        }
        d->selectedButton = button;
    }
    else {
        warnWidgets << "KoToolBox::setActiveTool(" << id << "): no such button found";
    }
}

void KoToolBox::setButtonsVisible(const QList<QString> &codes)
{
    Q_FOREACH (QToolButton *button, d->visibilityCodes.keys()) {
        QString code = d->visibilityCodes.value(button);

        if (code.startsWith(QLatin1String("flake/"))) {
            continue;
        }

        if (code.endsWith( QLatin1String( "/always"))) {
            button->setVisible(true);
            button->setEnabled(true);
        }
        else if (code.isEmpty()) {
            button->setVisible(true);
            button->setEnabled( codes.count() != 0 );
        }
        else {
            button->setVisible( codes.contains(code) );
        }
    }
    krimbleApplyGroups();
    layout()->invalidate();
    update();
}

void KoToolBox::krimbleApplyGroups()
{
    for (int g = 0; g < d->groups.size(); ++g) {
        Private::KrimbleGroup &group = d->groups[g];
        if (group.buttons.isEmpty()) continue;
        if (!group.shown) {
            const QString leaderId = krimbleToolGroupIds().at(g).first();
            group.shown = group.buttons.first();
            Q_FOREACH (KoToolBoxButton *b, group.buttons) {
                if (b->krimbleToolAction()->id() == leaderId) { group.shown = b; break; }
            }
        }
        Q_FOREACH (KoToolBoxButton *b, group.buttons) {
            if (b != group.shown) b->setVisible(false);
        }
    }
}

// The Transform modes, each a tool of its own for the user (George, 2026-11-22: "each mode is a different tool, just like how warp is a different tool"):
// key (the Transform Tool Options understand it), name, picture. Scale is uniform; Stretch is the non-uniform scale.
struct KrimbleTransformMode { const char *key; const char *name; const char *icon; };
static const QList<KrimbleTransformMode> &krimbleTransformModes()
{
    static const QList<KrimbleTransformMode> modes = {
        { "scale", "Scale", "krimble-transform-scale" },
        { "stretch", "Stretch", "krimble-transform-stretch" },
        { "rotate", "Rotate", "krimble-free-rotate" },
        { "shear", "Shear", "krimble-transform-shear" },
        { "perspective", "Perspective", "transform_icons_perspective" },
        { "warp", "Warp", "transform_icons_warp" },
        { "cage", "Cage", "transform_icons_cage" },
        { "liquify", "Liquify", "transform_icons_liquify_main" },
        { "mesh", "Mesh", "transform_icons_mesh" },
    };
    return modes;
}

bool KoToolBox::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == qApp && event->type() == QEvent::DynamicPropertyChange
            && static_cast<QDynamicPropertyChangeEvent*>(event)->propertyName() == "krimbleTransformMode") {
        if (KoToolBoxButton *transform = d->buttonsByToolId.value(QStringLiteral("KisToolTransform"))) {
            const QString key = qApp->property("krimbleTransformMode").toString();
            QString icon;   // Scale (and anything unknown): the Transform tool's own picture
            Q_FOREACH (const KrimbleTransformMode &mode, krimbleTransformModes()) {
                if (key == QLatin1String(mode.key) && key != QLatin1String("scale")) icon = QLatin1String(mode.icon);
            }
            transform->krimbleSetIconOverride(icon);
        }
    }
    return QWidget::eventFilter(watched, event);
}

void KoToolBox::krimbleShowFlyout(int groupIndex)
{
    if (groupIndex < 0 || groupIndex >= d->groups.size()) return;
    Private::KrimbleGroup &group = d->groups[groupIndex];
    if (!group.shown) return;
    // the Transform button: its flyout offers the Transform modes, not other tools
    // (George: "The transform tool in the toolbox should only lead to versions of the transform tool")
    if (krimbleToolGroupIds().at(groupIndex).first() == QLatin1String("KisToolTransform")) {
        const QString activeId = KoToolManager::instance()->activeToolId();
        QString current = qApp->property("krimbleTransformMode").toString();
        if (current.isEmpty()) current = QStringLiteral("scale");
        const bool transformActive = (activeId == QLatin1String("KisToolTransform") || activeId == QLatin1String("KisToolFreeRotate"));
        KrimbleToolFlyout *flyout = new KrimbleToolFlyout(QList<KoToolBoxButton*>(), nullptr, this);
        Q_FOREACH (const KrimbleTransformMode &mode, krimbleTransformModes()) {
            const QString key = QLatin1String(mode.key);
            flyout->addRow(KisIconUtils::loadIcon(QLatin1String(mode.icon)), i18n(mode.name), group.shown->iconSize(), group.shown->height(),
                           transformActive && key == current, [key]() {
                // the Transform Tool Options take the request (now, or when they are shown after the tool changes)
                qApp->setProperty("krimbleTransformModeRequest", key);
                KoToolManager::instance()->switchToolRequested(key == QLatin1String("rotate") ? QStringLiteral("KisToolFreeRotate") : QStringLiteral("KisToolTransform"));
            });
        }
        flyout->showBeside(group.shown);
        return;
    }
    // the tools in the order of the group list
    QList<KoToolBoxButton*> ordered;
    Q_FOREACH (const QString &id, krimbleToolGroupIds().at(groupIndex)) {
        Q_FOREACH (KoToolBoxButton *b, group.buttons) {
            if (b->krimbleToolAction()->id() == id) ordered << b;
        }
    }
    KrimbleToolFlyout *flyout = new KrimbleToolFlyout(ordered, group.shown, this);
    flyout->showBeside(group.shown);
}

void KoToolBox::setCurrentLayer(const KoCanvasController *canvas, const KoShapeLayer *layer)
{
    Q_UNUSED(canvas);
    const bool enabled = layer == 0 || (layer->isShapeEditable() && layer->isVisible());
    foreach (QToolButton *button, d->visibilityCodes.keys()) {
        if (d->visibilityCodes[button].endsWith( QLatin1String( "/always") ) ) {
            continue;
        }
        button->setEnabled(enabled);
    }
}

void KoToolBox::paintEvent(QPaintEvent *)
{
    QPainter painter(this);

    const QList<Section*> sections = d->sections.values();
    int halfSpacing = layout()->spacing();
    if (halfSpacing > 0) {
        halfSpacing /= 2;
    }
    for(auto iterator = sections.begin(); iterator != sections.end(); ++iterator) {
        Section *section = *iterator;
        if (section->separators() == Section::SeparatorNone) {
            continue;
        }

        QStyleOption styleoption;
        styleoption.palette = palette();

        if (section->separators() & Section::SeparatorTop) {
            int y = section->y() - halfSpacing;
            styleoption.state = QStyle::State_None;
            styleoption.rect = QRect(section->x(), y-1, section->width(), 2);

            style()->drawPrimitive(QStyle::PE_IndicatorToolBarSeparator, &styleoption, &painter);
        }

        if (section->separators() & Section::SeparatorLeft && section->isLeftToRight()) {
            int x = section->x() - halfSpacing;
            styleoption.state = QStyle::State_Horizontal;
            styleoption.rect = QRect(x-1, section->y(), 2, section->height());

            style()->drawPrimitive(QStyle::PE_IndicatorToolBarSeparator, &styleoption, &painter);
        } else if (section->separators() & Section::SeparatorLeft && section->isRightToLeft()) {
            int x = section->x() + section->width() + halfSpacing;
            styleoption.state = QStyle::State_Horizontal;
            styleoption.rect = QRect(x-1, section->y(), 2, section->height());

            style()->drawPrimitive(QStyle::PE_IndicatorToolBarSeparator, &styleoption, &painter);
        }
    }

    painter.end();
}

void KoToolBox::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::StyleChange || event->type() == QEvent::PaletteChange) {
        // The theme manager publishes its toolbox flags after applying the palette.
        // Refresh geometry after the switch settles, and only if the cell size changed.
        QTimer::singleShot(0, this, [this]() {
            const int wanted = d->iconSize + krimbleButtonMargin(d->iconSize);
            if (d->appliedCellSize != wanted) applyIconSize();
            const bool venus = qApp->property("krimbleVenusTheme").toBool();
            if (property("krimbleLastVenusTheme").toBool() != venus) {
                setProperty("krimbleLastVenusTheme", venus);
                d->layout->invalidate();
                updateGeometry();
            }
            Q_FOREACH (QToolButton *button, d->buttons) button->update();
        });
    }
    if (event->type() == QEvent::PaletteChange) {
        Q_FOREACH (QToolButton *button, d->buttons) {
            KoToolBoxButton* toolBoxButton = qobject_cast<KoToolBoxButton*>(button);
            if (toolBoxButton) {
                toolBoxButton->setHighlightColor();
            }
        }
    }
}

void KoToolBox::setOrientation(Qt::Orientation orientation)
{
    d->layout->setOrientation(orientation);
    QTimer::singleShot(0, this, SLOT(update()));
    Q_FOREACH (Section* section, d->sections) {
        section->setOrientation(orientation);
    }
}

void KoToolBox::setCompact(bool state)
{
    d->layout->setCompact(state);
}

bool KoToolBox::isCompact()
{
    return d->layout->isCompact();
}

void KoToolBox::setFloating(bool v)
{
    d->floating = v;
}

bool KoToolBox::isFloating() const
{
    return d->floating;
}

void KoToolBox::toolAdded(KoToolAction *toolAction, KoCanvasController *canvas)
{
    Q_UNUSED(canvas);
    addButton(toolAction);
    setButtonsVisible(QList<QString>());

}

void KoToolBox::slotContextIconSize()
{
    QAction* action = qobject_cast<QAction*>(sender());
    if (action) {
        int iconSize = -1;
        if (action == d->defaultIconSizeAction) {
            iconSize = buttonSize(KisPortingUtils::getScreenNumberForWidget(QApplication::activeWindow()));
            QAction *action = d->contextIconSizes.key(iconSize);
            if (action) {
                action->setChecked(true);
            }
        } else if (d->contextIconSizes.contains(action)) {
            iconSize = d->contextIconSizes.value(action);
        }
        KIS_SAFE_ASSERT_RECOVER(iconSize >= 0) { iconSize = 16; }

        KConfigGroup cfg =  KSharedConfig::openConfig()->group("KoToolBox");
        cfg.writeEntry("iconSize", iconSize);
        d->iconSize = iconSize;

        applyIconSize();
    }
}

void KoToolBox::setupIconSizeMenu(QMenu *menu)
{
    if (d->contextIconSizes.isEmpty()) {
        // 2026-11-30 12:55 MST (George: "Default should say Default layout.")
        // d->defaultIconSizeAction = menu->addAction(i18nc("@item:inmenu Icon size", "Default"),
        d->defaultIconSizeAction = menu->addAction(i18nc("@item:inmenu Icon size", "Default layout"),
                                                   this, SLOT(slotContextIconSize()));

        QActionGroup *sizeGroup = new QActionGroup(menu);
        QList<int> sizes;
        sizes << 12 << 14 << 16 << 18 << 20 << 22 << 32 << 48 << 64; //<< 96 << 128 << 192 << 256;
        Q_FOREACH (int i, sizes) {
            QAction *action = menu->addAction(i18n("%1x%2", i, i), this, SLOT(slotContextIconSize()));
            d->contextIconSizes.insert(action, i);
            action->setActionGroup(sizeGroup);
            action->setCheckable(true);
            if (d->iconSize == i) {
                action->setChecked(true);
            }
        }
    }
}

void KoToolBox::setupButtonStyleMenu(QMenu *menu)
{
    QActionGroup *styleGroup = new QActionGroup(menu);
    // 2026-11-30 12:55 MST (George: "Flat should say flat buttons. Raised should say raised buttons.")
    // QAction *flatAction = menu->addAction(i18n("Flat"));
    // QAction *raisedAction = menu->addAction(i18n("Raised"));
    QAction *flatAction = menu->addAction(i18n("Flat buttons"));
    QAction *raisedAction = menu->addAction(i18n("Raised buttons"));
    for (QAction *action : {flatAction, raisedAction}) {
        action->setActionGroup(styleGroup);
        action->setCheckable(true);
    }
    const int current = KrimbleToolboxIcons::buttonStyle();
    flatAction->setChecked(current == 0);
    raisedAction->setChecked(current == 1);
    auto apply = [this](int style) {
        KrimbleToolboxIcons::setButtonStyle(style);
        Q_FOREACH (KoToolBoxButton *button, d->buttonsByToolId) {
            button->update();
        }
        Q_FOREACH (QToolButton *button, d->buttons) button->update();
        update();
    };
    connect(flatAction, &QAction::triggered, this, [apply]() { apply(0); });
    connect(raisedAction, &QAction::triggered, this, [apply]() { apply(1); });
}

void KoToolBox::setupIconStyleMenu(QMenu *menu)
{
    QActionGroup *styleGroup = new QActionGroup(menu);
    const bool color = KrimbleToolboxIcons::colorMode();
    // 2026-11-30 12:55 MST (George: "Full color should just say color icons. Silhouette should say Silhouette icons.")
    // QAction *colorAction = menu->addAction(i18n("Full color"));
    // QAction *clearAction = menu->addAction(i18n("Silhouette"));
    QAction *colorAction = menu->addAction(i18n("Color icons"));
    QAction *clearAction = menu->addAction(i18n("Silhouette icons"));
    // for (QAction *action : {colorAction, clearAction}) {
    //     action->setActionGroup(styleGroup);
    //     action->setCheckable(true);
    // }
    // colorAction->setChecked(color);
    // clearAction->setChecked(!color);
    // auto apply = [this](bool useColor) {
    //     KrimbleToolboxIcons::setColorMode(useColor);
    //     Q_FOREACH (KoToolBoxButton *button, d->buttonsByToolId) {
    //         button->krimbleRefreshIcon();
    //     }
    // };
    // connect(colorAction, &QAction::triggered, this, [apply]() { apply(true); });
    // connect(clearAction, &QAction::triggered, this, [apply]() { apply(false); });
    // 2026-12-06 2:40 PM MST ("We had color icons and silhouette icons, add shadow icons." / "Build the shadow icons."): a third choice
    QAction *shadowAction = menu->addAction(i18n("Shadow icons"));
    const bool shadow = KrimbleToolboxIcons::shadowMode();
    for (QAction *action : {colorAction, clearAction, shadowAction}) {
        action->setActionGroup(styleGroup);
        action->setCheckable(true);
    }
    colorAction->setChecked(color);
    clearAction->setChecked(!color && !shadow);
    shadowAction->setChecked(shadow);
    auto apply = [this](bool useColor, bool useShadow) {
        KrimbleToolboxIcons::setColorMode(useColor);
        KrimbleToolboxIcons::setShadowMode(useShadow);
        Q_FOREACH (KoToolBoxButton *button, d->buttonsByToolId) {
            button->krimbleRefreshIcon();
            button->update();
        }
    };
    connect(colorAction, &QAction::triggered, this, [apply]() { apply(true, false); });
    connect(clearAction, &QAction::triggered, this, [apply]() { apply(false, false); });
    connect(shadowAction, &QAction::triggered, this, [apply]() { apply(false, true); });
}

KoToolBoxLayout *KoToolBox::toolBoxLayout() const
{
    return d->layout;
}

#include "moc_KoToolBoxScrollArea_p.cpp"
