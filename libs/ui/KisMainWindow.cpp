/* This file is part of the KDE project
   SPDX-FileCopyrightText: 1998, 1999 Torben Weis <weis@kde.org>
   SPDX-FileCopyrightText: 2000-2006 David Faure <faure@kde.org>
   SPDX-FileCopyrightText: 2007, 2009 Thomas zander <zander@kde.org>
   SPDX-FileCopyrightText: 2010 Benjamin Port <port.benjamin@gmail.com>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "KisMainWindow.h"
#include "KrimbleBatchDialog.h"
#include "KrimbleHelpDialog.h"
#include "KrimbleLogDialog.h"
#include "KrimbleCustomCmykDialog.h"

#include <KoConfig.h>

// qt includes
#include <QKeyEvent>
#include <QApplication>
#include <QByteArray>
#include <QCloseEvent>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QScreen>
#include <QRegularExpression>
#include <QLinearGradient>
#include <QBrush>
#include <QPair>
#include <QVector>
#include <QDialog>
#include <QDockWidget>
#include <QIcon>
#include <QInputDialog>
#include <QLayout>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMutex>
#include <QMutexLocker>
#include <QPointer>
#include <QSettings>
#include <KisSignalMapper.h>
#include <QTabBar>
#include <QMoveEvent>
#include <QUrl>
#include <QMessageBox>
#include <QStatusBar>
#include <QStyleFactory>
#include <algorithm>
#include <QCheckBox>
#include <QSpinBox>
#include <QSignalBlocker>
#include "kis_image_manager.h"
#include "kis_import_catcher.h"
#include <kis_filter_strategy.h>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QFrame>
#include <KisAngleSelector.h>
#include <QPainterPath>
#include <kis_selection.h>
#include <QUuid>
#include <kis_pointer_utils.h>
#include "kis_processing_applicator.h"
#include "commands_new/kis_set_layer_style_command.h"
#include <kis_psd_layer_style.h>
#include <KSharedConfig>
#include <KConfigGroup>
#include <QFile>
#include <QImage>
#include <QCoreApplication>
#include <QFileInfo>
#include <QProgressBar>
#include <QComboBox>
#include "kis_node_commands_adapter.h"
#include <KisGlobalResourcesInterface.h>
#include <filter/kis_filter_configuration.h>
#include <filter/kis_filter.h>
#include <filter/kis_filter_registry.h>
#include <kis_adjustment_layer.h>
#include <QMap>
#include <QSet>
#include <QPushButton>
#include <QSlider>
#include <QDateTime>
#include <QDir>
#include <QSharedPointer>
#include <QUrlQuery>
#include <QToolBar>
#include <QSysInfo>
#include <QLabel>
#include <QVBoxLayout>
#include <QListWidget>
#include <QLineEdit>
#include <QMenu>
#ifdef Q_OS_ANDROID
#include <QGuiApplication>
#include <QScreen>
#include <QMouseEvent>
// #include <QSizeGrip>  // no longer used, see KisFloatingDockSizeGrip
#include <QPainter>
#include <QFont>
#include <QFontMetrics>
#include <QAbstractButton>
#include <cmath>
#include <QPolygonF>
#include <QDomDocument>
#include <QDomElement>
#include <QHash>
#include <QTimer>
#include <functional>
#include <memory>
#endif
#include <QMenuBar>
#include <KisMimeDatabase.h>
#include <QMimeData>
#include <QStackedWidget>
#include <QProxyStyle>
#include <QWidgetAction>
#include <QScreen>
#include <QAction>
#include <QWindow>
#include <QTemporaryDir>
#include <QScrollArea>
#include <QActionGroup>

#include <kactioncollection.h>
#include <kactionmenu.h>
#include <kis_debug.h>
#include <kedittoolbar.h>
#include <khelpmenu.h>
#include <klocalizedstring.h>
#include <kaboutdata.h>
#include <kis_workspace_resource.h>
#include <input/kis_input_manager.h>
#include "dialogs/KisDlgCreateNewDocument.h"
#include "kis_selection_manager.h"
#include "kis_icon_utils.h"
#include "krita_utils.h"
#include <ktoggleaction.h>
#include <ktoolbar.h>
#include <kmainwindow.h>
#include <kxmlguiwindow.h>
#include <kxmlguifactory.h>
#include <kxmlguiclient.h>
#include <kguiitem.h>
#include <kwindowconfig.h>
#include <kacceleratormanager.h>

#include <KoResourcePaths.h>
#include <KoToolFactoryBase.h>
#include <KoToolRegistry.h>
#include <KoDockFactoryBase.h>
#include <KoDockWidgetTitleBar.h>
#include <kis_utility_title_bar.h>
#include <KoDocumentInfoDlg.h>
#include <KoDocumentInfo.h>
#include <KoFileDialog.h>
#include <kis_icon.h>
#include <KoToolManager.h>
#include "KoToolDocker.h"
#include "toolbox/KoToolBoxFactory.h"
#include "KrimbleBWLook.h"   // Krimble 2026-11-29: Black and White toolbox outline (KrimbleBevelsAndTabs.inc)
#include <KoDockRegistry.h>
#include <KoPluginLoader.h>
#include <KoColorSpaceEngine.h>
#include <KoUpdater.h>
#include <KisResourceModel.h>
#include <KisResourceLoaderRegistry.h>
#include <KisResourceIterator.h>
#include <KisResourceTypes.h>
#include <KisResourceCacheDb.h>
#include <KisStorageModel.h>
#include <KisStorageFilterProxyModel.h>
#include <KisPlaybackEngine.h>

#ifdef Q_OS_ANDROID
#include "KisAndroidDonations.h"
#include "dialogs/KisDonationManagementDialog.h"
#include <QtAndroid>
#include <QAndroidJniEnvironment>
#include <QAndroidActivityResultReceiver>
#include <KisAndroidUtils.h>
#endif

#include <KisUsageLogger.h>
#include <brushengine/kis_paintop_settings.h>
#include "dialogs/kis_about_application.h"
#include "dialogs/kis_delayed_save_dialog.h"
#include "dialogs/kis_dlg_preferences.h"
#include "kis_action_manager.h"
#include "KisApplication.h"
#include "kis_canvas2.h"
#include "kis_canvas_decoration.h"
#include <QtMath>
#include <QElapsedTimer>
#include <QTouchEvent>
#include "kis_node_manager.h"
#include "kis_coordinates_converter.h"
#include "flake/kis_shape_layer.h"
#include <KoPathShape.h>
#include <KoShapeRegistry.h>
#include <QGraphicsDropShadowEffect>
#include <kis_paint_layer.h>
#include <KoShapeFactoryBase.h>
#include <KoProperties.h>
#include <QDialogButtonBox>
#include <QSpinBox>
#include <KoShapeStroke.h>
#include <KoUnit.h>
#include <QColorDialog>
#include <QDoubleSpinBox>
#include "kis_canvas_controller.h"
#include "kis_canvas_resource_provider.h"
#include "kis_clipboard.h"
#include "kis_config.h"
#include "kis_config_notifier.h"
#include "kis_custom_image_widget.h"
#include "animation/KisAnimationRender.h"
#include "animation/KisDlgAnimationRenderer.h"
#include <KisDocument.h>
#include "kis_group_layer.h"
#include "kis_image_from_clipboard_widget.h"
#include "kis_image.h"
#include "kis_image_animation_interface.h"
#include <KisImportExportFilter.h>
#include "KisImportExportManager.h"
#include "kis_mainwindow_observer.h"
#include "kis_node.h"
#include "KisOpenPane.h"
#include "kis_paintop_box.h"
#include "KisPart.h"
#include "KisResourceServerProvider.h"
#include "kis_signal_compressor_with_param.h"
#include "kis_statusbar.h"
#include "KisView.h"
#include "KisViewManager.h"
#include "thememanager.h"
#include "kis_animation_importer.h"
#include "dialogs/kis_dlg_import_image_sequence.h"
#include "animation/KisDlgImportVideoAnimation.h"
#include <KisImageConfigNotifier.h>
#include "KisWindowLayoutManager.h"
#include <KisUndoActionsUpdateManager.h>
#include "KisWelcomePageWidget.h"
#include "KisRecentDocumentsModelWrapper.h"
#include "krimble/KrimbleOpenRecentDialog.h"
#include <KritaVersionWrapper.h>
#include "KisCanvasWindow.h"
#include "kis_action.h"
#include <katecommandbar.h>
#include "KisNodeActivationActionCreatorVisitor.h"
#include "KisUiFont.h"
#include <KisResourceUserOperations.h>
#include "KisRecentFilesManager.h"
#include "KisWidgetConnectionUtils.h"
#include "KisToolBarStateModel.h"
#include <config-qmdiarea-always-show-subwindow-title.h>
#include <config-qt-patches-present.h>

#include <mutex>

#if defined(Q_OS_ANDROID) && KRITA_QT_HAS_ANDROID_QPLATFORMSCREEN_DENSITY_ADJUSTMENT
#include <KisAndroidScaling.h>
#endif

#include "krimble/KrimbleDockHelpers.inc"
#include "krimble/KrimbleMenus.inc"
#include "krimble/KrimbleDockEdges.inc"
#include "krimble/KrimbleMenuBarAndQuickAdjust.inc"
#include "krimble/KrimbleFileAndHelpExtras.inc"
#include "krimble/KrimblePanelsAndLayout.inc"
#include "krimble/KrimbleBevelsAndTabs.inc"
#include "krimble/KrimbleHexGrid.inc"
#include "krimble/KrimbleButtonStyle.h"   // 2026-12-01: the image window style is built on the app's own style (KrimbleMdiTitleStyle)
#include "KisWideDockSeparatorStyle.h"
#include "krimble/KrimbleGlowAndDocking.inc"
#include "krimble/KrimbleVirtualScreens.inc"   // KRIMBLE 2026-12-07: virtual screens (dots at the bottom of the image area)
#include "krimble/KrimbleFloatingImageGeometry.h"

// KRIMBLE 2026-12-08 5:02 AM MST (he asked "Can we have a panel that shows thumbnails of all virtual screens?" and said "Yes"):
// the Virtual Screens panel, in the Panels menu like any other panel; hidden until opened.
class KrimbleScreensDockFactory : public KoDockFactoryBase
{
public:
    QString id() const override { return QStringLiteral("KrimbleScreensDocker"); }
    DockPosition defaultDockPosition() const override { return DockMinimized; }
    QDockWidget *createDockWidget() override
    {
        QDockWidget *dock = new QDockWidget(i18n("Virtual Screens"));
        dock->setWidget(new KrimbleScreensView(dock));
        return dock;
    }
};
static void krimbleLogView(const QString &where, QWidget *window, KisView *view);   // KRIMBLE 2026-11-30 (George: "Ok. Do that."): KRIMBLE-VIEW lines in Show Krimble Log, to catch the blurry, turned image on open
class ToolDockerFactory : public KoDockFactoryBase
{
public:
    ToolDockerFactory() : KoDockFactoryBase() { }

    QString id() const override {
        return "sharedtooldocker";
    }

    QDockWidget* createDockWidget() override {
        KoToolDocker* dockWidget = new KoToolDocker();
        return dockWidget;
    }

    DockPosition defaultDockPosition() const override {
        return DockRight;
    }
};

// The native toggle also counts a dock behind another tab as open.
static bool krimblePanelIsOpen(const QDockWidget *dock)
{
    return dock && (dock->toggleViewAction()->isChecked() || !dock->isHidden());
}

// The menu keeps its own stable entry, while Qt still owns each dock's
// native toggle action. A panel behind another tab is not duplicated.
static void krimbleBindPanelOpenAction(QAction *entry, QDockWidget *dock)
{
    const QPointer<QDockWidget> panel(dock);
    const QPointer<QAction> toggle(dock->toggleViewAction());
    auto sync = [entry, panel, toggle]() {
        if (!panel || !toggle) return;
        entry->setIcon(toggle->icon());
        entry->setCheckable(toggle->isCheckable());
        entry->setChecked(krimblePanelIsOpen(panel.data()));
        entry->setEnabled(toggle->isEnabled());
        entry->setVisible(toggle->isVisible());
        entry->setToolTip(toggle->toolTip());
        entry->setStatusTip(toggle->statusTip());
        entry->setWhatsThis(toggle->whatsThis());
    };
    sync();
    QObject::connect(toggle.data(), &QAction::changed, entry, sync);
    QObject::connect(dock, &QDockWidget::visibilityChanged, entry, sync);
    QObject::connect(dock, &QObject::destroyed, entry, [entry]() {
        // Keep the menu entry so a later explicit open can recreate the dock.
        entry->setChecked(false);
    });
}

class Q_DECL_HIDDEN KisMainWindow::Private
{
public:
    Private(KisMainWindow *parent, QUuid id)
        : q(parent)
        , id(id)
        , styleMenu(new KActionMenu(i18nc("@action:inmenu", "Styles"), parent))
        , dockWidgetMenu(new KActionMenu(i18nc("@action:inmenu", "&Panels"), parent))
        , windowMenu(new KActionMenu(i18nc("@action:inmenu", "&Window"), parent))
        , documentMenu(new KActionMenu(i18nc("@action:inmenu", "New &View"), parent))
        , workspaceMenu(new KActionMenu(i18nc("@action:inmenu", "Wor&kspace"), parent))
        , welcomePage(new KisWelcomePageWidget(parent))
        // , widgetStack(new QStackedWidget(parent))
        , widgetStack(new KrimbleScreenStack(parent))   // KRIMBLE 2026-12-07 ("then virtual screens (up to 4 depending on resources)"): the same stack, with the screen dots
        , mdiArea(new QMdiArea(parent))
        , windowMapper(new KisSignalMapper(parent))
        , documentMapper(new KisSignalMapper(parent))
    {
        if (id.isNull()) this->id = QUuid::createUuid();

        welcomeScroller = new QScrollArea();
#ifdef Q_OS_ANDROID
        // Android's start surface is intentionally blank; never draw a frame around it.
        welcomeScroller->setObjectName(QStringLiteral("krimbleWelcomeScroller"));
        welcomeScroller->setFrameShape(QFrame::NoFrame);
        welcomeScroller->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
#else
        welcomeScroller->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
#endif
        welcomeScroller->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        welcomeScroller->setWidget(welcomePage);
        welcomeScroller->setWidgetResizable(true);
#ifdef Q_OS_ANDROID
        {
            // Krimble: finger-sized scroll bars (48 real px) on the Recent Images page, in place of the thin default ones
            const qreal dpr = qMax<qreal>(1.0, qApp->devicePixelRatio());
            // const int bar = qCeil(48.0 / dpr);
            const int bar = 20;   // 2026-11-28: the same size as every scroll bar (20 units; 40 was "double what they should be")
            Q_UNUSED(dpr);
            welcomeScroller->setStyleSheet(QStringLiteral("QScrollArea#krimbleWelcomeScroller { border: none; } QScrollBar:vertical { width: %1px; }").arg(bar));
        }
#endif

        widgetStack->addWidget(welcomeScroller);
        widgetStack->addWidget(mdiArea);
        mdiArea->setTabsMovable(true);
        mdiArea->setActivationOrder(QMdiArea::ActivationHistoryOrder);
        mdiArea->setDocumentMode(true);
        mdiArea->setOption(QMdiArea::DontMaximizeSubWindowOnActivation);
#ifdef HAVE_QMDIAREA_ALWAYS_SHOW_SUBWINDOW_TITLE
        mdiArea->setOption(QMdiArea::AlwaysShowSubwindowNameInTitleBar);
#endif /* HAVE_QMDIAREA_ALWAYS_SHOW_SUBWINDOW_TITLE */

        commandBar = new KateCommandBar(parent);
    }

    ~Private() {
        qDeleteAll(toolbarList);
    }

    KisMainWindow *q {nullptr};
    QUuid id;

    KisViewManager *viewManager {nullptr};

    QPointer<KisView> activeView;
    KisSignalAutoConnectionsStore activeViewConnections;

    QList<QAction *> toolbarList;

    bool firstTime {true};
    bool windowSizeDirty {false};
#ifdef Q_OS_ANDROID
    bool flashWindowHackInProgress {false};
#endif

    KisAction *showDocumentInfo {nullptr};
    KisAction *saveAction {nullptr};
    KisAction *saveActionAs {nullptr};
    KisAction *importAnimation {nullptr};
    KisAction *importVideoAnimation {nullptr};
    KisAction *renderAnimation {nullptr};
    KisAction *renderAnimationAgain {nullptr};
    KisAction *closeAll {nullptr};
    KisAction *visitFeatureRequests {nullptr};
    KisAction *visitKrimbleWebsite {nullptr};
    KisAction *visitKrimbleForum {nullptr};
    KisAction *importFile {nullptr};
    KisAction *exportFile {nullptr};
    KisAction *exportFileAdvance {nullptr};
    KisAction *undo {nullptr};
    KisAction *redo {nullptr};
    KisAction *close {nullptr};
    KisAction *mdiCascade {nullptr};
    KisAction *mdiTile {nullptr};
    KisAction *mdiNextWindow {nullptr};
    KisAction *mdiPreviousWindow {nullptr};
    KisAction *toggleDockers {nullptr};
    KisAction *resetConfigurations {nullptr};
    KisAction *toggleDockerTitleBars {nullptr};
#ifdef Q_OS_ANDROID
    KisAction *showDonationManagementDialog {nullptr};
    KisAction *manageSubscriptions {nullptr};
#if KRITA_QT_HAS_ANDROID_QPLATFORMSCREEN_DENSITY_ADJUSTMENT
    KisAction *changeInterfaceScale {nullptr};
#endif
#else
    KisAction *toggleDetachCanvas {nullptr};
    KisAction *newWindow {nullptr};
#endif
    KisAction *fullScreenMode {nullptr};
    KisAction *showSessionManager {nullptr};
    KisAction *commandBarAction {nullptr};
    KisAction *expandingSpacers[2];

    KActionMenu *styleMenu {nullptr};
    QActionGroup* styleActions {nullptr};
    QMap<QString, QAction*> actionMap;

    KActionMenu *dockWidgetMenu {nullptr};
    KActionMenu *windowMenu {nullptr};
    KActionMenu *documentMenu {nullptr};
    KActionMenu *workspaceMenu {nullptr};

    KisKHelpMenu *helpMenu  {nullptr};

    KisResourceModel *workspacemodel {nullptr};

    QScopedPointer<KisUndoActionsUpdateManager> undoActionsUpdateManager;

    QString lastExportLocation;

    QMap<QString, QPointer<QDockWidget>> dockWidgetsMap;
    QSet<QString> dockWidgetsCreating;
    QByteArray dockerStateBeforeHiding;
    QPointer<KoToolDocker> toolOptionsDocker;

    QCloseEvent *deferredClosingEvent {nullptr};
#ifndef Q_OS_HAIKU
    Digikam::ThemeManager *themeManager {nullptr};
#endif
    QScrollArea *welcomeScroller {nullptr};
    KisWelcomePageWidget *welcomePage {nullptr};


    QStackedWidget *widgetStack {nullptr};

    QMdiArea *mdiArea {nullptr};
    QMdiSubWindow *activeSubWindow  {nullptr};
    KisSignalMapper *windowMapper {nullptr};
    KisSignalMapper *documentMapper {nullptr};
    KisCanvasWindow *canvasWindow {nullptr};

    QByteArray lastExportedFormat;
    QScopedPointer<KisSignalCompressorWithParam<int> > tabSwitchCompressor;
    QMutex savingEntryMutex;

    KConfigGroup windowStateConfig;

    QUuid workspaceBorrowedBy;

    KateCommandBar *commandBar {nullptr};

    KisActionManager * actionManager() {
        return viewManager->actionManager();
    }

    QTabBar* findTabBarHACK() {
        QObjectList objects = mdiArea->children();
        Q_FOREACH (QObject *object, objects) {
            QTabBar *bar = qobject_cast<QTabBar*>(object);
            if (bar) {
                return bar;
            }
        }
        return 0;
    }
};

class ScopedWidgetDisabler
{
    QWidget *widget;
public:
    ScopedWidgetDisabler(QWidget *widget_)
        : widget(widget_)
    {
        widget->setEnabled(false);
    }

    ~ScopedWidgetDisabler()
    {
        widget->setEnabled(true);
    }
};

static void krimbleStackPanels(QMainWindow *win);   // defined further down

KisMainWindow::KisMainWindow(QUuid uuid)
    : KXmlGuiWindow()
    , d(new Private(this, uuid))
{
    KAcceleratorManager::setNoAccel(this);

    {
        KConfigGroup columnsGroup(KSharedConfig::openConfig(), "krimble");
        if (!columnsGroup.readEntry("ToolBoxDockedLeftReset", false)) {
            columnsGroup.writeEntry("ToolBoxColumns", 2);
            columnsGroup.sync();
        }
    }

    d->workspacemodel = new KisResourceModel(ResourceType::Workspaces, this);
    connect(d->workspacemodel, SIGNAL(modelReset()), this, SLOT(updateWindowMenu()));
    connect(d->workspacemodel, SIGNAL(rowsInserted(QModelIndex,int,int)), this, SLOT(updateWindowMenu()));
    connect(d->workspacemodel, SIGNAL(rowsRemoved(QModelIndex,int,int)), this, SLOT(updateWindowMenu()));

    d->viewManager = new KisViewManager(this, actionCollection());
    {
        KConfigGroup toolboxStart(KSharedConfig::openConfig(), "krimble");
        if (!toolboxStart.readEntry("ToolboxStartV58", false)) {
            toolboxStart.writeEntry("ToolBoxColumns", 2);
            toolboxStart.sync();
        }
    }
    KConfigGroup group( KSharedConfig::openConfig(), "theme");
#ifndef Q_OS_HAIKU
    d->themeManager = new Digikam::ThemeManager(group.readEntry("Theme", "Blue-Gray"), this);
#ifndef Q_OS_HAIKU
    d->themeManager->setCurrentTheme(group.readEntry("Theme", "Blue-Gray"));
#endif
#endif
    d->windowStateConfig = KSharedConfig::openConfig()->group("MainWindow");

    setStandardToolBarMenuEnabled(true);
    setTabPosition(Qt::AllDockWidgetAreas, QTabWidget::North);
    setDockNestingEnabled(true);
#ifdef Q_OS_ANDROID
    // On Android, the animations for docks and menus are not only slow, but
    // also can cause crashes in some circumstances. Turning them off feels
    // better and avoids those.
    setAnimated(false);
#endif

    qApp->setStartDragDistance(25);     // 25 px is a distance that works well for Tablet and Mouse events

    connect(this, SIGNAL(restoringDone()), this, SLOT(forceDockTabFonts()));
    connect(this, SIGNAL(themeChanged()), d->viewManager, SLOT(updateIcons()));
    connect(this, SIGNAL(themeChanged()), KoToolManager::instance(), SLOT(themeChanged()));
    connect(KisPart::instance(), SIGNAL(documentClosed(QString)), SLOT(updateWindowMenu()));
    connect(KisPart::instance(), SIGNAL(documentOpened(QString)), SLOT(updateWindowMenu()));
    connect(KisConfigNotifier::instance(), SIGNAL(configChanged()), this, SLOT(configChanged()));

    actionCollection()->addAssociatedWidget(this);
    KoPluginLoader::instance()->load("Krita/ViewPlugin", KoPluginLoader::PluginsConfig(), d->viewManager, false);

    // Load the per-application plugins (Right now, only Python) We do this only once, when the first mainwindow is being created.
    KoPluginLoader::instance()->load("Krita/ApplicationPlugin", KoPluginLoader::PluginsConfig(), qApp, true);

    KoToolBoxFactory toolBoxFactory;
    QDockWidget *toolbox = createDockWidget(&toolBoxFactory);

    KisConfig cfg(true);
    if (cfg.toolOptionsInDocker()) {
        ToolDockerFactory toolDockerFactory;
        d->toolOptionsDocker = qobject_cast<KoToolDocker*>(createDockWidget(&toolDockerFactory));
        if (d->toolOptionsDocker) {
            d->toolOptionsDocker->toggleViewAction()->setEnabled(true);
        }
    }

    QMap<QString, QDockWidget*> dockwidgetActions;

    if (toolbox) {
        dockwidgetActions[toolbox->toggleViewAction()->text()] = toolbox;
    }
    // KRIMBLE 2026-12-08 5:02 AM MST: the Virtual Screens panel joins the other panels (once, for all windows).
    if (!KoDockRegistry::instance()->contains(QStringLiteral("KrimbleScreensDocker"))) {
        KoDockRegistry::instance()->add(new KrimbleScreensDockFactory);
    }
    Q_FOREACH (const QString & docker, KoDockRegistry::instance()->keys()) {
        KoDockFactoryBase *factory = KoDockRegistry::instance()->value(docker);
        QDockWidget *dw = createDockWidget(factory);
        if (dw) {
            dockwidgetActions[dw->toggleViewAction()->text()] = dw;
        }
    }

    if (d->toolOptionsDocker) {
        dockwidgetActions[d->toolOptionsDocker->toggleViewAction()->text()] = d->toolOptionsDocker.data();
    }
    connect(KoToolManager::instance(), SIGNAL(toolOptionWidgetsChanged(KoCanvasController*,QList<QPointer<QWidget> >)), this, SLOT(newOptionWidgets(KoCanvasController*,QList<QPointer<QWidget> >)));

    Q_FOREACH (QString title, dockwidgetActions.keys()) {
        QDockWidget *panel = dockwidgetActions[title];
        const QString panelId = panel->objectName();
        const bool isToolbox = panel == toolbox;
        const bool isToolOptions = panel == d->toolOptionsDocker.data();
        const bool upperCase = isToolbox || isToolOptions || title == i18n("Layers") || title == i18n("Color Lab");

        // Panel menu entries open a closed panel; an already-open panel does
        // nothing. Do not forward a tap to the native toggle (which can close it).
        // Keep the native action available for Qt's existing visibility handling.
        QAction *entry = new QAction(upperCase ? title.toUpper() : title, d->dockWidgetMenu->menu());
        QFont font = panel->toggleViewAction()->font();
        if (upperCase) font.setBold(isToolbox);
        entry->setFont(font);
        krimbleBindPanelOpenAction(entry, panel);
        connect(entry, &QAction::triggered, this, [this, entry, panelId]() {
            QDockWidget *dock = dockWidget(panelId);
            if (!dock) {
                // A destroyed dock can be recreated by its own factory, never
                // by making an additional copy of a live instance.
                if (panelId == QLatin1String("ToolBox")) {
                    KoToolBoxFactory factory;
                    dock = createDockWidget(&factory);
                } else if (panelId == QLatin1String("sharedtooldocker")) {
                    ToolDockerFactory factory;
                    dock = createDockWidget(&factory);
                    d->toolOptionsDocker = qobject_cast<KoToolDocker*>(dock);
                } else if (KoDockFactoryBase *factory = KoDockRegistry::instance()->value(panelId)) {
                    dock = createDockWidget(factory);
                }
                if (dock) krimbleBindPanelOpenAction(entry, dock);
            }
            if (dock && !krimblePanelIsOpen(dock)) {
                // Preserve the Brushes panel's existing explicit-open flag.
                if (dock->property("krimbleUserOpened").isValid()) {
                    dock->setProperty("krimbleUserOpened", true);
                }
                dock->show();
            }
            // QAction may toggle its own check mark before emitting triggered.
            // Restore it to the panel's open state even on a no-op tap.
            entry->setChecked(krimblePanelIsOpen(dock));
        });
        d->dockWidgetMenu->addAction(entry);
    }

    // Panels menu (in the menu bar): every panel command (they used to be in the Window menu), a divider, then the list of panels.
    // The commands are added fresh each time it opens, so Hide/Show All Panels says what it will do.
    {
        QMenu *panelsMenu = d->dockWidgetMenu->menu();
        connect(panelsMenu, &QMenu::aboutToShow, this, [this, panelsMenu]() {
            Q_FOREACH (QAction *extra, panelsMenu->actions()) {
                if (!extra->property("krimblePanelsExtra").toBool()) continue;
                panelsMenu->removeAction(extra);
                if (extra->parent() == panelsMenu) extra->deleteLater();
            }
            auto mark = [](QAction *a) { a->setProperty("krimblePanelsExtra", true); return a; };
            // the commands go at the top, then a divider, then the list of panels
            QAction *firstPanel = panelsMenu->actions().isEmpty() ? nullptr : panelsMenu->actions().first();
            const char *names[] = {"view_toggledockers", "settings_detach_panel_menu", "settings_attach_panel_menu", "settings_toggle_right_panels"};
            for (const char *name : names) {
                if (QAction *action = actionCollection()->action(QLatin1String(name))) panelsMenu->insertAction(firstPanel, mark(action));
            }
            QAction *hideAllPanels = mark(new QAction(d->toggleDockers->isChecked() ? i18n("Hide All Panels") : i18n("Show All Panels"), panelsMenu));
            panelsMenu->insertAction(firstPanel, hideAllPanels);
            connect(hideAllPanels, &QAction::triggered, this, [this]() { d->toggleDockers->setChecked(!d->toggleDockers->isChecked()); });
            // Dec 11, 2026 ("We need to just pull the stacking feature."): Stack Panels is taken out of the Panels menu.
            // QAction *stackPanelsAction = mark(new QAction(i18n("Stack Panels"), panelsMenu));
            // panelsMenu->insertAction(firstPanel, stackPanelsAction);
            // connect(stackPanelsAction, &QAction::triggered, this, [this]() { krimbleStackPanels(this); });
            // Dec 11, 2026, 6:01 PM MST ("Desktop can stack, but it makes no sense on mobile platforms"): Stack Panels stays on desktop.
#ifndef Q_OS_ANDROID
            QAction *stackPanelsAction = mark(new QAction(i18n("Stack Panels"), panelsMenu));
            panelsMenu->insertAction(firstPanel, stackPanelsAction);
            connect(stackPanelsAction, &QAction::triggered, this, [this]() { krimbleStackPanels(this); });
#endif
            if (firstPanel) mark(panelsMenu->insertSeparator(firstPanel));
        });
    }

    KActionMenu *detachPanelAction = new KActionMenu(i18nc("@action:inmenu", "Detach Panel"), this);
    QMenu *detachPanelMenu = detachPanelAction->menu();
    connect(detachPanelMenu, &QMenu::aboutToShow, this, [this, detachPanelMenu]() {
        detachPanelMenu->clear();
        Q_FOREACH (QDockWidget *dock, dockWidgets()) {
            if (!dock || !dock->isVisible() || dock->isFloating()) {
                continue;
            }
            QAction *detachAction = detachPanelMenu->addAction(dock->windowTitle());
            connect(detachAction, &QAction::triggered, this, [dock]() {
                if (dock->property("Locked").toBool()) {
                    if (KoDockWidgetTitleBar *bar = dynamic_cast<KoDockWidgetTitleBar*>(dock->titleBarWidget())) {
                        bar->setLocked(false);
                    } else if (KisUtilityTitleBar *utilityBar = dynamic_cast<KisUtilityTitleBar*>(dock->titleBarWidget())) {
                        utilityBar->setLocked(false);
                    }
                }
                dock->setFloating(true);
            });
        }
        if (detachPanelMenu->isEmpty()) {
            QAction *noneAction = detachPanelMenu->addAction(i18nc("@action:inmenu", "No docked panels"));
            noneAction->setEnabled(false);
        }
    });
    // (Earlier version, kept for reference: added the submenu at the bottom of the
    // Panels list.)
    // d->dockWidgetMenu->addSeparator();
    // d->dockWidgetMenu->menu()->addMenu(detachPanelMenu);
    actionCollection()->addAction("settings_detach_panel_menu", detachPanelAction);

#if 0
    {
        KConfigGroup krimbleGroup = KSharedConfig::openConfig()->group("Krimble");
        const bool attachOn = krimbleGroup.readEntry("AttachPanels", true);
        setProperty("krimbleAttachPanels", attachOn);
        QAction *attachPanelsAction = new QAction(i18nc("@action:inmenu", "Attach Panels"), this);
        attachPanelsAction->setCheckable(true);
        attachPanelsAction->setChecked(attachOn);
        actionCollection()->addAction("settings_attach_panel_menu", attachPanelsAction);
        attachPanelsAction->setVisible(false);
        attachPanelsAction->setEnabled(false);
        connect(attachPanelsAction, &QAction::toggled, this, [this](bool on) {
            setProperty("krimbleAttachPanels", on);
            KConfigGroup group = KSharedConfig::openConfig()->group("Krimble");
            group.writeEntry("AttachPanels", on);
            group.sync();
            Q_FOREACH (QDockWidget *dock, dockWidgets()) {
                if (dock && dock->isFloating()) {
                    dock->setAllowedAreas(on ? Qt::AllDockWidgetAreas : Qt::NoDockWidgetArea);
                }
            }
        });
    }
#endif

    {
        KActionMenu *attachPanelAction = new KActionMenu(i18nc("@action:inmenu", "Attach Panel"), this);
        QMenu *attachPanelMenu = attachPanelAction->menu();
        connect(attachPanelMenu, &QMenu::aboutToShow, this, [this, attachPanelMenu]() {
            attachPanelMenu->clear();
            Q_FOREACH (QDockWidget *dock, dockWidgets()) {
                if (!dock || !dock->isVisible() || !dock->isFloating()) {
                    continue;
                }
                QAction *attachAction = attachPanelMenu->addAction(dock->windowTitle());
                connect(attachAction, &QAction::triggered, this, [this, dock]() {
                    if (dock->objectName() == QLatin1String("ToolBox")) {
                        dock->setFloating(false);
                        dock->show();
                    } else {
                        krimbleAttachDockWhereItIs(this, dock);
                    }
                });
            }
            if (attachPanelMenu->isEmpty()) {
                QAction *noneAction = attachPanelMenu->addAction(i18nc("@action:inmenu", "No floating panels"));
                noneAction->setEnabled(false);
            }
        });
        actionCollection()->addAction("settings_attach_panel_menu", attachPanelAction);
    }


    QAction *toggleRightPanelsAction = new QAction(i18nc("@action:inmenu", "Hide Right Panels"), this);
    actionCollection()->addAction("settings_toggle_right_panels", toggleRightPanelsAction);
    connect(toggleRightPanelsAction, &QAction::triggered, this, [this]() {
        krimbleSetRightPanelsHidden(this, !krimbleRightDocks(this, true).isEmpty());
        krimbleUpdateRightPanelUi(this);
    });
#if 0
    {
        struct DragState { int startWidth {0}; };
        auto dragState = std::make_shared<DragState>();
        d->mdiArea->setObjectName(QStringLiteral("krimbleCanvasArea"));
        new KrimbleSideBarButton(d->mdiArea,
            [this]() {                                             // tap
                if (krimbleRightDocks(this, true).isEmpty()) {
                    krimbleSetRightPanelsHidden(this, false);
                }
                krimbleUpdateRightPanelUi(this);
            },
            [this, dragState]() {                                  // drag begins
                if (krimbleRightDocks(this, true).isEmpty()) {
                    krimbleSetRightPanelsHidden(this, false);      // dragging from the edge: show first
                    QApplication::processEvents();
                }
                dragState->startWidth = krimbleRightPanelsWidth(this);
            },
            [this, dragState](int dx) {                            // drag moves (left = wider)
                krimbleSetRightPanelsWidth(this, dragState->startWidth - dx);
                krimbleUpdateRightPanelUi(this);
            },
            [this](int globalX) {                                  // drag ends
                const int rightEdge = mapToGlobal(QPoint(width(), 0)).x();
                if (globalX >= rightEdge - 56 || krimbleRightPanelsWidth(this) < 120) {
                    krimbleSetRightPanelsHidden(this, true);
                    krimbleUpdateRightPanelUi(this);
                }
            });
    }
#endif
    {
        KrimbleRightPanelsFilter *rightPanelsFilter = new KrimbleRightPanelsFilter(this);
        installEventFilter(rightPanelsFilter);
        d->mdiArea->installEventFilter(rightPanelsFilter);     // the canvas area: its edge is where the sliver sits
    }
#ifdef Q_OS_ANDROID
    qApp->installEventFilter(new KrimbleEdgeCollapseFilter(this));
    Q_FOREACH (int delay, QList<int>({300, 1000, 2000})) QTimer::singleShot(delay, this, [this]() { menuBar()->update(); });
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {   // KRIMBLE 2026-11-30 (George: "Ok. Do that."): KRIMBLE-VIEW lines in Show Krimble Log, to catch the blurry, turned image on open
        krimbleLogView(QStringLiteral("app state %1 (4 = in front, 2 = behind, 1 = hidden)").arg(int(state)), this, activeView());
    });
    KisUsageLogger::log(QStringLiteral("KRIMBLE-TABS the tab tear-off filter is installed (application level)"));
    QTimer::singleShot(2500, this, [this]() { krimbleStackToolBars(this); krimbleInstallHelpExtras(this); krimbleInstallFileExtras(this);
        krimbleInstallDockEdgeGrabs(this);
        QTimer *grabTimer = new QTimer(this);
        connect(grabTimer, &QTimer::timeout, this, [this, grabTimer]() {
            static QElapsedTimer passClock;
            if (!passClock.isValid()) passClock.start();
            grabTimer->setInterval(passClock.elapsed() < 30000 ? 2000 : 8000);
            krimbleInstallDockEdgeGrabs(this);
            Q_FOREACH (QAction *top, menuBar()->actions()) krimbleHideMenuShortcuts(top->menu(), 0);
            krimbleInstallMenuShortcutStripping(this);
            krimbleInstallCanvasOnlyExit(this);
            krimbleRemoveMinimumWidths(this);
            krimbleInstallBevels(this);
            krimbleInstallHexMenus(this);
            // Krimble 2026-11-29 10:52 MST (George: "Kill those. We will work without them as needed." - no watchers): the glow
            // filter is no longer installed. It watched every widget: button glow (and on .80 the aqua painter hook), menu column
            // dividers, menu bottom room, see-through menus, Cyber's tab painter. Kept, commented out:
            // krimbleInstallSelectionGlow(this);
            {
                static QElapsedTimer brushesClock;
                if (!brushesClock.isValid()) brushesClock.start();
                if (brushesClock.elapsed() < 30000) {
                    Q_FOREACH (QDockWidget *dock, findChildren<QDockWidget*>()) {
                        if ((dock->objectName() == QLatin1String("PresetDocker") || dock->windowTitle() == QLatin1String("Brushes")) && dock->isVisible()) dock->hide();
                    }
                }
            }
            if (!property("krimbleBrushesViewHook").toBool()) {
                setProperty("krimbleBrushesViewHook", true);
                connect(this, &KisMainWindow::activeViewChanged, this, [this]() {
                    if (property("krimbleBrushesViewCount").toInt() >= 1) return;
                    setProperty("krimbleBrushesViewCount", 1);
                    auto hideBrushes = [this]() {
                        Q_FOREACH (QDockWidget *dock, findChildren<QDockWidget*>()) {
                            if ((dock->objectName() == QLatin1String("PresetDocker") || dock->windowTitle() == QLatin1String("Brushes")) && dock->isVisible()) dock->hide();
                        }
                    };
                    QTimer::singleShot(1200, this, hideBrushes);
                    QTimer::singleShot(3000, this, hideBrushes);
                });
            }
            if (!property("krimbleBrushesHiddenAfterImage").toBool() && d->widgetStack->currentIndex() != 0) {
                setProperty("krimbleBrushesHiddenAfterImage", true);
                Q_FOREACH (QDockWidget *dock, findChildren<QDockWidget*>()) {
                    if (dock->objectName() == QLatin1String("PresetDocker") || dock->windowTitle() == QLatin1String("Brushes")) dock->hide();
                }
            }
            if (!property("krimbleSaveOnBackground").toBool()) {
                setProperty("krimbleSaveOnBackground", true);
                connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
                    if (state != Qt::ApplicationHidden && state != Qt::ApplicationSuspended) return;
                    if (d->widgetStack->currentIndex() == 0) return;
                    QAction *canvasOnly = d->viewManager ? d->viewManager->actionCollection()->action(QStringLiteral("view_show_canvas_only")) : nullptr;
                    if (canvasOnly && canvasOnly->isChecked()) return;
                    d->windowStateConfig.writeEntry("ko_geometry", saveGeometry().toBase64());
                    d->windowStateConfig.writeEntry("State", saveState().toBase64());
                    saveWindowSettings();
                });
            }
        });
        grabTimer->start(2000);
        connect(this, &KisMainWindow::activeViewChanged, grabTimer, [grabTimer]() { grabTimer->start(500); });
        Q_FOREACH (QAction *top, menuBar()->actions()) krimbleHideMenuShortcuts(top->menu(), 0);
        {
            KisConfig floatCfg(false);
            {
                KConfigGroup toolboxStart(KSharedConfig::openConfig(), "krimble");
                if (!toolboxStart.readEntry("ToolboxStartV58", false)) {
                    toolboxStart.writeEntry("ToolboxStartV58", true);
                    toolboxStart.sync();
                    if (QDockWidget *toolBoxDock = findChild<QDockWidget*>(QStringLiteral("ToolBox"))) {
                        if (toolBoxDock->isFloating()) toolBoxDock->setFloating(false);
                        addDockWidget(Qt::LeftDockWidgetArea, toolBoxDock);
                    }
                }
            }
            {
                KConfigGroup resetGroup(KSharedConfig::openConfig(), "krimble");
                if (!resetGroup.readEntry("ToolBoxDockedLeftReset", false)) {
                    resetGroup.writeEntry("ToolBoxDockedLeftReset", true);
                    resetGroup.sync();
                    if (QDockWidget *toolBoxDock = findChild<QDockWidget*>(QStringLiteral("ToolBox"))) {
                        if (toolBoxDock->isFloating()) toolBoxDock->setFloating(false);
                        addDockWidget(Qt::LeftDockWidgetArea, toolBoxDock);
                        toolBoxDock->show();
                    }
                }
            }
            // if (!floatCfg.readEntry<int>("krimble_toolbox_floated_once", 0)) {
            if (false) {
                floatCfg.writeEntry<int>("krimble_toolbox_floated_once", 1);
                if (QDockWidget *toolBoxDock = findChild<QDockWidget*>(QStringLiteral("ToolBox"))) {
                    if (!toolBoxDock->isFloating()) {
                        toolBoxDock->setFloating(true);
                        if (QScreen *scr = QGuiApplication::primaryScreen()) {
                            const QRect avail = scr->availableGeometry();
                            toolBoxDock->resize(int(avail.width() * 0.30), int(avail.height() * 0.70));
                            toolBoxDock->move(avail.left() + 6, avail.top() + menuBar()->height() + 60);
                        }
                    }
                }
            }
        }
        {
            KisConfig panelsCfg(false);
            if (true) {
                Q_FOREACH (QDockWidget *dock, findChildren<QDockWidget*>()) {
                    const QString title = dock->windowTitle().remove(QLatin1Char('&')).trimmed();
                    if (title.compare(QStringLiteral("Brushes"), Qt::CaseInsensitive) == 0
                        || title.compare(QStringLiteral("Brush Presets"), Qt::CaseInsensitive) == 0) {
                        dock->hide();
                    }
                }
            }
        }
        {
            QDockWidget *firstRight = nullptr;
            int rightWidth = 0;
            Q_FOREACH (QDockWidget *dock, findChildren<QDockWidget*>()) {
                if (dock->isFloating() || !dock->isVisible()) continue;
                if (dockWidgetArea(dock) == Qt::RightDockWidgetArea) {
                    if (!firstRight) firstRight = dock;
                    rightWidth = qMax(rightWidth, dock->width());
                }
            }
            const int maxRightWidth = int(width() * 0.30);
            if (firstRight && width() >= 500 && rightWidth > maxRightWidth) {
                resizeDocks({firstRight}, {maxRightWidth}, Qt::Horizontal);
            }
        }
        if (QWidget *central = centralWidget()) {
            central->setMinimumWidth(40);
        }
        {
            KConfigGroup layoutGroup = KSharedConfig::openConfig()->group("KrimbleLayouts");
            if (!layoutGroup.hasKey("default")) {
                layoutGroup.writeEntry("default", saveState().toBase64());
                layoutGroup.sync();
            }
            krimbleRestoreSavedLayout(this);
            krimbleInstallLayerExtras(this);
            krimbleInstallViewExtras(this);
            krimbleInstallColorSettings(this);
            krimbleInstallImageExtras(this);
        }
    });
    installEventFilter(new KrimbleClosePopupsOnResizeFilter(this));
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [](Qt::ApplicationState state) {
        if (state != Qt::ApplicationActive) return;
        while (QWidget *popup = QApplication::activePopupWidget()) {
            popup->close();
        }
    });
#endif

    QTimer::singleShot(0, this, [this]() {
        krimbleApplyXmlGuiLabels(this);
        Q_FOREACH (QMenu *menu, this->findChildren<QMenu*>()) {
            connect(menu, &QMenu::aboutToShow, this, [this]() { krimbleApplyXmlGuiLabels(this); });
        }
    });
    connect(KoToolManager::instance(), &KoToolManager::changedTool, this,
            [this](KoCanvasController*) { krimbleApplyXmlGuiLabels(this); });
#ifdef Q_OS_ANDROID
    connect(KoToolManager::instance(), &KoToolManager::changedTool, this,
            [this](KoCanvasController*) { krimbleInstallDockEdgeGrabs(this); });
#endif


    // Style menu actions
    d->styleActions = new QActionGroup(this);
    QAction * action;

#ifndef Q_OS_ANDROID

    Q_FOREACH (QString styleName, QStyleFactory::keys()) {

        action = new QAction(styleName, d->styleActions);
        action->setCheckable(true);
        d->actionMap.insert(styleName, action);
        d->styleMenu->addAction(d->actionMap.value(styleName));
    }

    // select the config value, or the current style if that does not exist
    QString styleFromConfig = cfg.widgetStyle().toLower();
    QString styleToSelect = styleFromConfig.isEmpty() ? style()->objectName().toLower() : styleFromConfig;

    Q_FOREACH (auto key, d->actionMap.keys()) {
        if(key.toLower() == styleToSelect) { // does the key match selection
            d->actionMap.value(key)->setChecked(true);
        }
    }

    connect(d->styleActions, SIGNAL(triggered(QAction*)),
            this, SLOT(slotUpdateWidgetStyle()));
#endif

    // Load all the actions from the tool plugins
    // ToolBoxDocker needs them when at setViewManager()
    Q_FOREACH(KoToolFactoryBase *toolFactory, KoToolRegistry::instance()->values()) {
        toolFactory->createActions(actionCollection());
    }


    Q_FOREACH (QDockWidget *wdg, dockWidgets()) {
        if ((wdg->features() & QDockWidget::DockWidgetClosable) == 0) {
            wdg->setVisible(true);
        }
    }

    Q_FOREACH (KoCanvasObserverBase* observer, canvasObservers()) {
        observer->setObservedCanvas(0);
        KisMainwindowObserver* mainwindowObserver = dynamic_cast<KisMainwindowObserver*>(observer);
        if (mainwindowObserver) {
            mainwindowObserver->setViewManager(d->viewManager);
        }
    }

    d->mdiArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    d->mdiArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    d->mdiArea->setTabPosition(QTabWidget::North);
    d->mdiArea->setTabsClosable(true);
    d->mdiArea->setAcceptDrops(true);

    themeChanged(); // updates icon styles

    setCentralWidget(d->widgetStack);
    d->widgetStack->setCurrentIndex(0);

    connect(d->mdiArea, SIGNAL(subWindowActivated(QMdiSubWindow*)), this, SLOT(subWindowActivated()));
    connect(d->windowMapper, SIGNAL(mapped(QWidget*)), this, SLOT(setActiveSubWindow(QWidget*)));
    connect(d->documentMapper, SIGNAL(mapped(QObject*)), this, SLOT(newView(QObject*)));

    d->canvasWindow = new KisCanvasWindow(this);
    actionCollection()->addAssociatedWidget(d->canvasWindow);

    createActions();
    // 2026-11-28: no menu bar setup here. Setting it up at start-up was a 1.0.72 change; nothing from 1.0.72 goes in.

    // the welcome screen needs to grab actions...so make sure this line goes after the createAction() so they exist
    d->welcomePage->setMainWindow(this);

    subWindowActivated();
    updateWindowMenu();

    if (isHelpMenuEnabled() && !d->helpMenu) {
        d->helpMenu = new KisKHelpMenu(this, KAboutData::applicationData(), false);

        // workaround-less version:
        // d->helpMenu = new KisKHelpMenu(this, QString()/*unused*/, false);

        // The difference between using KisKActionCollection->addAction() is that
        // these actions do not get tied to the MainWindow.  What does this all do?
        KisKActionCollection *actions = d->viewManager->actionCollection();
        QAction *helpContentsAction = d->helpMenu->action(KisKHelpMenu::menuHelpContents);
        QAction *whatsThisAction = d->helpMenu->action(KisKHelpMenu::menuWhatsThis);
        QAction *reportBugAction = d->helpMenu->action(KisKHelpMenu::menuReportBug);
        QAction *switchLanguageAction = d->helpMenu->action(KisKHelpMenu::menuSwitchLanguage);
        QAction *aboutAppAction = d->helpMenu->action(KisKHelpMenu::menuAboutApp);
        QAction *aboutKdeAction = d->helpMenu->action(KisKHelpMenu::menuAboutKDE);

        if (helpContentsAction) {
            actions->addAction(helpContentsAction->objectName(), helpContentsAction);
        }
        if (whatsThisAction) {
            actions->addAction(whatsThisAction->objectName(), whatsThisAction);
        }
        if (reportBugAction) {
            actions->addAction(reportBugAction->objectName(), reportBugAction);
        }
        if (switchLanguageAction) {
            actions->addAction(switchLanguageAction->objectName(), switchLanguageAction);
        }
        if (aboutAppAction) {
            actions->addAction(aboutAppAction->objectName(), aboutAppAction);
        }
        if (aboutKdeAction) {
            actions->addAction(aboutKdeAction->objectName(), aboutKdeAction);
        }
        {
            QAction *showLogAction = new QAction(i18n("Show Krimble Log..."), this);
            connect(showLogAction, &QAction::triggered, this, [this]() {
                if (findChild<QDialog*>(QStringLiteral("krimbleLogWindow"), Qt::FindDirectChildrenOnly)) return;
                QString extra;
#ifdef Q_OS_ANDROID
                {
                    QAndroidJniEnvironment env;
                    QAndroidJniObject activity = QtAndroid::androidActivity();
                    if (activity.isValid()) {
                        QAndroidJniObject record = activity.callObjectMethod("getLastDestroyRecord", "()Ljava/lang/String;");
                        if (env->ExceptionCheck()) {
                            env->ExceptionClear();
                        } else if (record.isValid()) {
                            extra = record.toString();
                        }
                    }
                }
#endif
                auto *dialog = new KrimbleLogDialog(this, QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/krita.log"), extra);
                dialog->setObjectName(QStringLiteral("krimbleLogWindow"));
                dialog->show();
            });
            actions->addAction(QStringLiteral("krimble_show_log"), showLogAction);
        }

        connect(d->helpMenu, SIGNAL(showAboutApplication()), SLOT(showAboutApplication()));
    }

    // KDE' libs 4''s help contents action is broken outside kde, for some reason... We can handle it just as easily ourselves
#ifdef Q_OS_ANDROID
    auto *privacyPolicyAction = new QAction(i18n("Privacy Policy"), this);
    actionCollection()->addAction(QStringLiteral("krimble_privacy_policy"), privacyPolicyAction);
    connect(privacyPolicyAction, &QAction::triggered, this, [this]() {
        if (findChild<QDialog*>(QStringLiteral("krimblePrivacyWindow"), Qt::FindDirectChildrenOnly)) return;
        QFile policy(QStringLiteral(":/krimble-privacy.md"));
        const QString markdown = policy.open(QIODevice::ReadOnly) ? QString::fromUtf8(policy.readAll()) : QString();
        auto *dialog = new KrimbleHelpDialog(this, markdown);
        dialog->setObjectName(QStringLiteral("krimblePrivacyWindow"));
        dialog->setWindowTitle(i18n("Privacy Policy"));
        dialog->show();
    });
#endif

    QAction *helpAction = actionCollection()->action("help_contents");
    helpAction->disconnect();
    helpAction->setText(i18n("Krimble Help"));
    connect(helpAction, &QAction::triggered, this, [this]() {
        if (findChild<QDialog*>(QStringLiteral("krimbleHelpWindow"), Qt::FindDirectChildrenOnly)) return;
        auto *dialog = new KrimbleHelpDialog(this, KrimbleHelpDialog::handbookText());
        dialog->setObjectName(QStringLiteral("krimbleHelpWindow"));
        dialog->show();
    });

#if 0
    //check for colliding shortcuts
    QSet<QKeySequence> existingShortcuts;
    Q_FOREACH (QAction* action, actionCollection()->actions()) {
        if(action->shortcut() == QKeySequence(0)) {
            continue;
        }
        dbgKrita << "shortcut " << action->text() << " " << action->shortcut();
        Q_ASSERT(!existingShortcuts.contains(action->shortcut()));
        existingShortcuts.insert(action->shortcut());
    }
#endif

    configChanged();

    // Make sure the python plugins create their actions in time
    KisPart::instance()->notifyMainWindowIsBeingCreated(this);

    // If we have customized the toolbars, load that first
    setLocalXMLFile(KoResourcePaths::locateLocal("data", "krita5.xmlgui"));
    setXMLFile(":/kxmlgui5/krita5.xmlgui");

    guiFactory()->addClient(this);
    applyActionIconOverridesFromLocalXML();
    connect(guiFactory(), SIGNAL(makingChanges(bool)), SLOT(slotXmlGuiMakingChanges(bool)));

    // Create and plug toolbar list for Settings menu
    QList<QAction *> toolbarList;
    Q_FOREACH (QWidget* it, guiFactory()->containers("ToolBar")) {
        KisToolBar * toolBar = ::qobject_cast<KisToolBar *>(it);
        if (toolBar) {
            KToggleAction* act = new KToggleAction(i18n("Show %1 Toolbar", toolBar->windowTitle()), this);
            actionCollection()->addAction(toolBar->objectName().toUtf8(), act);
            act->setCheckedState(KGuiItem(i18n("Hide %1 Toolbar", toolBar->windowTitle())));
            connect(act, SIGNAL(toggled(bool)), this, SLOT(slotToolbarToggled(bool)));
            act->setChecked(!toolBar->isHidden());
            toolbarList.append(act);
        } else {
            warnUI << "Toolbar list contains a " << it->metaObject()->className() << " which is not a toolbar!";
        }
    }

    plugActionList("toolbarlist", toolbarList);
    d->toolbarList = toolbarList;

    applyToolBarLayout();

    d->viewManager->updateGUI();
    d->viewManager->updateIcons();

    QTimer::singleShot(1000, Qt::CoarseTimer, this, SLOT(checkSanity()));

    {
        using namespace std::placeholders; // For _1 placeholder
        std::function<void (int)> callback(
                    std::bind(&KisMainWindow::switchTab, this, _1));

        d->tabSwitchCompressor.reset(
                    new KisSignalCompressorWithParam<int>(500, callback, KisSignalCompressor::FIRST_INACTIVE));
    }


    if (cfg.readEntry("CanvasOnlyActive", false)) {
        QString currentWorkspace = cfg.readEntry<QString>("CurrentWorkspace", "Default");
        KoResourceServer<KisWorkspaceResource> * rserver = KisResourceServerProvider::instance()->workspaceServer();
        KisWorkspaceResourceSP workspace = rserver->resource("", "", currentWorkspace);
        if (workspace) {
            restoreWorkspace(workspace);
        }
        cfg.writeEntry("CanvasOnlyActive", false);
        menuBar()->setVisible(true);
    }

    this->winId(); // Ensures the native window has been created.

#ifdef Q_OS_ANDROID
    // HACK: This prevents the mainWindow from going beyond the screen with no
    // way to bring it back. Apparently the size doesn't matter here as long as
    // it remains fixed?
    setFixedSize(KisApplication::primaryScreen()->availableGeometry().size());

    QScreen *s = QGuiApplication::primaryScreen();
    s->setOrientationUpdateMask(Qt::LandscapeOrientation|Qt::InvertedLandscapeOrientation|Qt::PortraitOrientation|Qt::InvertedPortraitOrientation);
    connect(s, SIGNAL(orientationChanged(Qt::ScreenOrientation)), this, SLOT(orientationChanged()));

#if KRITA_QT_HAS_ANDROID_QPLATFORMSCREEN_DENSITY_ADJUSTMENT
    // When the screen's UI scale changes, we have to hide and show it to get
    // its contents to update, otherwise it fails to re-render altogether.
    KisAndroidScaling *androidScaling = KisAndroidScaling::instance();
    if (androidScaling) {
        connect(androidScaling,
                &KisAndroidScaling::sigInterfaceScaleChanged,
                this,
                &KisMainWindow::slotFlashWindowHack,
                Qt::QueuedConnection);
    }
#endif

    QAndroidJniObject::callStaticMethod<void>("org/qtproject/qt5/android/QtNative", "setApplicationState", "(I)V", Qt::ApplicationActive);
#endif

    setAcceptDrops(true);
    applyMainWindowSettings(d->windowStateConfig);
}

KisMainWindow::~KisMainWindow()
{
    //    Q_FOREACH (QAction *ac, actionCollection()->actions()) {
    //        QAction *action = qobject_cast<QAction*>(ac);
    //        if (action) {
    //        qDebug() << "<Action"
    //                 << "\n\tname=" << action->objectName()
    //                 << "\n\ticon=" << action->icon().name()
    //                 << "\n\ttext="  << action->text().replace("&", "&amp;")
    //                 << "\n\twhatsThis="  << action->whatsThis()
    //                 << "\n\ttoolTip="  << action->toolTip().replace("<html>", "").replace("</html>", "")
    //                 << "\n\ticonText="  << action->iconText().replace("&", "&amp;")
    //                 << "\n\tshortcut="  << action->shortcut().toString()
    //                 << "\n\tisCheckable="  << QString((action->isChecked() ? "true" : "false"))
    //                 << "\n\tstatusTip=" << action->statusTip()
    //                 << "\n/>\n"   ;
    //        }
    //        else {
    //            dbgKrita << "Got a non-qaction:" << ac->objectName();
    //        }
    //    }

    /**
     * Destructor of KisView accesses KisViewManager is multiple ways,
     * directly and via KoToolManager. Hence we should destroy all the
     * subwindows **before** we actually destroy the view manager.
     *
     * Please note that we cannot just `close()` the subwindows, becasue
     * they are deleted with deleteLater(), which may postpone their
     * destruction till after KisViewManager's death.
     */
    Q_FOREACH (QMdiSubWindow *subwin, d->mdiArea->subWindowList()) {
        if (subwin) {
            (void) subwin->close();
            delete subwin;
        }
    }

    // The doc and view might still exist (this is the case when closing the window)
    KisPart::instance()->removeMainWindow(this);

    delete d->viewManager;
    delete d;

}

QMenu *KisMainWindow::createPopupMenu()
{
    return 0;
}

QUuid KisMainWindow::id() const {
    return d->id;
}

void KisMainWindow::addView(KisView *view, QMdiSubWindow *subWindow)
{
    if (d->activeView == view && !subWindow) return;

    if (d->activeView) {
        d->activeView->disconnect(this);
    }

    // register the newly created view in the input manager
    viewManager()->inputManager()->addTrackedCanvas(view->canvasBase());

    showView(view, subWindow);
    Q_EMIT restoringDone();

//    QTabBar *tabBar = d->findTabBarHACK();
//    Q_FOREACH(QObject *c, tabBar->children()) {
//        if (QWidget *w = qobject_cast<QWidget*>(c)) {
//            w->setAcceptDrops(true);
//        }
//    }
}

void KisMainWindow::notifyChildViewDestroyed(KisView *view)
{
    /**
     * If we are the last view of the window, Qt will not activate another tab
     * before destroying tab/window. In this case we should clear all the dangling
     * pointers manually by setting the current view to null
     */
    viewManager()->inputManager()->removeTrackedCanvas(view->canvasBase());
    if (view->canvasBase() == viewManager()->canvasBase()) {
        viewManager()->setCurrentView(0);
    }
}


// Size only newly opened floating images. Keep session restoration and tabbed
// mode on their existing paths. Qt widget geometry is in logical pixels.
static void krimbleFitNewFloatingImage(QMdiArea *area, QMdiSubWindow *subwin, KisView *view)
{
    if (!area || !subwin || !view || area->viewMode() != QMdiArea::SubWindowView
            || subwin->isMaximized() || subwin->isMinimized()) return;

    KisCanvas2 *canvas = view->canvasBase();
    if (!canvas || !canvas->canvasWidget() || !canvas->coordinatesConverter() || !view->image()) return;
    QWidget *canvasWidget = canvas->canvasWidget();
    const KisCoordinatesConverter *converter = canvas->coordinatesConverter();

    // The initial page-fit factor depends on the provisional viewport; undo
    // it to get the document's native displayed size, not a maximized area.
    const qreal physicalZoom = converter->effectivePhysicalZoom();
    const QRectF imageRect = converter->imageToWidgetTransform().mapRect(QRectF(view->image()->bounds()));
    QSizeF nativeSize = imageRect.size();
    if (std::isfinite(physicalZoom) && physicalZoom > 0.0 && nativeSize.isValid()
            && !nativeSize.isEmpty()) {
        nativeSize /= physicalZoom;
    } else {
        const qreal dpr = qMax<qreal>(1.0, canvasWidget->devicePixelRatioF());
        nativeSize = QSizeF(view->image()->bounds().size()) / dpr;
    }

    // Activate the actual layouts before measuring borders and scrollbars.
    if (subwin->layout()) subwin->layout()->activate();
    if (view->layout()) view->layout()->activate();
    if (view->canvasController() && view->canvasController()->layout()) {
        view->canvasController()->layout()->activate();
    }
    const QRect viewport = area->viewport()->rect();
    QSize chrome = subwin->size() - canvasWidget->size();
    if (canvasWidget->size().isEmpty() || chrome.width() < 0 || chrome.height() < 0) {
        // A canvas can still be awaiting its first layout on Android. Use
        // the existing style metrics rather than counting an empty canvas
        // as a huge frame (which would make the window fill the workspace).
        const int frame = qMax(0, subwin->style()->pixelMetric(QStyle::PM_MdiSubWindowFrameWidth, nullptr, subwin));
        const int title = qMax(0, subwin->style()->pixelMetric(QStyle::PM_TitleBarHeight, nullptr, subwin));
        const int scroll = qMax(0, canvasWidget->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, canvasWidget));
        chrome = QSize(2 * frame + scroll, 2 * frame + title + scroll);
    }
    const QSize minimum = subwin->minimumSizeHint().expandedTo(subwin->minimumSize());
    const auto fitted = KrimbleFloatingImageGeometry::openingSize(
        nativeSize.width(), nativeSize.height(),
        {viewport.width(), viewport.height()}, {chrome.width(), chrome.height()},
        converter->zoomMarginSize(), {minimum.width(), minimum.height()});
    if (fitted.width <= 0 || fitted.height <= 0) return;

    const QSize size(fitted.width, fitted.height);
    const QPoint position(qBound(viewport.left(), subwin->x(), viewport.right() - size.width() + 1),
                          qBound(viewport.top(), subwin->y(), viewport.bottom() - size.height() + 1));
    subwin->setGeometry(QRect(position, size));
}

void KisMainWindow::showView(KisView *imageView, QMdiSubWindow *subwin)
{
    if (imageView && activeView() != imageView) {
        // XXX: find a better way to initialize this!
        imageView->setViewManager(d->viewManager);

        imageView->canvasBase()->setFavoriteResourceManager(d->viewManager->paintOpBox()->favoriteResourcesManager());
        imageView->slotLoadingFinished();

        const bool tabbed = d->mdiArea->viewMode() == QMdiArea::TabbedView;
        const bool newFloatingWindow = !subwin && !tabbed;
        const bool previousDontMaximize = d->mdiArea->testOption(QMdiArea::DontMaximizeSubWindowOnActivation);
        // Qt otherwise inherits maximization when a floating sibling is maximized.
        if (newFloatingWindow) d->mdiArea->setOption(QMdiArea::DontMaximizeSubWindowOnActivation, true);

        if (!subwin) {
            QMdiSubWindow *currentSubWin = d->mdiArea->currentSubWindow();
            const bool shouldMaximize = tabbed && (currentSubWin ? currentSubWin->isMaximized() : true);
            // subwin = d->mdiArea->addSubWindow(imageView);
            // KRIMBLE 2026-12-07 9:45 PM MST ("like dragging or sending ... image windows to the second screen"): Krimble's own
            // image window, which goes to a screen when it is let go over that screen's dot
            {
                KrimbleSubWindow *krimbleSub = new KrimbleSubWindow;
                krimbleSub->setWidget(imageView);
                subwin = d->mdiArea->addSubWindow(krimbleSub);
            }
            if (shouldMaximize) {
                subwin->setWindowState(Qt::WindowMaximized);
            }
        } else {
            subwin->setWidget(imageView);
        }
        imageView->setSubWindow(subwin);
        subwin->setAttribute(Qt::WA_DeleteOnClose, true);
        connect(subwin, SIGNAL(destroyed()), SLOT(updateWindowMenu()));
        if (QMenuBar *bar = menuBar()) {
            if (!bar->property("krimbleCornerGuard").toBool()) {
                bar->setProperty("krimbleCornerGuard", true);
                KrimbleMenuBarFilter *kFilter = new KrimbleMenuBarFilter(bar);
                bar->installEventFilter(kFilter);
                KrimbleMenuBarFilter::hideSettingsMenu(bar);   // 2026-11-07
                Q_FOREACH (QWidget *child, bar->findChildren<QWidget *>()) {
                    if (QByteArray(child->metaObject()->className()).endsWith("ControlLabel")) {
                        KrimbleMenuBarFilter::adopt(child, bar);
                        child->installEventFilter(kFilter);
                    }
                }
                if (QWidget *corner = bar->cornerWidget(Qt::TopLeftCorner)) {
                    if (QByteArray(corner->metaObject()->className()).endsWith("ControlLabel")) {
                        KrimbleMenuBarFilter::adopt(corner, bar);
                        corner->installEventFilter(kFilter);
                    }
                }
            }
        }

        KisConfig cfg(true);
        // subwin->setOption(QMdiSubWindow::RubberBandMove, cfg.readEntry<int>("mdi_rubberband", cfg.useOpenGL()));
        subwin->setOption(QMdiSubWindow::RubberBandMove, cfg.readEntry<int>("mdi_rubberband", krimbleRubberBandDefault(cfg)));
        // subwin->setOption(QMdiSubWindow::RubberBandResize, cfg.readEntry<int>("mdi_rubberband", cfg.useOpenGL()));
        subwin->setOption(QMdiSubWindow::RubberBandResize, cfg.readEntry<int>("mdi_rubberband", krimbleRubberBandDefault(cfg)));
        subwin->setWindowIcon(qApp->windowIcon());
#ifdef Q_OS_ANDROID
        {
            KrimbleMdiTitleStyle *titleStyle = new KrimbleMdiTitleStyle();
            titleStyle->setParent(subwin);
            subwin->setStyle(titleStyle);
        }
#endif

#ifdef Q_OS_MACOS
        connect(subwin, SIGNAL(destroyed()), SLOT(updateSubwindowFlags()));
        updateSubwindowFlags();
#endif

        if (newFloatingWindow) {
            imageView->show();
            subwin->showNormal();
        } else if (tabbed && d->mdiArea->subWindowList().size() == 1) {
            imageView->showMaximized();
        } else {
            imageView->show();
        }

        /**
         * Hack alert!
         *
         * Here we explicitly request KoToolManager to Q_EMIT all the tool
         * activation signals, to reinitialize the tool options docker.
         *
         * That is needed due to a design flaw we have in the
         * initialization procedure.  The tool in the KoToolManager is
         * initialized in KisView::setViewManager() calls, which
         * happens early enough. During this call the tool manager
         * requests KoCanvasControllerWidget to Q_EMIT the signal to
         * update the widgets in the tool docker. *But* at that moment
         * of time the view is not yet connected to the main window,
         * because it happens in KisViewManager::setCurrentView a bit
         * later. This fact makes the widgets updating signals be lost
         * and never reach the tool docker.
         *
         * So here we just explicitly call the tool activation stub.
         */

        KoToolManager::instance()->initializeCurrentToolForCanvas();

        // No, no, no: do not try to call this _before_ the show() has
        // been called on the view; only when that has happened is the
        // opengl context active, and very bad things happen if we tell
        // the dockers to update themselves with a view if the opengl
        // context is not active.
        QPointer<QMdiSubWindow> floatingWindow(subwin);
        QPointer<KisView> floatingView(imageView);
        QPointer<QMdiArea> floatingArea(d->mdiArea);
        setActiveView(imageView);

        if (newFloatingWindow && floatingArea) {
            if (floatingWindow && floatingView) {
                krimbleFitNewFloatingImage(floatingArea.data(), floatingWindow.data(), floatingView.data());
            }
            floatingArea->setOption(QMdiArea::DontMaximizeSubWindowOnActivation, previousDontMaximize);
        }

        updateWindowMenu();
    } else {
        unsetActiveView();
    }
}

void KisMainWindow::slotPreferences()
{
    std::optional<KisDlgPreferences::PageDesc>page = std::nullopt;

    KisAction* action = d->actionManager()->actionByName("options_configure");
    QVariant data  = action->data();
    if (data.userType() == QMetaType::QVariantList) {
        // Reset the data first
        action->setData(QVariant());
        QList<QVariant> list = data.toList();

        Q_ASSERT(list.length() == 2);
        Q_ASSERT(list[0].userType() == QMetaType::Int);
        Q_ASSERT(list[1].userType() == QMetaType::Int);

        KisDlgPreferences::Page p = (KisDlgPreferences::Page)list[0].toInt();
        int t = list[1].toInt();
        page = KisDlgPreferences::PageDesc{p, t};
    }

    QScopedPointer<KisDlgPreferences> dlgPreferences(new KisDlgPreferences(this));

    if (dlgPreferences->editPreferences(page)) {
        KisConfigNotifier::instance()->notifyConfigChanged();
        KisConfigNotifier::instance()->notifyPixelGridModeChanged();
        KisImageConfigNotifier::instance()->notifyConfigChanged();

        // XXX: should this be changed for the views in other windows as well?
        Q_FOREACH (QPointer<KisView> koview, KisPart::instance()->views()) {
            KisViewManager *view = qobject_cast<KisViewManager*>(koview);
            if (view) {
                // Update the settings for all nodes -- they don't query
                // KisConfig directly because they need the settings during
                // compositing, and they don't connect to the config notifier
                // because nodes are not QObjects (because only one base class
                // can be a QObject).
                KisNode* node = dynamic_cast<KisNode*>(view->image()->rootLayer().data());
                if (node) {
                    node->updateSettings();
                }
            }

        }
        updateWindowMenu();

        d->viewManager->showHideScrollbars();
    }
}

// PaletteChange and icon refresh can synchronously destroy/reparent widgets.
// Snapshot guards before issuing those notifications, rather than retaining
// raw child pointers across an event callback.
static void krimbleRefreshThemeWidgets(QWidget *root, const QPalette &palette, bool reloadIcons)
{
    QList<QPointer<QWidget>> widgets;
    if (root) widgets.append(QPointer<QWidget>(root));
    while (!widgets.isEmpty()) {
        const QPointer<QWidget> widget = widgets.takeFirst();
        if (!widget) continue;
        for (QObject *child : widget->children()) {
            if (QWidget *childWidget = qobject_cast<QWidget *>(child)) {
                widgets.append(QPointer<QWidget>(childWidget));
            }
        }
        if (reloadIcons) {
            KisIconUtils::updateIconCommon(widget.data());
        } else {
            widget->setPalette(palette);
        }
    }
}

void KisMainWindow::updateTheme()
{
    QPointer<KisMainWindow> self(this);
    const QPalette palette = qApp->palette();
#ifdef Q_OS_ANDROID
    KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME action icons begin"));
#endif
    // Updating an action icon can notify code that replaces actions.
    QList<QPointer<QAction>> actions;
    for (QAction *action : actionCollection()->actions()) actions.append(QPointer<QAction>(action));
    for (const QPointer<QAction> &action : actions) {
        if (!self) return;
        if (action) KisIconUtils::updateIcon(action.data());
    }

    if (!self) return;
    if (QPointer<QMdiArea> mdi = d->mdiArea) {
        QList<QPointer<QMdiSubWindow>> windows;
        for (QMdiSubWindow *window : mdi->subWindowList()) windows.append(QPointer<QMdiSubWindow>(window));
#ifdef Q_OS_ANDROID
        KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME mdi palette begin: %1 subwindows").arg(windows.size()));
#endif
        mdi->setPalette(palette);
        for (const QPointer<QMdiSubWindow> &window : windows) {
            if (!self) return;
            if (!window) continue;
            window->setPalette(palette);
            if (!self) return;
            if (!window) continue;
            if (KisView *view = qobject_cast<KisView *>(window->widget())) {
                view->slotThemeChanged(palette);
            }
        }
    }

    if (!self) return;
    customizeTabBar();

    if (!self) return;
#ifdef Q_OS_ANDROID
    KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME toolbar palettes begin"));
#endif
    QList<QPointer<KisToolBar>> bars;
    for (KisToolBar *bar : toolBars()) bars.append(QPointer<KisToolBar>(bar));
    for (const QPointer<KisToolBar> &bar : bars) {
        if (!self) return;
        if (bar) krimbleRefreshThemeWidgets(bar.data(), palette, false);
    }
}

void KisMainWindow::slotThemeChanged()
{
    QPointer<KisMainWindow> self(this);
    KConfigGroup group(KSharedConfig::openConfig(), "theme");
#ifndef Q_OS_HAIKU
#ifdef Q_OS_ANDROID
    // The queued notification may be delivered after another action was
    // checked, but before that action has actually applied its palette.
    const QString appliedTheme = d->themeManager->appliedThemeName();
#else
    const QString appliedTheme = d->themeManager->currentThemeName();
#endif
    if (group.readEntry("Theme", "") == appliedTheme) return;

    // save the applied theme instantly
    group.writeEntry("Theme", appliedTheme);
#endif
#ifdef Q_OS_ANDROID
    KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME main window refresh begin"));
#endif
    // Guard the entire top-level list before any view refresh dispatch.
    QList<QPointer<QWidget>> topLevelWidgets;
    for (QWidget *widget : qApp->topLevelWidgets()) topLevelWidgets.append(QPointer<QWidget>(widget));
    updateTheme();
    if (!self) return;

    // Make the other top level windows update as well.
    for (const QPointer<QWidget> &topLevelWidget : topLevelWidgets) {
        if (!self) return;
        // Skip the current window, stale objects and hidden popups.
        if (!topLevelWidget || topLevelWidget.data() == self.data() || topLevelWidget->isHidden()) continue;
        QPointer<KisMainWindow> topLevelMainWindow = qobject_cast<KisMainWindow *>(topLevelWidget.data());
        if (topLevelMainWindow) {
            topLevelMainWindow->updateTheme();
            if (topLevelMainWindow) Q_EMIT topLevelMainWindow->themeChanged();
        } else {
            krimbleRefreshThemeWidgets(topLevelWidget.data(), qApp->palette(), true);
        }
    }

    if (!self) return;
    applyActionIconOverridesFromLocalXML();
    if (!self) return;
#ifdef Q_OS_ANDROID
    KisUsageLogger::log(QStringLiteral("KRIMBLE-THEME main window refresh complete"));
#endif
    Q_EMIT themeChanged();
}

void KisMainWindow::customizeTabBar()
{
    QTabBar *tabBar = d->findTabBarHACK();
    if (!tabBar) return;

    tabBar->setElideMode(Qt::ElideRight);
    tabBar->setExpanding(true);
    tabBar->setAcceptDrops(true);
    tabBar->setChangeCurrentOnDrag(true);
#ifdef Q_OS_ANDROID
    const int iconSize = qBound(20, QFontMetrics(tabBar->font()).height() + 3, 24);
    tabBar->setIconSize(QSize(iconSize, iconSize));
#endif

    // update MDI area theme
    // Tab close button override
    // just switch this icon out for all OSs so it is easier to see
    QString closeButtonImageUrl;
    QString closeButtonHoverColor;
    if (KisIconUtils::useDarkIcons()) {
        closeButtonImageUrl = QStringLiteral(":/dark_close-tab.svg");
        closeButtonHoverColor = QStringLiteral("lightcoral");
    } else {
        closeButtonImageUrl = QStringLiteral(":/light_close-tab.svg");
        closeButtonHoverColor = QStringLiteral("darkred");
    }
    // 2026-11-30 12:40 MST (.86, Cat Grey, George's value from the regular Ps: #A5A5A5 picked on the X of the document tab)
    if (qApp->property("krimbleCharcoalTheme").toBool()) closeButtonImageUrl = QStringLiteral(":/krimble_close-tab-catgrey.svg");
    // Krimble 2026-12-01 (George, .85 c66ebcb: "8. This version still has a scribble instead of an X to close windows. Fix it.
    // Put in an X."): the X files above are 16 units, blown up about 5 times on the phone and smeared out of shape. The same X,
    // same colors, drawn at 128 so it stays sharp. Same on .85 and .86.
    if (closeButtonImageUrl == QStringLiteral(":/dark_close-tab.svg")) closeButtonImageUrl = QStringLiteral(":/krimble_close-tab-x-dark.svg");
    else if (closeButtonImageUrl == QStringLiteral(":/light_close-tab.svg")) closeButtonImageUrl = QStringLiteral(":/krimble_close-tab-x-light.svg");
    else if (closeButtonImageUrl == QStringLiteral(":/krimble_close-tab-catgrey.svg")) closeButtonImageUrl = QStringLiteral(":/krimble_close-tab-x-catgrey.svg");
    // Krimble 2026-12-05 11:28 PM MST (George: "And the title tab areas of the image tabs is a bit tall."): the 3 of padding over
    // the tab's X is gone; the 26-unit X plus that padding set the tab's height. Old sheet line: "padding-top: 3px;" under
    // QTabBar::close-button.
    QString tabStyleSheet = QStringLiteral(R"(
            QTabBar::tab {
                padding-left: 7px;
            }
            QTabBar::close-button {
                image: url(%1);
            }
            QTabBar::close-button:hover {
                background-color: %2;
            }
            QTabBar::close-button:pressed {
                background-color: red;
            }

            QHeaderView::section {
                padding: 7px;
            }

           )")
           .arg(closeButtonImageUrl, closeButtonHoverColor);


#ifdef Q_OS_ANDROID
    tabStyleSheet += QStringLiteral("\nQTabBar::tab { padding-top: 0px; padding-bottom: 0px; }\n"
                                    "QTabBar::close-button { width: 26px; height: 26px; }\n");
#endif
    if (tabBar->styleSheet() != tabStyleSheet) tabBar->setStyleSheet(tabStyleSheet);
}

bool KisMainWindow::canvasDetached() const
{
    return centralWidget() != d->widgetStack;
}

void KisMainWindow::setCanvasDetached(bool detach)
{
#ifdef Q_OS_ANDROID
    if (detach) {
        QMessageBox::warning(this, i18nc("@title:window", "Krimble"),
                             "Detach Canvas is unsupported on Android");
    }
#else
    if (detach == canvasDetached()) return;

    QWidget *outgoingWidget = centralWidget() ? takeCentralWidget() : nullptr;
    QWidget *incomingWidget = d->canvasWindow->swapMainWidget(outgoingWidget);

    if (incomingWidget) {
        setCentralWidget(incomingWidget);
    }

    if (detach) {
        d->canvasWindow->show();
    } else {
        d->canvasWindow->hide();
    }
    d->toggleDetachCanvas->setChecked(detach);
#endif
}

QWidget * KisMainWindow::canvasWindow() const
{
    return d->canvasWindow;
}

void KisMainWindow::clearRecentFiles()
{
    KisRecentFilesManager::instance()->clear();
}

void KisMainWindow::removeRecentFile(QString url)
{
    KisRecentFilesManager::instance()->remove(QUrl::fromLocalFile(url));
}

void KisMainWindow::slotUpdateSaveActionTitle(const QString &documentPath)
{
    const QString fileName = QFileInfo(documentPath).fileName();

    if (!fileName.isEmpty()) {
        d->saveAction->setToolTip(i18n("Save as %1", fileName));
    }
    else {
        d->saveAction->setToolTip(i18n("Save"));
    }
}

void KisMainWindow::slotUpdateReadWriteMode(bool readWrite)
{
    Q_UNUSED(readWrite);
    d->actionManager()->updateGUI();
}

KisView *KisMainWindow::activeView() const
{
    if (d->activeView) {
        return d->activeView;
    }
    return 0;
}

bool KisMainWindow::openDocument(const QString &path, OpenFlags flags)
{
    {
        // Krimble 2026-11-23: a file that can hold text layers gets the bundled fonts before it is read, so its text is laid out with them
        static const QStringList krimbleTextFormats = {QStringLiteral("kra"), QStringLiteral("krz"), QStringLiteral("ora"), QStringLiteral("psd"),
                                                       QStringLiteral("svg"), QStringLiteral("svgz"), QStringLiteral("pdf"), QStringLiteral("tif"), QStringLiteral("tiff")};
        if (krimbleTextFormats.contains(QFileInfo(path).suffix().toLower())) krimbleEnsureBundledFonts();
    }
    ScopedWidgetDisabler disabler(d->welcomePage->dropFrameBorder);
    QApplication::processEvents(); // make UI more responsive

    if (!QFile(path).exists()) {
        if (!(flags & BatchMode)) {
            QMessageBox::critical(qApp->activeWindow(), i18nc("@title:window", "Krimble"), i18n("The file %1 does not exist.", path));
        }
        KisRecentFilesManager::instance()->remove(QUrl::fromLocalFile(path)); //remove the file from the recent-opened-file-list
        return false;
    }
    return openDocumentInternal(path, flags);
}

bool KisMainWindow::openDocumentInternal(const QString &path, OpenFlags flags)
{
    if (!QFile(path).exists()) {
        qWarning() << "KisMainWindow::openDocumentInternal. Could not open:" << path;
        return false;
    }

    KisDocument *newdoc = KisPart::instance()->createDocument();

    if (flags & BatchMode) {
        newdoc->setFileBatchMode(true);
    }

    d->firstTime = true;
    connect(newdoc, SIGNAL(completed()), this, SLOT(slotLoadCompleted()));
    connect(newdoc, SIGNAL(canceled(QString)), this, SLOT(slotLoadCanceled(QString)));

    KisDocument::OpenFlags openFlags = KisDocument::None;
    // XXX: Why this duplication of OpenFlags...
    if (flags & RecoveryFile) {
        openFlags |= KisDocument::RecoveryFile;
    }

    bool openRet = !(flags & Import) ? newdoc->openPath(path, openFlags) : newdoc->importDocument(path);

    if (!openRet) {
        delete newdoc;
        return false;
    }

    KisPart::instance()->addDocument(newdoc);

    // Try to determine whether this was an unnamed autosave
    if (flags & RecoveryFile &&
            (   path.startsWith(QDir::tempPath())
                || path.startsWith(QDir::homePath())
                ) &&
            (      QFileInfo(path).fileName().startsWith(".krita")
                   || QFileInfo(path).fileName().startsWith("krita")
                   )
            )
    {
        QString path = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
        if (!QFileInfo(path).exists()) {
            path = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
        }
        newdoc->setPath(path + "/" + newdoc->objectName() + ".kra");
    }

    return true;
}

void KisMainWindow::showDocument(KisDocument *document) {
    Q_FOREACH(QMdiSubWindow *subwindow, d->mdiArea->subWindowList()) {
        KisView *view = qobject_cast<KisView*>(subwindow->widget());
        KIS_SAFE_ASSERT_RECOVER_NOOP(view);

        if (view) {
            if (view->document() == document) {
                setActiveSubWindow(subwindow);
                return;
            }
        }
    }

    addViewAndNotifyLoadingCompleted(document);
}

// KRIMBLE 2026-11-30 (George: "Ok. Do that."): KRIMBLE-VIEW lines in Show Krimble Log, to catch the blurry, turned image on open
static void krimbleLogView(const QString &where, QWidget *window, KisView *view)
{
    QString line = QStringLiteral("KRIMBLE-VIEW %1 | window %2 x %3 visible %4")
            .arg(where).arg(window ? window->width() : -1).arg(window ? window->height() : -1).arg(window && window->isVisible() ? 1 : 0);
    KisCanvas2 *canvas = view ? view->canvasBase() : nullptr;
    if (canvas && canvas->coordinatesConverter()) {
        const KisCoordinatesConverter *c = canvas->coordinatesConverter();
        const QWidget *cw = canvas->canvasWidget();
        const QSizeF cs = c->getCanvasWidgetSize();
        line += QStringLiteral(" | canvas widget %1 x %2 visible %3 dpr %4 | view size %5 x %6")
                .arg(cw ? cw->width() : -1).arg(cw ? cw->height() : -1).arg(cw && cw->isVisible() ? 1 : 0).arg(cw ? cw->devicePixelRatioF() : 0.0)
                .arg(cs.width()).arg(cs.height());
        line += QStringLiteral(" | zoom %1% mode %2 effective %3 | rotation %4 | mirror x %5 y %6")
                .arg(c->zoomInPercent()).arg(int(c->zoomMode())).arg(c->effectiveZoom())
                .arg(c->rotationAngle()).arg(c->xAxisMirrored() ? 1 : 0).arg(c->yAxisMirrored() ? 1 : 0);
        KisImageSP image = view->image().toStrongRef();
        line += QStringLiteral(" | detail level %1").arg(image ? image->currentLevelOfDetail() : -1);
    } else {
        line += QStringLiteral(" | no canvas");
    }
    KisUsageLogger::log(line);
}

KisView* KisMainWindow::addViewAndNotifyLoadingCompleted(KisDocument *document,
                                                         QMdiSubWindow *subWindow)
{
    showWelcomeScreen(false); // see workaround in function header

    KisView *view = KisPart::instance()->createView(document, d->viewManager, this);
    addView(view, subWindow);

    Q_EMIT guiLoadingFinished();
    krimbleLogView(QStringLiteral("image open, view added"), this, view);   // KRIMBLE 2026-11-30 (George: "Ok. Do that."): KRIMBLE-VIEW lines in Show Krimble Log, to catch the blurry, turned image on open

#ifdef Q_OS_ANDROID
    // HACK: When opening documents on Android, the main window sometimes fails
    // to update until the application is shunted to the background and brought
    // back or the menu bar is fiddled with. Flickering the window fixes this.
    // Having a docker that uses QML somehow also fixes this, so this hack is
    // gone again in 5.3 with the introduction of the text properties docker.
    // UNHACK: But not on Xiaomi devices! There flickering the window makes it
    // sorta exit fullscreen, adding black bars at the top and bottom. Just
    // opening a document seems to work fine on these devices though, it delays
    // for a moment then displays fine, so just skip this there I guess.
    if (!KisAndroidUtils::looksLikeXiaomiDevice()) {
        slotFlashWindowHack();
    }
#endif

    return view;
}

QStringList KisMainWindow::showOpenFileDialog(bool isImporting)
{
    KoFileDialog dialog(this, KoFileDialog::ImportFiles, "OpenDocument");
    dialog.setDefaultDir(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));
    dialog.setMimeTypeFilters(KisImportExportManager::supportedMimeTypes(KisImportExportManager::Import));
    dialog.setCaption(isImporting ? i18n("Import Images") : i18n("Open Images"));

    QStringList filenames = dialog.filenames();
    filenames.sort();

    return filenames;
}

// Separate from openDocument to handle async loading (remote URLs)
void KisMainWindow::slotLoadCompleted()
{
    KisDocument *newdoc = qobject_cast<KisDocument*>(sender());
    if (newdoc && newdoc->image()) {
        addViewAndNotifyLoadingCompleted(newdoc);

        disconnect(newdoc, SIGNAL(completed()), this, SLOT(slotLoadCompleted()));
        disconnect(newdoc, SIGNAL(canceled(QString)), this, SLOT(slotLoadCanceled(QString)));

        Q_EMIT loadCompleted();
    }
}

void KisMainWindow::slotLoadCanceled(const QString &errMsg)
{
    KisUsageLogger::log(QString("Loading canceled: %1.").arg(errMsg));
    KisDocument* doc = qobject_cast<KisDocument*>(sender());
    Q_ASSERT(doc);
    disconnect(doc, SIGNAL(completed()), this, SLOT(slotLoadCompleted()));
    disconnect(doc, SIGNAL(canceled(QString)), this, SLOT(slotLoadCanceled(QString)));
}

void KisMainWindow::slotSaveCanceled(const QString &errMsg)
{
    if (!errMsg.isEmpty()) {   // empty when cancelled by user
        KisUsageLogger::log(QString("Saving cancelled. Error:").arg(errMsg));
        QMessageBox::critical(this, i18nc("@title:window", "Krimble"), errMsg);
    }
    else {
        KisUsageLogger::log(QString("Saving cancelled by the user."));
    }
    slotSaveCompleted();
}

void KisMainWindow::slotSaveCompleted()
{
    KisUsageLogger::log(QString("Saving Completed"));
    KisDocument* doc = qobject_cast<KisDocument*>(sender());
    if (doc) {
        disconnect(doc, SIGNAL(completed()), this, SLOT(slotSaveCompleted()));
        disconnect(doc, SIGNAL(canceled(QString)), this, SLOT(slotSaveCanceled(QString)));
    }

    if (d->deferredClosingEvent) {
        KXmlGuiWindow::closeEvent(d->deferredClosingEvent);
    }
}

bool KisMainWindow::hackIsSaving() const
{
    std::unique_lock<QMutex> l(d->savingEntryMutex, std::try_to_lock);
    return !l.owns_lock();
}

bool KisMainWindow::installBundle(const QString &fileName) const
{
    QFileInfo from(fileName);
    QFileInfo to(QStringLiteral("%1/%2").arg(KoResourcePaths::getAppDataLocation(), from.fileName()));
    if (to.exists()) {
        QFile::remove(to.canonicalFilePath());
    }
    return QFile::copy(fileName, to.absoluteFilePath());
}

QImage KisMainWindow::layoutThumbnail()
{
    int size = 256;
    qreal scale = qreal(size)/qreal(qMax(geometry().width(), geometry().height()));
    QImage layoutThumbnail = QImage(qRound(geometry().width()*scale), qRound(geometry().height()*scale), QImage::Format_ARGB32);
    QPainter gc(&layoutThumbnail);
    gc.fillRect(0, 0, layoutThumbnail.width(), layoutThumbnail.height(), this->palette().dark());

    Q_FOREACH(const QObject *child, children()) {
        if (child->isWidgetType()) {
            const QWidget *w = static_cast<const QWidget *>(child);

            if (w->isVisible() && !w->property("_kis_excludeFromLayoutThumbnail").toBool()) {
                QRect wRect = QRectF(w->geometry().x()*scale
                                     , w->geometry().y()*scale
                                     , w->geometry().width()*scale
                                     , w->geometry().height()*scale
                                     ).toRect();

                wRect = wRect.intersected(layoutThumbnail.rect().adjusted(-1, -1, -1, -1));

                gc.setBrush(this->palette().window());
                if (w == d->widgetStack) {
                    gc.setBrush(d->mdiArea->background());
                }
                gc.setPen(this->palette().windowText().color());
                gc.drawRect(wRect);
            }
        }
    }
    gc.end();
    return layoutThumbnail;
}

bool KisMainWindow::saveDocument(KisDocument *document, bool saveas, bool isExporting, bool isAdvancedExporting )
{
    if (!document) {
        return true;
    }

    /**
     * Make sure that we cannot enter this method twice!
     *
     * The lower level functions may call processEvents() so
     * double-entry is quite possible to achieve. Here we try to lock
     * the mutex, and if it is failed, just cancel saving.
     */
    std::unique_lock<QMutex> l(d->savingEntryMutex, std::try_to_lock);
    if (!l.owns_lock()) return false;

    // no busy wait for saving because it is dangerous!
    KisDelayedSaveDialog dlg(document->image(), KisDelayedSaveDialog::SaveDialog, 0, this);
    dlg.blockIfImageIsBusy();

    if (dlg.result() == KisDelayedSaveDialog::Rejected) {
        return false;
    }
    else if (dlg.result() == KisDelayedSaveDialog::Ignored) {
        QMessageBox::critical(qApp->activeWindow(),
                              i18nc("@title:window", "Krimble"),
                              i18n("You are saving a file while the image is "
                                   "still rendering. The saved file may be "
                                   "incomplete or corrupted.\n\n"
                                   "Please select a location where the original "
                                   "file will not be overridden!"));


        saveas = true;
    }

    if (document->isRecovered()) {
        saveas = true;
    }

    if (document->path().isEmpty()) {
        saveas = true;
    }

    QFile target(document->path());
    if (!target.exists()) { // Possible when file is moved/unmounted during Krimble session.
        saveas = true;
    }

    connect(document, SIGNAL(completed()), this, SLOT(slotSaveCompleted()));
    connect(document, SIGNAL(canceled(QString)), this, SLOT(slotSaveCanceled(QString)));

    QByteArray nativeFormat = document->nativeFormatMimeType();
    QByteArray oldMimeFormat = document->mimeType();

    QUrl suggestedURL = QUrl::fromLocalFile(document->path());

    QStringList mimeFilter = KisImportExportManager::supportedMimeTypes(KisImportExportManager::Export);

    mimeFilter = KisImportExportManager::supportedMimeTypes(KisImportExportManager::Export);
    if (!mimeFilter.contains(oldMimeFormat)) {
        dbgUI << "KisMainWindow::saveDocument no export filter for" << oldMimeFormat;

        // --- don't setOutputMimeType in case the user cancels the Save As
        // dialog and then tries to just plain Save ---

        // suggest a different filename extension (yes, we fortunately don't all live in a world of magic :))
        QString suggestedFilename = QFileInfo(suggestedURL.toLocalFile()).completeBaseName();

        if (!suggestedFilename.isEmpty()) {  // ".kra" looks strange for a name
            suggestedFilename = suggestedFilename + "." + KisMimeDatabase::suffixesForMimeType(KIS_MIME_TYPE).first();
            suggestedURL = suggestedURL.adjusted(QUrl::RemoveFilename);
            suggestedURL.setPath(suggestedURL.path() + suggestedFilename);
        }

        // force the user to choose outputMimeType
        saveas = true;
    }

    bool ret = false;

    if (document->path().isEmpty() || isExporting || saveas) {
        // if you're just File/Save As'ing to change filter options you
        // don't want to be reminded about overwriting files etc.
        bool justChangingFilterOptions = false;

        KoFileDialog dialog(this, KoFileDialog::SaveFile, "SaveAs");
        dialog.setCaption(isExporting ? i18n("Exporting") : i18n("Saving As"));

        //qDebug() << ">>>>>" << isExporting << d->lastExportLocation << d->lastExportedFormat << QString::fromLatin1(document->mimeType());

        if (isExporting && !d->lastExportLocation.isEmpty() && !d->lastExportLocation.contains(QDir::tempPath())) {

            // Use the location where we last exported to, if it's set, as the opening location for the file dialog
            QString proposedPath = QFileInfo(d->lastExportLocation).absolutePath();
            // If the document doesn't have a filename yet, use the title
            QString proposedFileName = suggestedURL.isEmpty() ? document->documentInfo()->aboutInfo("title") :  QFileInfo(suggestedURL.toLocalFile()).completeBaseName();
            // Use the last mimetype we exported to by default
            QString proposedMimeType =  d->lastExportedFormat.isEmpty() ? "" : d->lastExportedFormat;
            QString proposedExtension = KisMimeDatabase::suffixesForMimeType(proposedMimeType).first().remove("*,");

            // Set the default dir: this overrides the one loaded from the config file, since we're exporting and the lastExportLocation is not empty
            dialog.setDefaultDir(proposedPath + "/" + proposedFileName + "." + proposedExtension, true);
            dialog.setMimeTypeFilters(mimeFilter, proposedMimeType);
        }
        else { 
            //This section only runs when the user haven't exported yet during the session, behavior set in the File Handling, Default MimeType setting.
            KisConfig cfg(true);
            QByteArray default_mime_type = cfg.exportMimeType(false).toUtf8();
            QString proposedMimeType = QString::fromLatin1(default_mime_type);

            // Get the last used location for saving
            KConfigGroup group =  KSharedConfig::openConfig()->group("File Dialogs");
            QString proposedPath = group.readEntry("SaveAs", "");
            // if that is empty, get the last used location for loading
            if (proposedPath.isEmpty()) {
                proposedPath = group.readEntry("OpenDocument", "");
            }
            // If that is empty, too, use the Pictures location.
            if (proposedPath.isEmpty()) {
                proposedPath = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
            }
            // But only use that if the suggestedUrl, that is, the document's own url is empty, otherwise
            // open the location where the document currently is.

            //For if the user picked All Files Supported as the default, where there would not be an extension
            if(default_mime_type == "all/mime"){
                dialog.setDefaultDir(suggestedURL.isEmpty() ? proposedPath : proposedPath + "/" + QFileInfo(suggestedURL.toLocalFile()).completeBaseName(), true);
            }

            if (default_mime_type != "all/mime" && !default_mime_type.isEmpty()) {
                QString proposedExtension = KisMimeDatabase::suffixesForMimeType(proposedMimeType).first().remove("*,");
                //This line is responsible for setting filename, which also manipulates filters.
                dialog.setDefaultDir(suggestedURL.isEmpty() ? proposedPath :  proposedPath + "/" + QFileInfo(suggestedURL.toLocalFile()).completeBaseName() + "." + proposedExtension, true);
            }

            if (!isExporting) {
                // If Saving, use the document's mimetype, or if that is empty, kra, which is the safest.
                dialog.setDefaultDir(suggestedURL.isEmpty() ? proposedPath : suggestedURL.toLocalFile(), true);
                default_mime_type = document->mimeType().isEmpty() ? nativeFormat : document->mimeType();
            }
            dialog.setMimeTypeFilters(mimeFilter, QString::fromLatin1(default_mime_type));
        }

        QString newFilePath = dialog.filename();

        bool bOk = true;
        if (newFilePath.isEmpty()) {
            bOk = false;
        }

        if (bOk) {
            if (document->documentInfo()->aboutInfo("title") == i18n("Unnamed")) {
                QString fn = newFilePath;
                QFileInfo info(fn);
                document->documentInfo()->setAboutInfo("title", info.completeBaseName());
            }

            QByteArray outputFormat = nativeFormat;

            QString outputFormatString = KisMimeDatabase::mimeTypeForFile(newFilePath, false);
            outputFormat = outputFormatString.toLatin1();


            if (!isExporting) {
                justChangingFilterOptions = (newFilePath == document->path()) && (outputFormat == document->mimeType());
            }
            else {
                QString path = QFileInfo(d->lastExportLocation).absolutePath();
                QString filename = QFileInfo(document->path()).completeBaseName();
                justChangingFilterOptions = (QFileInfo(newFilePath).absolutePath() == path)
                        && (QFileInfo(newFilePath).completeBaseName() == filename)
                        && (outputFormat == d->lastExportedFormat);
            }

            bool wantToSave = true;

            // don't change this line unless you know what you're doing :)
            if (!justChangingFilterOptions) {
                if (!document->isNativeFormat(outputFormat))
                    wantToSave = true;
            }

            if (wantToSave) {
                if (!isExporting) {  // Save As
                    ret = document->saveAs(newFilePath, outputFormat, true);
                    if (ret) {
                        dbgUI << "Successful Save As!";
                        KisPart::instance()->queueAddRecentURLToAllMainWindowsOnFileSaved(QUrl::fromLocalFile(newFilePath));
                    } else {
                        dbgUI << "Failed Save As!";

                    }
                }
                else { // Export
                    ret = document->exportDocument(newFilePath, outputFormat, isAdvancedExporting, true);
                    if (ret) {
                        d->lastExportLocation = newFilePath;
                        d->lastExportedFormat = outputFormat;
                    }
                }

            }   // if (wantToSave)  {
            else
                ret = false;
        }   // if (bOk) {
        else
            ret = false;
    } else { // saving
        // We cannot "export" into the currently
        // opened document. We are not Gimp.
        KIS_ASSERT_RECOVER_NOOP(!isExporting);

        // be sure document has the correct outputMimeType!
        if (document->isModified()) {
            ret = document->save(true, 0);
        }

        if (!ret) {
            dbgUI << "Failed Save!";
        }
    }

    return ret;
}

void KisMainWindow::undo()
{
    if (activeView()) {
        activeView()->document()->undoStack()->undo();
    }
}

void KisMainWindow::redo()
{
    if (activeView()) {
        activeView()->document()->undoStack()->redo();
    }
}

// Krimble (1.0.73 test, "It relaunched on switch again"): the log showed Android asked Krimble to finish (onDestroy, isFinishing=true)
// right after it went to the background, and Krita then ends its own process when its window closes. On Android, a Back press
// that nothing in the window uses makes Qt close the window, which quits the app. A Back press that reaches the main window now
// moves Krimble to the background (as Home does) and leaves it running.
void KisMainWindow::keyPressEvent(QKeyEvent *e)
{
#ifdef Q_OS_ANDROID
    if (e->key() == Qt::Key_Back) {
        e->accept();
        return;
    }
#endif
    KXmlGuiWindow::keyPressEvent(e);
}

void KisMainWindow::keyReleaseEvent(QKeyEvent *e)
{
#ifdef Q_OS_ANDROID
    if (e->key() == Qt::Key_Back) {
        e->accept();
        QAndroidJniObject activity = QtAndroid::androidActivity();
        if (activity.isValid()) {
            QAndroidJniEnvironment env;
            activity.callMethod<jboolean>("moveTaskToBack", "(Z)Z", jboolean(true));
            if (env->ExceptionCheck()) env->ExceptionClear();
        }
        return;
    }
#endif
    KXmlGuiWindow::keyReleaseEvent(e);
}

void KisMainWindow::closeEvent(QCloseEvent *e)
{
    if (hackIsSaving()) {
        e->setAccepted(false);
        return;
    }

    // KRIMBLE 2026-12-07 9:45 PM MST (virtual screens start empty and hold what is sent to them): every screen's panels and
    // images are put back on screen 1 before the layout is saved, so nothing is saved hidden
    if (QWidget *krimbleDots = findChild<QWidget *>(QStringLiteral("krimbleScreenDots"))) {
        krimbleDots->setProperty("krimbleGatherAll", true);
    }

    if (!KisPart::instance()->closingSession()) {
        QAction *action= d->viewManager->actionCollection()->action("view_show_canvas_only");
        if ((action) && (action->isChecked())) {
            action->setChecked(false);
        }

        // Save session when last window is closed
        if (KisPart::instance()->mainwindowCount() == 1) {
            bool closeAllowed = KisPart::instance()->closeSession();

            if (!closeAllowed) {
                e->setAccepted(false);
                return;
            }
        }
    }

    d->mdiArea->closeAllSubWindows();

    QList<QMdiSubWindow*> childrenList = d->mdiArea->subWindowList();

    if (childrenList.isEmpty()) {
        // TODO: that assignment looks really suspicious, because `e`
        // is destroyed right after the exit of this function
        d->deferredClosingEvent = e;
        d->canvasWindow->close();
    } else {
        e->setAccepted(false);
    }
}

void KisMainWindow::saveWindowSettings()
{
    KSharedConfigPtr config =  KSharedConfig::openConfig();

    if (d->windowSizeDirty ) {
        dbgUI << "KisMainWindow::saveWindowSettings";
        KConfigGroup group = d->windowStateConfig;
        KWindowConfig::saveWindowSize(windowHandle(), group);
        config->sync();
        d->windowSizeDirty = false;
    }

    if (!d->activeView || d->activeView->document()) {

        // Save toolbar position into the config file of the app, under the doc's component name
        KConfigGroup group = d->windowStateConfig;
        saveMainWindowSettings(group);

        // Save state of dock widgets
        for (auto i = d->dockWidgetsMap.constBegin(); i != d->dockWidgetsMap.constEnd(); ++i) {
            if (i.value() && i.value()->widget()) {
                KConfigGroup dockGroup = group.group(QString("DockWidget ") + i.key());
                dockGroup.writeEntry("Locked", i.value()->property("Locked").toBool());
                dockGroup.writeEntry("DockArea", (int) dockWidgetArea(i.value()));
                dockGroup.writeEntry("xPosition", (int) i.value()->widget()->x());
                dockGroup.writeEntry("yPosition", (int) i.value()->widget()->y());

                dockGroup.writeEntry("width", (int) i.value()->widget()->width());
                dockGroup.writeEntry("height", (int) i.value()->widget()->height());
            }
        }

    }

    KSharedConfig::openConfig()->sync();
    resetAutoSaveSettings(); // Don't let KisKMainWindow override the good stuff we wrote down

}

void KisMainWindow::resizeEvent(QResizeEvent * e)
{
    d->windowSizeDirty = true;
    KXmlGuiWindow::resizeEvent(e);
#ifdef Q_OS_ANDROID
    static_cast<KrimbleScreenStack *>(d->widgetStack)->placeDots();
#endif
}


void KisMainWindow::dragMoveEvent(QDragMoveEvent *event)
{
    dragMove(event);
    event->accept();
}

void KisMainWindow::dragLeaveEvent(QDragLeaveEvent *event)
{
    dragLeave();
    event->accept();
}

bool KisMainWindow::windowsLayoutSavingAllowed() const
{
    QAction *action= d->viewManager->actionCollection()->action("view_show_canvas_only");
    return !action || !action->isChecked();
}

void KisMainWindow::showEvent(QShowEvent *event)
{
    // we're here because, we need to make sure everything (dockers, toolbars etc) is loaded and ready before
    // we can hide it.
    if (!event->spontaneous()) {
        setMainWindowLayoutForCurrentMainWidget(d->widgetStack->currentIndex(), false);
    }
#ifdef Q_OS_ANDROID
    KisAndroidDonations *androidDonations = KisAndroidDonations::instance();
    if (androidDonations && androidDonations->isShowDonationManagementDialogPending()) {
        QTimer::singleShot(0, this, &KisMainWindow::slotShowDonationManagementDialog);
    }
#endif
    return KXmlGuiWindow::showEvent(event);
}

void KisMainWindow::setMainWindowLayoutForCurrentMainWidget(int widgetIndex, bool widgetIndexChanged)
{

    if (widgetIndex == 0) {
        if (widgetIndexChanged) {
            /// save the state of the window which existed up-to now (this is before we stop auto-saving).
            ///
            /// saving should happen if the call s has come from a real state change, but not from
            /// on-startup initialization

            if (d->mdiArea->subWindowList().isEmpty()) {
                /**
                 * When closing the latest subwindow we should restore the
                 * canvas-only mode to save stuff properly
                 */
                saveWindowState(true);
            } else {
                saveMainWindowSettings(d->windowStateConfig);
            }
        }
        adjustLayoutForWelcomePage();
    }
    else {
        setAutoSaveSettings(d->windowStateConfig, false);
        statusBar()->setVisible(KisConfig(true).showStatusBar());
    }

    QList<QAction *> actions = d->dockWidgetMenu->menu()->actions();
    actions.append(toolBarMenuAction()->menu()->actions());
    for (QAction *action : actions) {
        if (action) {
            action->setEnabled(widgetIndex);
        }
    }
}

void KisMainWindow::adjustLayoutForWelcomePage()
{
    // This makes sure we don't save window state when we're in welcome page mode, because all the dockers
    // etc are hidden while the user is here.
    resetAutoSaveSettings();

    toggleDockersVisibility(false, true);
    if (statusBar()) {
        statusBar()->hide();
    }
    QList<QToolBar *> toolbars = findChildren<QToolBar *>();
    for (QToolBar *toolbar : toolbars) {
        if (toolbar->objectName() != "mainToolBar") {
            toolbar->hide();
        }
    }
}

void KisMainWindow::setActiveView(KisView* view)
{
    d->activeView = view;
    krimbleApplyXmlGuiLabels(this);

    if (d->undoActionsUpdateManager) {
        d->undoActionsUpdateManager->setCurrentDocument(view ? view->document() : 0);
    }

    d->viewManager->setCurrentView(view);

    d->activeViewConnections.clear();
    d->activeViewConnections.addConnection(view->document(),
                                           SIGNAL(sigPathChanged(QString)),
                                           this, SLOT(slotUpdateSaveActionTitle(QString)));
    slotUpdateSaveActionTitle(view->document()->path());
    d->activeViewConnections.addConnection(view->document(),
                                           SIGNAL(sigReadWriteChanged(bool)),
                                           this, SLOT(slotUpdateReadWriteMode(bool)));
    slotUpdateReadWriteMode(view->document()->isReadWrite());

    KisWindowLayoutManager::instance()->activeDocumentChanged(view->document());

    Q_EMIT activeViewChanged();
}

void KisMainWindow::unsetActiveView()
{
    d->activeViewConnections.clear();
    slotUpdateSaveActionTitle(QString());
    slotUpdateReadWriteMode(false);
}

void KisMainWindow::dragMove(QDragMoveEvent * event)
{
    QTabBar *tabBar = d->findTabBarHACK();

    if (!tabBar && d->mdiArea->viewMode() == QMdiArea::TabbedView) {
        qWarning() << "WARNING!!! Cannot find QTabBar in the main window! Looks like Qt has changed behavior. Drag & Drop between multiple tabs might not work properly (tabs will not switch automatically)!";
    }

    if (tabBar && tabBar->isVisible()) {
        QPoint pos = tabBar->mapFromGlobal(mapToGlobal(event->pos()));
        if (tabBar->rect().contains(pos)) {
            const int tabIndex = tabBar->tabAt(pos);

            if (tabIndex >= 0 && tabBar->currentIndex() != tabIndex) {
                d->tabSwitchCompressor->start(tabIndex);
            }
        } else if (d->tabSwitchCompressor->isActive()) {
            d->tabSwitchCompressor->stop();
        }
    }
}

void KisMainWindow::dragLeave()
{
    if (d->tabSwitchCompressor->isActive()) {
        d->tabSwitchCompressor->stop();
    }
}


void KisMainWindow::switchTab(int index)
{
    QTabBar *tabBar = d->findTabBarHACK();
    if (!tabBar) return;

    tabBar->setCurrentIndex(index);
}

void KisMainWindow::showWelcomeScreen(bool show)
{
    const int currentIndex = show ? 0 : 1;
    if (d->widgetStack->currentIndex() != currentIndex) {
        setUpdatesEnabled(false);
        // These have to be done in different sequence to avoid graphical
        // layout glitch during the switch.
        if (show) {
            setMainWindowLayoutForCurrentMainWidget(currentIndex, true);
            d->widgetStack->setCurrentIndex(currentIndex);
        } else {
            d->widgetStack->setCurrentIndex(currentIndex);
            setMainWindowLayoutForCurrentMainWidget(currentIndex, true);
        }
        setUpdatesEnabled(true);
    }
}

void KisMainWindow::slotFileNew()
{
    KisDlgCreateNewDocument* dlg = new KisDlgCreateNewDocument(this);
    dlg->exec();
    dlg->deleteLater();
}

void KisMainWindow::slotImportFile()
{
    dbgUI << "slotImportFile()";
    slotFileOpen(true);
}


void KisMainWindow::slotFileOpen(bool isImporting)
{
    const QStringList urls = showOpenFileDialog(isImporting);

    if (urls.isEmpty())
        return;

    Q_FOREACH (const QString& url, urls) {

        if (!url.isEmpty()) {
            OpenFlags flags = isImporting ? Import : None;
            bool res = openDocument(url, flags);
            if (!res) {
                warnKrita << "Loading" << url << "failed";
            }
        }
    }
}

// File > Open as Layers...: pick several files; the first opens as the image and every other file is added to it as a layer
// (George, Nov 28 2026: "So you select multiple files to open and instead of separate files they open as layers in one file?")
void KisMainWindow::slotFileOpenAsLayers()
{
    const QStringList urls = showOpenFileDialog(false);
    if (urls.isEmpty()) return;
    if (!openDocument(urls.first(), None)) {
        warnKrita << "Loading" << urls.first() << "failed";
        return;
    }
    KisViewManager *manager = viewManager();
    if (!manager || !manager->image()) return;
    for (int i = 1; i < urls.size(); ++i) {
        if (urls.at(i).isEmpty()) continue;
        new KisImportCatcher(urls.at(i), manager, QStringLiteral("KisPaintLayer"));
    }
    if (manager->canvasBase()) manager->canvasBase()->updateCanvas();
}

void KisMainWindow::slotFileOpenRecent(const QUrl &url)
{
    (void) openDocument(url.toLocalFile(), None);
}

void KisMainWindow::slotFileRevert()
{
    KisView *view = activeView();
    if (!view || !view->document()) return;
    KisDocument *doc = view->document();
    const QString path = doc->path();
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        QMessageBox::information(this, i18n("Revert"), i18n("This picture has not been saved yet, so there is no saved file to go back to."));
        return;
    }
    if (doc->isModified()) {
        const QMessageBox::StandardButton answer = QMessageBox::question(this, i18n("Revert"),
            i18n("Go back to the saved file? All changes made since the last save will be lost."), QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer != QMessageBox::Yes) return;
    }
    doc->setModified(false);   // so that closing it does not ask to save
    view->closeView();
    // opened again once the closing has finished (opening at once could find the old picture still open and just switch to it)
    QTimer::singleShot(200, this, [this, path]() { openDocument(path, None); });
}

void KisMainWindow::slotFileSave()
{
    if (saveDocument(d->activeView->document(), false, false,false)) {
        Q_EMIT documentSaved();
    }
}

void KisMainWindow::slotChangeInterfaceScale()
{
#if defined(Q_OS_ANDROID) && KRITA_QT_HAS_ANDROID_QPLATFORMSCREEN_DENSITY_ADJUSTMENT
    KisAndroidScaling *androidScaling = KisAndroidScaling::instance();
    if (androidScaling) {
        androidScaling->showDialog();
    }
#endif
}

void KisMainWindow::slotFileSaveAs()
{
    if (saveDocument(d->activeView->document(), true, false,false)) {
        Q_EMIT documentSaved();
    }
}

void KisMainWindow::slotExportFile()
{
    if (saveDocument(d->activeView->document(), true, true,false)) {
        Q_EMIT documentSaved();
    }
}
void KisMainWindow::slotExportAdvance()
{
    if (saveDocument(d->activeView->document(), true, true,true)) {
        Q_EMIT documentSaved();
    }
}

void KisMainWindow::slotShowSessionManager() {
    KisPart::instance()->showSessionManager();
}

#ifdef Q_OS_ANDROID
void KisMainWindow::slotShowDonationManagementDialog()
{
    // Don't show the donation management dialog on top of another dialog
    // that may have triggered a donation flow, such as the bundle manager.
    QWidget *win = qApp->activeWindow();
    if (win && !qobject_cast<KisMainWindow *>(win) && (win->isModal() || win->windowModality() != Qt::NonModal)) {
        return;
    }

    // We don't use `exec` here because the purchase stuff runs in Android's
    // event loop, so it's legitimately possible that we get hit by another
    // request to show the donation management dialog while it's already up
    // and it's more convenient for the dialog to handle the deduplication.
    QString objectName = QStringLiteral("kisdonationmanagementdialog");
    KisDonationManagementDialog *dlg = findChild<KisDonationManagementDialog *>(objectName, Qt::FindDirectChildrenOnly);
    if (dlg) {
        dlg->reshow();
    } else {
        dlg = new KisDonationManagementDialog(this);

        QAction *action = actionCollection()->action("manage_supporter_bundles");
        if (action) {
            connect(dlg, &KisDonationManagementDialog::sigShowSupporterBundles, action, &QAction::trigger);
        }

        dlg->setAttribute(Qt::WA_DeleteOnClose);
        dlg->setObjectName(objectName);
        dlg->show();
    }
}

void KisMainWindow::slotFlashWindowHack()
{
    if (!d->flashWindowHackInProgress) {
        d->flashWindowHackInProgress = true;
        QTimer::singleShot(0, this, [this] {
            krimbleLogView(QStringLiteral("Android hide-and-show, before hide"), this, activeView());   // KRIMBLE 2026-11-30 (George: "Ok. Do that."): KRIMBLE-VIEW lines in Show Krimble Log, to catch the blurry, turned image on open
            hide();
            QTimer::singleShot(0, this, [this] {
                show();
                krimbleLogView(QStringLiteral("Android hide-and-show, after show"), this, activeView());
                d->flashWindowHackInProgress = false;
            });
        });
    }
}
#endif

KoCanvasResourceProvider *KisMainWindow::resourceManager() const
{
    return d->viewManager->canvasResourceProvider()->resourceManager();
}

int KisMainWindow::viewCount() const
{
    return d->mdiArea->subWindowList().size();
}

const KConfigGroup &KisMainWindow::windowStateConfig() const
{
    return d->windowStateConfig;
}

void KisMainWindow::saveWindowState(bool restoreNormalState)
{
    // We don't need to save welcome page's layout
    if (d->widgetStack->currentIndex() == 0) {
        // TODO(sh_zam): We should still save position/geometry, right?
        return;
    }

    if (restoreNormalState) {
        QAction *showCanvasOnly = d->viewManager->actionCollection()->action("view_show_canvas_only");

        if (showCanvasOnly && showCanvasOnly->isChecked()) {
            showCanvasOnly->setChecked(false);
        }

        d->windowStateConfig.writeEntry("ko_geometry", saveGeometry().toBase64());
        d->windowStateConfig.writeEntry("State", saveState().toBase64());

        // if the dockers are hidden at this time, save their state.
        if (!d->toggleDockers->isChecked()) {
            restoreState(d->dockerStateBeforeHiding);
        }

        statusBar()->setVisible(true);
        menuBar()->setVisible(true);

        saveWindowSettings();

    } else {
        saveMainWindowSettings(d->windowStateConfig);
    }

}

bool KisMainWindow::restoreWorkspaceState(const QByteArray &state)
{
    QByteArray oldState = saveState();
    const bool showTitlebars = KisConfig(false).showDockerTitleBars();

    // needed because otherwise the layout isn't correctly restored in some situations
    Q_FOREACH (QDockWidget *dock, dockWidgets()) {
        if (dock) {
            dock->setProperty("Locked", false); // Unlock invisible dockers
            dock->toggleViewAction()->setEnabled(true);
            dock->hide();
            if (dock->titleBarWidget() && !dock->titleBarWidget()->inherits("KisUtilityTitleBar")) {
                dock->titleBarWidget()->setVisible(showTitlebars);
            }
        }
    }

    bool success = KXmlGuiWindow::restoreState(state);
#ifdef Q_OS_ANDROID
    if (success) krimbleTabStackedSides(this);   // Dec 11, 2026, 6:01 PM MST: a stacked workspace opens as tabs on mobile
#endif

    if (!success) {
        KXmlGuiWindow::restoreState(oldState);
        Q_FOREACH (QDockWidget *dock, dockWidgets()) {
            if (dock->titleBarWidget() && !dock->titleBarWidget()->inherits("KisUtilityTitleBar")) {
                dock->titleBarWidget()->setVisible(showTitlebars || dock->isFloating());
            }
        }
        return false;
    }
    return success;
}

void KisMainWindow::restoreWorkspace()
{
    QString md5 = sender()->property("md5").toString();
    KoResourceServer<KisWorkspaceResource> *rserver = KisResourceServerProvider::instance()->workspaceServer();
    KoResourceSP resource = rserver->resource(md5, "", "");
    if (resource) {
        restoreWorkspace(resource);
    }
    else {
        qWarning() << "Could not retrieve resource for" << md5;
    }
}

void KisMainWindow::openCommandBar()
{
    QList<KisKActionCollection *> actionCollections;

    auto clients = guiFactory()->clients();
    int actionsCount = 0;
    for (const KisKXMLGUIClient *c : clients) {
        if (!c) {
            continue;
        }
        if (auto collection = c->actionCollection()) {
            actionCollections.append(collection);
            actionsCount += collection->count();
        }
    }

    if (activeKisView()) {
        KisKActionCollection *layerActionCollection = new KisKActionCollection(0, "layeractions (disposable)");
        layerActionCollection->setComponentDisplayName(i18n("Layers/Masks"));
        KisNodeActivationActionCreatorVisitor v(layerActionCollection, viewManager()->nodeManager());
        activeKisView()->image()->rootLayer()->accept(v);
        actionCollections.append(layerActionCollection);
        actionsCount += layerActionCollection->count();
    }

    d->commandBar->updateBar(actionCollections, actionsCount);

    // The following line is needed to work around input method not working
    // on Windows.
    // See https://bugs.kde.org/show_bug.cgi?id=395598
    // and https://bugs.kde.org/show_bug.cgi?id=438122
    d->commandBar->activateWindow();

    // The following line is present in Kate's version and was ported over
    // but I am sceptical of its use. I worry that it may subtly cause other
    // issues, and since the command bar appears to work fine without it, I
    // believe it may be better to leave it out.  -- Alvin
    // centralWidget()->setFocusProxy(d->commandBar);
}

void KisMainWindow::slotStoragesWarning(const QString &/*location*/)
{
    QString warning;
    if (!checkActiveBundlesAvailable()) {
        warning = i18n("You don't have any resource bundles enabled.");
    }

    if (!checkPaintOpAvailable()) {
        warning += i18n("\nThere are no brush presets available. Please enable a bundle that has presets before continuing.\n");
        QMessageBox::critical(this, i18nc("@title:window", "Krimble"), warning);

        QAction *action = actionCollection()->action("manage_bundles");
        if (action) {
            action->trigger();
        }
    }


}

bool KisMainWindow::restoreWorkspace(KoResourceSP res)
{
    KisWorkspaceResourceSP workspace = res.dynamicCast<KisWorkspaceResource>();

    bool success = restoreWorkspaceState(workspace->dockerState());

    if (success && d->mdiArea->subWindowList().isEmpty()) {
        toggleDockersVisibility(false, true);
    }

    const bool showTitlebars = KisConfig(false).showDockerTitleBars();
    Q_FOREACH (QDockWidget *dock, dockWidgets()) {
        if (dock->titleBarWidget() && !dock->titleBarWidget()->inherits("KisUtilityTitleBar")) {
            dock->titleBarWidget()->setVisible(showTitlebars || dock->isFloating());
        }
    }

    if (activeKisView()) {
        activeKisView()->resourceProvider()->notifyLoadingWorkspace(workspace);
    }

    d->viewManager->notifyWorkspaceLoaded();

    return success;
}

QByteArray KisMainWindow::borrowWorkspace(KisMainWindow *other)
{
    QByteArray currentWorkspace = saveState();

    if (!d->workspaceBorrowedBy.isNull()) {
        if (other->id() == d->workspaceBorrowedBy) {
            // We're swapping our original workspace back
            d->workspaceBorrowedBy = QUuid();
            return currentWorkspace;
        } else {
            // Get our original workspace back before swapping with a third window
            KisMainWindow *borrower = KisPart::instance()->windowById(d->workspaceBorrowedBy);
            if (borrower) {
                QByteArray originalLayout = borrower->borrowWorkspace(this);
                borrower->restoreWorkspaceState(currentWorkspace);

                d->workspaceBorrowedBy = other->id();
                return originalLayout;
            }
        }
    }

    d->workspaceBorrowedBy = other->id();
    return currentWorkspace;
}

void KisMainWindow::swapWorkspaces(KisMainWindow *a, KisMainWindow *b)
{
    QByteArray workspaceA = a->borrowWorkspace(b);
    QByteArray workspaceB = b->borrowWorkspace(a);

    a->restoreWorkspaceState(workspaceB);
    b->restoreWorkspaceState(workspaceA);
}

KisViewManager *KisMainWindow::viewManager() const
{
    return d->viewManager;
}

void KisMainWindow::slotDocumentInfo()
{
    if (!d->activeView->document())
        return;

    KoDocumentInfo *docInfo = d->activeView->document()->documentInfo();

    if (!docInfo)
        return;

    KoDocumentInfoDlg *dlg = d->activeView->document()->createDocumentInfoDialog(this, docInfo);

    if (dlg->exec()) {
        if (dlg->isDocumentSaved()) {
            d->activeView->document()->setModified(false);
        } else {
            d->activeView->document()->setModified(true);
        }
    }

    delete dlg;
}

bool KisMainWindow::slotFileCloseAll()
{
    Q_FOREACH (QMdiSubWindow *subwin, d->mdiArea->subWindowList()) {
        if (subwin) {
            if(!subwin->close())
                return false;
        }
    }

    return true;
}

void KisMainWindow::slotFileQuit()
{
    // Do not close while KisMainWindow has the savingEntryMutex locked, bug409395.
    // After the background saving job is initiated, KisDocument blocks closing
    // while it saves itself.
    if (hackIsSaving()) {
        return;
    }
    KisPart::instance()->closeSession();
}

void KisMainWindow::importAnimation()
{
    if (!activeView()) return;

    KisDocument *document = activeView()->document();
    if (!document) return;

    KisDlgImportImageSequence dlg(this, document);

    if (dlg.exec() == QDialog::Accepted) {
        QStringList files = dlg.files();
        int firstFrame = dlg.firstFrame();
        int step = dlg.step();
        bool startFrom1 = dlg.startFrom1();
        bool autoAddHoldframes = dlg.autoAddHoldframes();


        KoUpdaterPtr updater =
                !document->fileBatchMode() ? viewManager()->createUnthreadedUpdater(i18n("Import frames")) : 0;
        KisAnimationImporter importer(document->image(), updater);
        int isAscending = dlg.isAscending();
        KisImportExportErrorCode status = importer.import(files, firstFrame, step, autoAddHoldframes, startFrom1, isAscending);  // modify here, add a flag

        if (!status.isOk() && !status.isInternalError()) {
            QString msg = status.errorMessage();
            if (!msg.isEmpty())
                QMessageBox::critical(qApp->activeWindow(), i18nc("@title:window", "Krimble"), i18n("Could not finish import animation:\n%1", msg));
        }
        activeView()->canvasBase()->refetchDataFromImage();
    }
}

void KisMainWindow::importVideoAnimation()
{
    // Importing video requires ffmpeg, which is not available on Android.
#ifndef Q_OS_ANDROID
    KisDocument *document;
    KisDlgImportVideoAnimation dlg(this, activeView());

    if (dlg.exec() == QDialog::Accepted) {
        const QTemporaryDir outputLocation(QDir::tempPath() + QDir::separator() + "krita" + QDir::separator() + "import_files");
        RenderedFrames renderedFrames = dlg.renderFrames(QDir(outputLocation.path()));
        dbgFile << "Frames rendered to directory: " << outputLocation.path();
        QStringList documentInfoList = dlg.documentInfo();

        if (renderedFrames.isEmpty()) return;
        
        dbgFile << "Animation Import options: " << documentInfoList;

        int firstFrame = 0;
        const int step = documentInfoList[0].toInt();
        const int fps = documentInfoList[1].toInt();
        const int totalFrames = renderedFrames.framesNeedRelocation() ? (renderedFrames.renderedFrameTargetTimes.last() + 1) : renderedFrames.size() * step;
        const QString name = QFileInfo(documentInfoList[3]).fileName();
        const bool useCurrentDocument = documentInfoList[4].toInt();
        bool useDocumentColorSpace = false;

        if ( useCurrentDocument ) {
            document = activeView()->document();

            dbgFile << "Current frames:" << document->image()->animationInterface()->totalLength() << "total frames:" << totalFrames;
            if ( document->image()->animationInterface()->totalLength() < totalFrames ) {
                document->image()->animationInterface()->setDocumentRangeStartFrame(0);
                document->image()->animationInterface()->setDocumentRangeEndFrame(totalFrames);
            }
        } else {
            const int width = documentInfoList[5].toInt();
            const int height = documentInfoList[6].toInt();
            const double resolution = documentInfoList[7].toDouble();

            const QString colorModel = documentInfoList[8];
            const QString colorDepth = documentInfoList[9];
            const QString profile = documentInfoList[10];
            useDocumentColorSpace = profile != "Default";

            document = KisPart::instance()->createDocument();
            document->setObjectName(name);

            KisPart::instance()->addDocument(document, false);
            const KoColorSpace *cs = KoColorSpaceRegistry::instance()->colorSpace(colorModel, colorDepth, profile);
            Q_ASSERT(cs);

            QColor qc(Qt::white);
            qc.setAlpha(0);
            KoColor bgColor(qc, cs);

            if (!document->newImage(name, width, height, cs, bgColor, KisConfig::RASTER_LAYER, 1, "", double(resolution / 72) )) {
                QMessageBox::critical(qApp->activeWindow(), i18nc("@title:window", "Krimble"), i18n("Failed to create new document. Animation import aborted."));
                return;
            }

            document->image()->animationInterface()->setFramerate(fps);
            document->image()->animationInterface()->setDocumentRangeStartFrame(0);
            document->image()->animationInterface()->setDocumentRangeEndFrame(totalFrames);

            this->showDocument(document);
        }

        KoUpdaterPtr updater =
                !document->fileBatchMode() ? viewManager()->createUnthreadedUpdater(i18n("Import frames")) : 0;
        KisAnimationImporter importer(document->image(), updater);
        KisImportExportErrorCode status = importer.import(renderedFrames.renderedFrameFiles, firstFrame, step, false, false, 0, useDocumentColorSpace, renderedFrames.renderedFrameTargetTimes);

        if (!status.isOk() && !status.isInternalError()) {
            QString msg = status.errorMessage();
            if (!msg.isEmpty())
                QMessageBox::critical(qApp->activeWindow(), i18nc("@title:window", "Krimble"), i18n("Could not finish import animation:\n%1", msg));
        }

        activeView()->canvasBase()->refetchDataFromImage();
        document->image()->refreshGraphAsync();
        document->image()->waitForDone();

    }
#endif
}

void KisMainWindow::renderAnimation()
{
    if (!activeView()) return;

    KisImageSP image = viewManager()->image();

    if (!image) return;
    if (!image->animationInterface()->hasAnimation()) return;

    KisDocument *doc = viewManager()->document();

    KisDlgAnimationRenderer dlgAnimationRenderer(doc, viewManager()->mainWindow());
    dlgAnimationRenderer.setCaption(i18n("Render Animation"));
    if (dlgAnimationRenderer.exec() == QDialog::Accepted) {
        KisAnimationRenderingOptions encoderOptions = dlgAnimationRenderer.getEncoderOptions();
        KisAnimationRender::render(doc, viewManager(), encoderOptions);
    }
}

void KisMainWindow::renderAnimationAgain()
{
    if (!activeView()) return;

    KisImageSP image = viewManager()->image();

    if (!image) return;
    if (!image->animationInterface()->hasAnimation()) return;

    KisDocument *doc = viewManager()->document();

    KisConfig cfg(true);

    KisPropertiesConfigurationSP settings = cfg.exportConfiguration("ANIMATION_EXPORT");

    KisAnimationRenderingOptions encoderOptions;
    encoderOptions.fromProperties(settings);

    KisAnimationRender::render(doc, viewManager(), encoderOptions);
}

void KisMainWindow::slotConfigureToolbars()
{
    saveWindowState();
    KisKEditToolBar edit(factory(), this);
    connect(&edit, SIGNAL(newToolBarConfig()), this, SLOT(slotNewToolbarConfig()));
    (void) edit.exec();
    applyToolBarLayout();
}

void KisMainWindow::slotResetConfigurations()
{
    KisApplication *kisApp = static_cast<KisApplication*>(qApp);
    kisApp->askResetConfig();
}

void KisMainWindow::slotNewToolbarConfig()
{
    applyMainWindowSettings(d->windowStateConfig);

    KisKXMLGUIFactory *factory = guiFactory();
    Q_UNUSED(factory);

    // Check if there's an active view
    if (!d->activeView)
        return;

    plugActionList("toolbarlist", d->toolbarList);

    /**
     * First we should apply icon overrides, and only after that we
     * should update the layout, since the function checks for the
     * presence of the icons in the action.
     */
    applyActionIconOverridesFromLocalXML();
    applyToolBarLayout();
}

void KisMainWindow::slotToolbarToggled(bool toggle)
{
    //dbgUI <<"KisMainWindow::slotToolbarToggled" << sender()->name() <<" toggle=" << true;
    // The action (sender) and the toolbar have the same name
    KisToolBar * bar = toolBar(sender()->objectName());
    if (bar) {
        if (toggle) {
            bar->show();
        }
        else {
            bar->hide();
        }

        if (d->activeView && d->activeView->document()) {
            saveWindowState();
        }
    } else
        warnUI << "slotToolbarToggled : Toolbar " << sender()->objectName() << " not found!";
}

void KisMainWindow::viewFullscreen(bool fullScreen)
{
#ifdef Q_OS_ANDROID
    // Full-screening on Android applies to the entire application, not this
    // window in particular. Qt tries to paper over that matter, but it causes
    // some pretty horrid flickering when the main window gets hidden. We just
    // talk to the Android interface directly to get around that.
    KisAndroidUtils::setFullScreen(fullScreen);
    d->fullScreenMode->setChecked(fullScreen);
#else
    KisConfig cfg(false);
    cfg.setFullscreenMode(fullScreen);

    if (fullScreen) {
        setWindowState(windowState() | Qt::WindowFullScreen);   // set
    } else {
        setWindowState(windowState() & ~Qt::WindowFullScreen);   // reset
    }
    d->fullScreenMode->setChecked(isFullScreen());
#endif
}

QDockWidget* KisMainWindow::createDockWidget(KoDockFactoryBase* factory)
{
    if (!factory) return nullptr;
    const QString panelId = factory->id();
    const bool showTitlebars = KisConfig(false).showDockerTitleBars();

    // The stable factory ID, not the translated title or visibility, owns the
    // instance. A QPointer clears automatically if the widget is destroyed.
    if (QDockWidget *existing = d->dockWidgetsMap.value(panelId).data()) return existing;
    if (d->dockWidgetsCreating.contains(panelId)) return nullptr;
    if (QDockWidget *existing = findChild<QDockWidget*>(panelId, Qt::FindDirectChildrenOnly)) {
        d->dockWidgetsMap.insert(panelId, QPointer<QDockWidget>(existing));
        return existing;
    }
    d->dockWidgetsCreating.insert(panelId);
    QDockWidget *dockWidget = factory->createDockWidget();
    d->dockWidgetsCreating.remove(panelId);
    if (!dockWidget) {
        warnKrita << "Could not create docker for" << panelId;
        return nullptr;
    }
    // Publish the live instance before docking, reparenting, showing or
    // applying layout: those steps can synchronously deliver UI events.
    d->dockWidgetsMap.insert(panelId, QPointer<QDockWidget>(dockWidget));
    {
        KAcceleratorManager::setNoAccel(dockWidget);

        KoDockWidgetTitleBar *titleBar = dynamic_cast<KoDockWidgetTitleBar*>(dockWidget->titleBarWidget());

        // Check if the dock widget is supposed to be collapsible
        if (!dockWidget->titleBarWidget()) {
            titleBar = new KoDockWidgetTitleBar(dockWidget);
            dockWidget->setTitleBarWidget(titleBar);
        }
        if (titleBar) {
            titleBar->setFont(KisUiFont::dockFont());
        }

        if (dockWidget->titleBarWidget() && !dockWidget->titleBarWidget()->inherits("KisUtilityTitleBar")) {
            dockWidget->titleBarWidget()->setVisible(KisConfig(true).showDockerTitleBars());
        }

        dockWidget->setObjectName(factory->id());
        dockWidget->setParent(this);
        if (!showTitlebars) {
            if (dockWidget->titleBarWidget() && !dockWidget->titleBarWidget()->inherits("KisUtilityTitleBar")) {
                dockWidget->titleBarWidget()->setVisible(false);
            }
            dockWidget->setFeatures(QDockWidget::NoDockWidgetFeatures);
        }
        if (dockWidget->widget() && dockWidget->widget()->layout()) {
            // if (factory->id() == QLatin1String("ColorSelectorNg")) dockWidget->widget()->layout()->setContentsMargins(1, 1, 1, 1);
            // 2026-11-29 (build 83 list 13 and 20, George: "massive margins I never asked for around the toolbox in every aspect, every
            // theme."): the toolbox keeps no inner margin (design rule: toolbox none), like Color Lab keeps 1
            if (factory->id() == QLatin1String("ColorSelectorNg")) dockWidget->widget()->layout()->setContentsMargins(1, 1, 1, 1);
            else if (factory->id() == QLatin1String("ToolBox")) dockWidget->widget()->layout()->setContentsMargins(0, 0, 0, 0);
            else dockWidget->widget()->layout()->setContentsMargins(8, 6, 8, 6);
        }

        Qt::DockWidgetArea side = Qt::RightDockWidgetArea;
        bool visible = true;

        switch (factory->defaultDockPosition()) {
        case KoDockFactoryBase::DockTornOff:
            dockWidget->setFloating(true); // position nicely?
            break;
        case KoDockFactoryBase::DockTop:
            side = Qt::TopDockWidgetArea; break;
        case KoDockFactoryBase::DockLeft:
            side = Qt::LeftDockWidgetArea; break;
        case KoDockFactoryBase::DockBottom:
            side = Qt::BottomDockWidgetArea; break;
        case KoDockFactoryBase::DockRight:
            side = Qt::RightDockWidgetArea; break;
        case KoDockFactoryBase::DockMinimized:
        default:
            side = Qt::RightDockWidgetArea;
            visible = false;
        }

        KConfigGroup group = d->windowStateConfig.group("DockWidget " + factory->id());
        side = static_cast<Qt::DockWidgetArea>(group.readEntry("DockArea", static_cast<int>(side)));
        if (side == Qt::NoDockWidgetArea) side = Qt::RightDockWidgetArea;

        addDockWidget(side, dockWidget);
        if (!visible) {
            dockWidget->hide();
        } else {
            krimbleTabIntoSide(this, dockWidget, side);   // Dec 11, 2026 ("We need to just pull the stacking feature."): a newly opened panel is a tab, not stacked
        }

        bool locked = false;
        if (titleBar && locked) {
            titleBar->setLocked(true);
        }
        else if ( dockWidget->titleBarWidget()->inherits("KisUtilityTitleBar") && locked){
            KisUtilityTitleBar *utilityTitleBar = dynamic_cast<KisUtilityTitleBar*>(dockWidget->titleBarWidget());
            utilityTitleBar->setLocked(true);
        }

#ifdef Q_OS_ANDROID
        dockWidget->installEventFilter(new KisDockedSizeTracker(dockWidget));
        auto *dockTolerance = new KrimbleDockTolerance(this, dockWidget);
        dockWidget->installEventFilter(dockTolerance);
        if (QWidget *title = dockWidget->titleBarWidget()) title->installEventFilter(dockTolerance);
        if (dockWidget->objectName() == QLatin1String("PresetDocker") || dockWidget->windowTitle() == QLatin1String("Brushes")) {
            dockWidget->setProperty("krimbleUserOpened", false);
            connect(dockWidget->toggleViewAction(), &QAction::triggered, dockWidget, [dockWidget](bool on) {
                dockWidget->setProperty("krimbleUserOpened", on);
            });
            connect(dockWidget, &QDockWidget::visibilityChanged, dockWidget, [dockWidget](bool visible) {
                if (visible) {
                    // a moment later: the menu action's "triggered" comes right after the panel is shown
                    QTimer::singleShot(0, dockWidget, [dockWidget]() {
                        if (!dockWidget->property("krimbleUserOpened").toBool() && dockWidget->isVisible()) dockWidget->hide();
                    });
                } else if (dockWidget->isHidden()) {
                    dockWidget->setProperty("krimbleUserOpened", false);
                }
            });
        }
        connect(dockWidget, &QDockWidget::topLevelChanged, this, [this, dockWidget](bool floating) {
            dockWidget->setAllowedAreas(Qt::AllDockWidgetAreas);

            if (false && !floating && dockWidget->isVisible() && !dockWidget->property("krimbleAttaching").toBool()) {
                const QVariant floatingCenter = dockWidget->property("krimbleFloatingCenter");
                if (floatingCenter.isValid()) {
                    krimbleAttachDockWhereItIs(this, dockWidget, floatingCenter.toPoint());
                }
            }

            if (QWidget *bar = dockWidget->titleBarWidget()) {
                if (QLayout *barLayout = bar->layout()) {
                    const int extra = 0;
                    QMargins margins = barLayout->contentsMargins();
                    const bool padded = bar->property("krimbleTitlePadded").toBool();
                    if (floating && !padded) {
                        margins.setTop(margins.top() + extra);
                        margins.setBottom(margins.bottom() + extra);
                        barLayout->setContentsMargins(margins);
                        bar->setProperty("krimbleTitlePadded", true);
                    } else if (!floating && padded) {
                        margins.setTop(margins.top() - extra);
                        margins.setBottom(margins.bottom() - extra);
                        barLayout->setContentsMargins(margins);
                        bar->setProperty("krimbleTitlePadded", false);
                    }
                }
            }

            if (QWidget *content = dockWidget->widget()) {
                QLayout *contentLayout = content->layout();
                if (floating) {
                    if (!dockWidget->property("krimbleContentMin").isValid()) {
                        dockWidget->setProperty("krimbleContentMin", content->minimumSize());
                        dockWidget->setProperty("krimbleLayoutConstraint",
                                                contentLayout ? int(contentLayout->sizeConstraint()) : int(QLayout::SetDefaultConstraint));
                    }
                    if (contentLayout) {
                        contentLayout->setSizeConstraint(QLayout::SetNoConstraint);
                    }
                    if (dockWidget->objectName() != QLatin1String("ToolBox")) {
                        content->setMinimumSize(150, 120);
                    }
                    // content->setMinimumSize(150, 120);   // old line, for every floating panel
                } else if (dockWidget->property("krimbleContentMin").isValid()) {
                    content->setMinimumSize(dockWidget->property("krimbleContentMin").toSize());
                    if (contentLayout) {
                        contentLayout->setSizeConstraint(QLayout::SizeConstraint(dockWidget->property("krimbleLayoutConstraint").toInt()));
                    }
                    dockWidget->setProperty("krimbleContentMin", QVariant());
                }
            }

            const int gripStrip = 20;
            const bool stripped = dockWidget->property("krimbleGripStrip").toBool();
            const bool isToolBox = dockWidget->objectName() == QLatin1String("ToolBox");
            // Krimble 2026-12-06 3:42 AM MST (George, floating Layers panel: "Gaps"): Layers gets no strip; its resize corner sits
            // beside its bottom buttons, which keep room for it (LayerBox.cpp).
            // if (floating && !stripped && !isToolBox) {
            const bool krimbleNoStrip = dockWidget->objectName() == QLatin1String("KisLayerBox");
            if (floating && !stripped && !isToolBox && !krimbleNoStrip) {
                QMargins m = dockWidget->contentsMargins();
                m.setBottom(m.bottom() + gripStrip);
                dockWidget->setContentsMargins(m);
                dockWidget->setProperty("krimbleGripStrip", true);
            } else if (!floating && stripped) {
                QMargins m = dockWidget->contentsMargins();
                m.setBottom(qMax(0, m.bottom() - gripStrip));
                dockWidget->setContentsMargins(m);
                dockWidget->setProperty("krimbleGripStrip", false);
            }

            KisFloatingDockSizeGrip *grip = static_cast<KisFloatingDockSizeGrip*>(
                dockWidget->findChild<QWidget*>(QStringLiteral("krimbleResizeHandle"), Qt::FindDirectChildrenOnly));
            if (floating && isToolBox) {
                // Dec 11, 2026, 8:05 PM MST (.96: "The height. I tore it off from the side. It should be a nice little box, not a
                // column."): a torn-off toolbox was given its docked size, the full column. It now keeps to its tools
                // (KoToolBoxDocker fits it as it comes off).
                // const QSize dockedSize = dockWidget->property("krimbleDockedSize").toSize();
                // if (dockedSize.isValid()) {
                //     dockWidget->resize(dockedSize);
                // }
                if (grip) {
                    grip->hide();
                }
            } else if (floating) {
                if (!grip) {
                    grip = new KisFloatingDockSizeGrip(dockWidget);
                    dockWidget->installEventFilter(new KisFloatingDockGripPlacer(dockWidget, grip));
                }
                const QSize dockedSize = dockWidget->property("krimbleDockedSize").toSize();
                if (dockWidget->objectName() == QLatin1String("ToolBox")) {
                    if (dockedSize.isValid()) {
                        dockWidget->resize(dockedSize);
                    }
                } else if (QScreen *scr = QGuiApplication::primaryScreen()) {
                    const QSize screenSize = scr->availableGeometry().size();
                    const int shortSide = qMin(screenSize.width(), screenSize.height());
                    dockWidget->resize(qMin(dockWidget->width(), int(shortSide * 0.5)),
                                       qMin(dockWidget->height(), int(shortSide * 0.5)));
                }
                grip->move(dockWidget->width() - grip->width(), dockWidget->height() - grip->height());
                grip->show();
                grip->raise();
            } else if (grip) {
                grip->hide();
            }
        });
#endif

    }

#ifdef Q_OS_MACOS
    dockWidget->setAttribute(Qt::WA_MacSmallSize, true);
#endif
    dockWidget->setFont(KisUiFont::dockFont());

    connect(dockWidget, SIGNAL(dockLocationChanged(Qt::DockWidgetArea)), this, SLOT(forceDockTabFonts()));

    return dockWidget;
}

void KisMainWindow::forceDockTabFonts()
{
    Q_FOREACH (QObject *child, children()) {
        if (child->inherits("QTabBar")) {
            ((QTabBar *)child)->setFont(KisUiFont::dockFont());
        }
    }
}

void KisMainWindow::slotUpdateWidgetStyle()
{
     KisConfig cfg(true);
     QString themeFromConfig = cfg.widgetStyle();

     Q_FOREACH (auto key, d->actionMap.keys()) { // find checked style to save to config
         if(d->actionMap.value(key)->isChecked()) {
            cfg.setWidgetStyle(key);
            qApp->setProperty(currentUnderlyingStyleNameProperty, key);
            qApp->setStyle(key);

            // When switching to a style that uses system colors, reset the theme
#ifndef Q_OS_HAIKU
            QString currentStyle = qApp->style()->objectName();
#if (QT_VERSION < QT_VERSION_CHECK(6, 0, 0))
            if (currentStyle == "macintosh" || currentStyle == "windowsvista") {
                d->themeManager->setCurrentTheme("System");
            }
#else
            if (currentStyle == "macos" || currentStyle == "windowsvista") {
                d->themeManager->setCurrentTheme("System");
            }
#endif
#endif
         }
     }
}

QList<QDockWidget*> KisMainWindow::dockWidgets() const
{
    QList<QDockWidget*> panels;
    for (const QPointer<QDockWidget> &panel : d->dockWidgetsMap) {
        if (panel) panels.append(panel.data());
    }
    return panels;
}

QDockWidget* KisMainWindow::dockWidget(const QString &id)
{
    return d->dockWidgetsMap.value(id).data();
}

QList<KoCanvasObserverBase*> KisMainWindow::canvasObservers() const
{
    QList<KoCanvasObserverBase*> observers;

    observers.append(static_cast<KoCanvasObserverBase*>(KisPart::instance()->playbackEngine()));

    Q_FOREACH (QDockWidget *docker, dockWidgets()) {
        KoCanvasObserverBase *observer = dynamic_cast<KoCanvasObserverBase*>(docker);
        if (observer) {
            observers << observer;
        }
        else {
            warnKrita << docker << "is not a canvas observer";
        }
    }

    return observers;
}


void KisMainWindow::toggleDockersVisibility(bool visible, bool onWelcomePage)
{
    if (!visible) {
        d->dockerStateBeforeHiding = saveState();

        Q_FOREACH (QObject* widget, children()) {
            if (widget->inherits("QDockWidget")) {
                QDockWidget* dw = static_cast<QDockWidget*>(widget);
                if (dw->isVisible() && !(onWelcomePage && dw->property("ShowOnWelcomePage").toBool())) {
                    dw->hide();
                }
            }
        }
    }
    else {
        restoreState(d->dockerStateBeforeHiding);
    }
}

void KisMainWindow::subWindowActivated()
{
    bool enabled = (activeKisView() != 0);

    d->mdiCascade->setEnabled(enabled);
    d->mdiNextWindow->setEnabled(enabled);
    d->mdiPreviousWindow->setEnabled(enabled);
    d->mdiTile->setEnabled(enabled);
    d->close->setEnabled(enabled);
    d->closeAll->setEnabled(enabled);

    setActiveSubWindow(d->mdiArea->activeSubWindow());

    /**
     * Qt has a weirdness, it has hardcoded shortcuts added to an action
     * in the window menu. We need to reset the shortcuts for that menu
     * to nothing, otherwise the shortcuts cannot be made configurable.
     *
     * See: https://bugs.kde.org/show_bug.cgi?id=352205
     *      https://bugs.kde.org/show_bug.cgi?id=375524
     *      https://bugs.kde.org/show_bug.cgi?id=398729
     */
    QMdiSubWindow *subWindow = d->mdiArea->currentSubWindow();
    if (subWindow) {
        QMenu *menu = subWindow->systemMenu();
        if (menu && menu->actions().size() == 8) {
            Q_FOREACH (QAction *action, menu->actions()) {
                action->setShortcut(QKeySequence());

            }
            menu->actions().last()->deleteLater();
        }
    }

    d->actionManager()->updateGUI();
}

void KisMainWindow::windowFocused()
{
    /**
     * Notify selection manager so that it could update selection mask overlay
     */
    if (viewManager() && viewManager()->selectionManager()) {
        viewManager()->selectionManager()->selectionChanged();
    }

    KisPart *kisPart = KisPart::instance();
    KisWindowLayoutManager *layoutManager = KisWindowLayoutManager::instance();
    if (!layoutManager->primaryWorkspaceFollowsFocus()) return;

    QUuid primary = layoutManager->primaryWindowId();
    if (primary.isNull()) return;

    if (d->id == primary) {
        if (!d->workspaceBorrowedBy.isNull()) {
            KisMainWindow *borrower = kisPart->windowById(d->workspaceBorrowedBy);
            if (!borrower) return;
            swapWorkspaces(this, borrower);
        }
    } else {
        if (d->workspaceBorrowedBy == primary) return;

        KisMainWindow *primaryWindow = kisPart->windowById(primary);
        if (!primaryWindow) return;
        swapWorkspaces(this, primaryWindow);
    }
}


static void krimbleStackPanels(QMainWindow *win)
{
    QList<QDockWidget*> docks;
    Q_FOREACH (QDockWidget *dock, win->findChildren<QDockWidget*>()) {
        if (dock->objectName() == QLatin1String("ToolBox")) continue;
        if (dock->isFloating()) {
            if (!dock->isVisible()) continue;
        } else if (win->dockWidgetArea(dock) != Qt::RightDockWidgetArea) {
            continue;
        }
        if (!dock->toggleViewAction()->isChecked()) continue;   // closed panels stay closed (a panel behind another tab still counts as open)
        docks << dock;
    }
    if (docks.size() < 2) return;
    // keep the order the panels have now, from top to bottom (the ones behind a tab are put after the one in front of them)
    std::stable_sort(docks.begin(), docks.end(), [](QDockWidget *a, QDockWidget *b) {
        const int ya = a->isVisible() ? a->mapToGlobal(QPoint(0, 0)).y() : 1 << 20;
        const int yb = b->isVisible() ? b->mapToGlobal(QPoint(0, 0)).y() : 1 << 20;
        return ya < yb;
    });
    int totalHeight = 0;
    Q_FOREACH (QDockWidget *dock, docks) {
        if (dock->isVisible()) totalHeight += dock->height();
    }
    totalHeight = qMin(totalHeight, qMax(200, win->height() - 140));
    Q_FOREACH (QDockWidget *dock, docks) {
        win->removeDockWidget(dock);
    }
    Q_FOREACH (QDockWidget *dock, docks) {
        win->addDockWidget(Qt::RightDockWidgetArea, dock);
        if (dock->isFloating()) dock->setFloating(false);
        dock->show();
    }
    QList<int> sizes;
    const int each = qMax(1, totalHeight / docks.size());
    for (int i = 0; i < docks.size(); ++i) sizes << each;
    win->resizeDocks(docks, sizes, Qt::Vertical);
}

void KisMainWindow::updateWindowMenu()
{
    QMenu *menu = d->windowMenu->menu();
    if (menu->isVisible() || QApplication::activePopupWidget() == menu) {
        menu->setProperty("krimbleRebuildPending", true);
        if (!menu->property("krimbleHideHooked").toBool()) {
            menu->setProperty("krimbleHideHooked", true);
            connect(menu, &QMenu::aboutToHide, this, [this, menu]() {
                if (menu->property("krimbleRebuildPending").toBool()) {
                    menu->setProperty("krimbleRebuildPending", false);
                    QTimer::singleShot(0, this, SLOT(updateWindowMenu()));
                }
            });
        }
        return;
    }
    menu->clear();

    {
        KisConfig windowCfg(true);
        const bool tabbed = windowCfg.readEntry<int>("mdi_viewmode", (int)QMdiArea::TabbedView) == (int)QMdiArea::TabbedView;
        QAction *viewModeAction = menu->addAction(tabbed ? i18n("Switch to Floating Windows") : i18n("Switch to Tabs"));
        connect(viewModeAction, &QAction::triggered, this, [this, tabbed]() {
            KisConfig cfg(false);
            cfg.writeEntry<int>("mdi_viewmode", tabbed ? (int)QMdiArea::SubWindowView : (int)QMdiArea::TabbedView);
            KisConfigNotifier::instance()->notifyConfigChanged();
            if (tabbed) {
                // the pictures were maximized as tabs: lay them out as floating windows
                QTimer::singleShot(0, this, [this]() { d->mdiArea->cascadeSubWindows(); });
            }
        });
        QAction *showDragAction = menu->addAction(i18n("ShowDrag"));
        showDragAction->setCheckable(true);
        showDragAction->setChecked(windowCfg.readEntry<int>("mdi_rubberband", krimbleRubberBandDefault(windowCfg)) == 0);
        connect(showDragAction, &QAction::toggled, this, [](bool showContents) {
            KisConfig cfg(false);
            cfg.writeEntry<int>("mdi_rubberband", showContents ? 0 : 1);
            KisConfigNotifier::instance()->notifyConfigChanged();
        });
        menu->addSeparator();
    }

#ifndef Q_OS_ANDROID
    menu->addAction(d->newWindow);
#endif
    menu->addAction(d->documentMenu);

    // KRIMBLE 2026-12-07 9:45 PM MST ("or send something to one, like ... sending ... image windows to the second screen"):
    // Window > Send Image to Screen sends the current image window to another screen; it is filled when it opens.
    if (QWidget *krimbleDots = findChild<QWidget *>(QStringLiteral("krimbleScreenDots"))) {
        QMenu *sendMenu = menu->findChild<QMenu *>(QStringLiteral("krimbleSendImageMenu"));
        if (!sendMenu) {
            sendMenu = new QMenu(i18n("Send Image to Screen"), menu);
            sendMenu->setObjectName(QStringLiteral("krimbleSendImageMenu"));
            connect(sendMenu, &QMenu::aboutToShow, this, [this, sendMenu, krimbleDots]() {
                sendMenu->clear();
                QMdiSubWindow *sub = d->mdiArea->activeSubWindow();
                const int count = krimbleDots->property("krimbleScreenCount").toInt();
                for (int i = 0; i < count; ++i) {
                    QAction *action = sendMenu->addAction(i18n("Screen %1", i + 1));
                    action->setEnabled(sub && !sub->isHidden());
                    connect(action, &QAction::triggered, this, [krimbleDots, sub, i]() {
                        if (!sub) return;
                        krimbleDots->setProperty("krimbleSendItem", QVariant::fromValue<QObject *>(sub));
                        krimbleDots->setProperty("krimbleSendTo", i);
                    });
                }
            });
        }
        // Krimble 2026-12-08 4:35 AM MST (he said "You should be able to disable that thing just like the status bar. Not everyone needs an extra screen."): not shown when the screens are off.
        sendMenu->menuAction()->setVisible(krimbleDots->property("krimbleScreenCount").toInt() > 1);
        menu->addMenu(sendMenu);
    }

    QMenu *docMenu = d->documentMenu->menu();
    docMenu->clear();

    QFontMetrics fontMetrics = docMenu->fontMetrics();
    QRect geom = this->geometry();
    QPoint p(geom.width() / 2 + geom.left(), geom.height() / 2 + geom.top());
    QScreen *screen = qApp->screenAt(p);
    int fileStringWidth = 300;
    if (screen) {
        fileStringWidth = int(screen->availableGeometry().width() * .40f);
    }
    fileStringWidth = qMin(fileStringWidth, fontMetrics.averageCharWidth() * 24);
    Q_FOREACH (QPointer<KisDocument> doc, KisPart::instance()->documents()) {
        if (doc) {
            QString title = fontMetrics.elidedText(doc->path(), Qt::ElideMiddle, fileStringWidth);
            if (title.isEmpty() && doc->image()) {
                title = doc->image()->objectName();
            }
            QAction *action = docMenu->addAction(title);
            action->setIcon(qApp->windowIcon());
            connect(action, SIGNAL(triggered()), d->documentMapper, SLOT(map()));
            d->documentMapper->setMapping(action, doc);
        }
    }

    menu->addAction(d->workspaceMenu);
    QMenu *workspaceMenu = d->workspaceMenu->menu();
    workspaceMenu->clear();
    KisResourceModel resourceModel(ResourceType::Workspaces);
    KisResourceIterator resourceIterator(&resourceModel);
    KisMainWindow *m_this = this;
   
    while (resourceIterator.hasNext()) {
        KisResourceItemSP resource = resourceIterator.next();
        QAction *action = workspaceMenu->addAction(resource->name());
        action->setProperty("md5", QVariant::fromValue<QString>(resource->md5sum()));
        connect(action, SIGNAL(triggered()), this, SLOT(restoreWorkspace()));
    }
    workspaceMenu->addSeparator();
    connect(workspaceMenu->addAction(i18nc("@action:inmenu", "&Import Workspace...")),
            &QAction::triggered,
            this,
            [&]()
    {
        QStringList mimeTypes = KisResourceLoaderRegistry::instance()->mimeTypes(ResourceType::Workspaces);

        KoFileDialog dialog(0, KoFileDialog::OpenFile, "OpenDocument");
        dialog.setMimeTypeFilters(mimeTypes);
        dialog.setCaption(i18nc("@title:window", "Choose File to Add"));
        QString filename = dialog.filename();

        KisResourceUserOperations::importResourceFileWithUserInput(this, "", ResourceType::Workspaces, filename);
    });

    connect(workspaceMenu->addAction(i18nc("@action:inmenu", "&New Workspace...")),
            &QAction::triggered,
            [=]() {
        QString name;
        name = QInputDialog::getText(this, i18nc("@title:window", "New Workspace..."),
                                                                i18nc("@label:textbox", "Name:"));
        if (name.isEmpty()) {
            return;
        }

        KisWorkspaceResourceSP workspace(new KisWorkspaceResource(""));
        workspace->setDockerState(m_this->saveState());
        workspace->setImage(layoutThumbnail());
        workspace->setValid(true);

        // this line must happen before we save the workspace to resource folder or other places
        // because it mostly just triggers palettes to be saved into the workspace
        d->viewManager->canvasResourceProvider()->notifySavingWorkspace(workspace);
        workspace->setValid(true);

        workspace->setFilename(name.replace(" ", "_") + workspace->defaultFileExtension());
        workspace->setName(name);

        KisResourceUserOperations::addResourceWithUserInput(this, workspace);
    });

    // TODO: What to do about delete?
    //    workspaceMenu->addAction(i18nc("@action:inmenu", "&Delete Workspace..."));

    menu->addSeparator();
    menu->addAction(d->close);
    menu->addAction(d->closeAll);
    if (d->mdiArea->viewMode() == QMdiArea::SubWindowView) {
        menu->addSeparator();
        menu->addAction(d->mdiTile);
        menu->addAction(d->mdiCascade);
    }
    menu->addSeparator();
    menu->addAction(d->mdiNextWindow);
    menu->addAction(d->mdiPreviousWindow);
    menu->addSeparator();

    QList<QMdiSubWindow *> windows = d->mdiArea->subWindowList();
    for (int i = 0; i < windows.size(); ++i) {
        QPointer<KisView>child = qobject_cast<KisView*>(windows.at(i)->widget());
        if (child && child->document()) {
            QString text;
            if (i < 9) {
                text = i18n("&%1 %2", i + 1, fontMetrics.elidedText(child->document()->path(), Qt::ElideMiddle, fileStringWidth));
            }
            else {
                text = i18n("%1 %2", i + 1, fontMetrics.elidedText(child->document()->path(), Qt::ElideMiddle, fileStringWidth));
            }

            QAction *action  = menu->addAction(text);
            action->setIcon(qApp->windowIcon());
            action->setCheckable(true);
            action->setChecked(child == activeKisView());
            connect(action, SIGNAL(triggered()), d->windowMapper, SLOT(map()));
            d->windowMapper->setMapping(action, windows.at(i));
        }
    }


    {
        auto addActionByName = [this, menu](const char *name) {
            if (QAction *action = actionCollection()->action(QLatin1String(name))) {
                menu->addAction(action);
            }
        };
        menu->addSeparator();
        QMenu *toolbarsMenu = menu->addMenu(i18nc("@action:inmenu", "&Toolbars"));
        connect(toolbarsMenu, &QMenu::aboutToShow, this, [this, toolbarsMenu]() {
            toolbarsMenu->clear();
            Q_FOREACH (KisToolBar *toolBar, toolBars()) {
                const QString title = toolBar->windowTitle().isEmpty() ? toolBar->objectName() : toolBar->windowTitle();
                QAction *toggle = toolbarsMenu->addAction(title);
                toggle->setCheckable(true);
                toggle->setChecked(toolBar->isVisible());
                connect(toggle, &QAction::toggled, toolBar, &QWidget::setVisible);
            }
            toolbarsMenu->addSeparator();
            QAction *closeAllToolbars = toolbarsMenu->addAction(i18n("Close All Toolbars"));
            connect(closeAllToolbars, &QAction::triggered, this, [this]() {
                Q_FOREACH (KisToolBar *toolBar, toolBars()) {
                    toolBar->hide();
                }
            });
            QAction *resetToolbars = toolbarsMenu->addAction(i18n("Reset Toolbars"));
            connect(resetToolbars, &QAction::triggered, this, [this]() {
                Q_FOREACH (KisToolBar *toolBar, toolBars()) {
                    toolBar->setFloatable(true);
                    // if (toolBar->isFloating()) toolBar->setFloating(false);   // not floating (KisToolBar has no setFloating; removeToolBar and addToolBar below dock it again)
                    removeToolBar(toolBar);
                    addToolBar(Qt::TopToolBarArea, toolBar);
                    toolBar->setOrientation(Qt::Horizontal);
                    toolBar->show();
                }
                QTimer::singleShot(0, this, [this]() { krimbleStackToolBars(this); });
            });
        });
        addActionByName("options_configure_toolbars");
        addActionByName("lock_toolbars");
        menu->addSeparator();
        // menu->addAction(d->dockWidgetMenu);   // Panels is its own menu in the menu bar now, before Window (krita5.xmlgui)
        // the panel items are in the Panels menu now (see the Panels menu's aboutToShow in the constructor)
        // addActionByName("view_toggledockers");
        // addActionByName("settings_detach_panel_menu");
        // addActionByName("settings_attach_panel_menu");
        // addActionByName("settings_toggle_right_panels");
        // QAction *hideAllPanels = menu->addAction(d->toggleDockers->isChecked() ? i18n("Hide All Panels") : i18n("Show All Panels"));
        // connect(hideAllPanels, &QAction::triggered, this, [this]() {
        //     d->toggleDockers->setChecked(!d->toggleDockers->isChecked());
        // });
        // QAction *stackPanelsAction = menu->addAction(i18n("Stack Panels"));
        // connect(stackPanelsAction, &QAction::triggered, this, [this]() { krimbleStackPanels(this); });
#if 0
        QMenu *presets = menu->addMenu(i18n("Layout Presets"));
        struct PresetDef { const char *label; QStringList panels; };
        const QList<PresetDef> presetList = {
            { "Quick Edit",   { QStringLiteral("Layers"), QStringLiteral("Tool Options") } },
            { "Retouch",      { QStringLiteral("Layers"), QStringLiteral("Tool Options"), QStringLiteral("Color"), QStringLiteral("Overview") } },
            { "Illustration", { QStringLiteral("Layers"), QStringLiteral("Color"), QStringLiteral("Brushes"), QStringLiteral("Tool Options") } },
            { "Design",       { QStringLiteral("Layers"), QStringLiteral("Tool Options"), QStringLiteral("Undo History") } },
            { "Focus (toolbox only)", { } }
        };
        Q_FOREACH (const PresetDef &def, presetList) {
            QAction *presetAction = presets->addAction(i18n(def.label));
            const QStringList panels = def.panels;
            connect(presetAction, &QAction::triggered, this, [this, panels]() { krimbleApplyPanelPreset(this, panels); });
        }
        QAction *saveLayout = menu->addAction(i18n("Save Layout as Startup"));
        connect(saveLayout, &QAction::triggered, this, [this]() {
            krimbleSaveLayout(this);
            QMessageBox::information(this, i18n("Startup layout"),
                krimbleIsLandscape(this) ? i18n("The landscape layout is saved. It will be used at start and whenever the screen is turned to landscape.")
                                         : i18n("The portrait layout is saved. It will be used at start and whenever the screen is turned to portrait."));
        });
        QAction *resetLayout = menu->addAction(i18n("Reset Layout"));
        connect(resetLayout, &QAction::triggered, this, [this]() { krimbleResetLayout(this); });
#endif
        menu->addSeparator();
        addActionByName("theme_menu");
        menu->addSeparator();
        addActionByName("switch_application_language");
    }

#if 0
    {
        menu->addSeparator();
        const char *panelActions[] = {"view_toggledockers", "settings_detach_panel_menu", "settings_attach_panel_menu", "settings_toggle_right_panels"};
        for (const char *name : panelActions) {
            if (QAction *action = actionCollection()->action(QLatin1String(name))) {
                menu->addAction(action);
            }
        }
        menu->addSeparator();
        // The View menu got its toolbar list from a KDE merge point; the same list is built here, fresh each time it opens.
        QMenu *toolbarsMenu = menu->addMenu(i18nc("@action:inmenu", "&Toolbars"));
        connect(toolbarsMenu, &QMenu::aboutToShow, this, [this, toolbarsMenu]() {
            toolbarsMenu->clear();
            // Q_FOREACH (KToolBar *toolBar, toolBars()) {
            // (KisToolBar: this program's own toolbar class. The KDE name KToolBar does not exist here.)
            Q_FOREACH (KisToolBar *toolBar, toolBars()) {
                const QString title = toolBar->windowTitle().isEmpty() ? toolBar->objectName() : toolBar->windowTitle();
                QAction *toggle = toolbarsMenu->addAction(title);
                toggle->setCheckable(true);
                toggle->setChecked(toolBar->isVisible());
                connect(toggle, &QAction::toggled, toolBar, &QWidget::setVisible);
            }
        });
        if (QAction *lockToolbars = actionCollection()->action(QLatin1String("lock_toolbars"))) {
            menu->addAction(lockToolbars);
        }
        menu->addSeparator();
        const char *appearanceActions[] = {"theme_menu"};
        for (const char *name : appearanceActions) {
            if (QAction *action = actionCollection()->action(QLatin1String(name))) {
                menu->addAction(action);
            }
        }
    }
#endif

#if 0
    {
        auto addNamed = [this, menu](const char *name, const QString &text = QString()) {
            if (QAction *action = actionCollection()->action(QLatin1String(name))) {
                if (!text.isEmpty()) {
                    action->setText(text);
                }
                menu->addAction(action);
            }
        };
        menu->addSeparator();
        addNamed("change_interface_scale", i18nc("@action:inmenu", "Interface Scale..."));
        menu->addSeparator();
        addNamed("theme_menu", i18nc("@action:inmenu", "&Themes"));
        addNamed("style_menu", i18nc("@action:inmenu", "&Styles"));
        addNamed("switch_application_language", i18nc("@action:inmenu", "Language..."));
        menu->addSeparator();
        addNamed("options_configure_toolbars", i18nc("@action:inmenu", "Customize Toolbar..."));
        // The Settings menu had a merge point for the automatic list of toolbars; the same list is built here.
        QMenu *toolbarsMenu = menu->addMenu(i18nc("@action:inmenu", "&Toolbars"));
        Q_FOREACH (KToolBar *toolBar, toolBars()) {
            const QString title = toolBar->windowTitle().isEmpty() ? toolBar->objectName() : toolBar->windowTitle();
            QAction *toggle = toolbarsMenu->addAction(title);
            toggle->setCheckable(true);
            toggle->setChecked(toolBar->isVisible());
            connect(toggle, &QAction::toggled, toolBar, &QWidget::setVisible);
        }
        addNamed("lock_toolbars", i18nc("@action:inmenu", "Lock Toolbars"));
        menu->addSeparator();
        addNamed("view_toggledockers", i18nc("@action:inmenu", "Toggle &Panels"));
        addNamed("settings_detach_panel_menu");
        addNamed("settings_attach_panel_menu");
        addNamed("settings_toggle_right_panels");
    }
#endif

    bool showMdiArea = windows.count( ) > 0;
    if (!showMdiArea) {
        showWelcomeScreen(true); // see workaround in function in header
    }

    // enable/disable the toolbox docker if there are no documents open
    Q_FOREACH (QObject* widget, children()) {
        if (widget->inherits("QDockWidget")) {
            QDockWidget* dw = static_cast<QDockWidget*>(widget);

            if ( dw->objectName() == "ToolBox") {
                dw->setEnabled(showMdiArea);
            }
        }
    }
}

void KisMainWindow::updateSubwindowFlags()
{
    bool onlyOne = false;
    if (d->mdiArea->subWindowList().size() == 1 && d->mdiArea->viewMode() == QMdiArea::SubWindowView) {
        onlyOne = true;
    }
    Q_FOREACH (QMdiSubWindow *subwin, d->mdiArea->subWindowList()) {
        if (onlyOne) {
            subwin->setWindowFlags(subwin->windowFlags() | Qt::FramelessWindowHint);
            subwin->showMaximized();
        } else {
            subwin->setWindowFlags((subwin->windowFlags() | Qt::FramelessWindowHint) ^ Qt::FramelessWindowHint);
        }
    }
}

void KisMainWindow::setActiveSubWindow(QWidget *window)
{
    if (!window) {
        unsetActiveView();
        return;
    }
    QMdiSubWindow *subwin = qobject_cast<QMdiSubWindow *>(window);
    //dbgKrita << "setActiveSubWindow();" << subwin << d->activeSubWindow;

    if (subwin && subwin != d->activeSubWindow) {
        KisView *view = qobject_cast<KisView *>(subwin->widget());
        //dbgKrita << "\t" << view << activeView();
        if (view && view != activeView()) {
            setActiveView(view);
        }
        d->activeSubWindow = subwin;
    }
    updateWindowMenu();
    d->actionManager()->updateGUI();
}

void KisMainWindow::configChanged()
{
    KisConfig cfg(true);
    if (!cfg.readEntry<bool>("krimbleTabsRestored724", false)) {
        KisConfig krimbleWrite(false);
        krimbleWrite.writeEntry<int>("mdi_viewmode", (int)QMdiArea::TabbedView);
        krimbleWrite.writeEntry<bool>("krimbleTabsRestored724", true);
    }
    QMdiArea::ViewMode viewMode = (QMdiArea::ViewMode)KisConfig(true).readEntry<int>("mdi_viewmode", (int)QMdiArea::TabbedView);
    d->mdiArea->setViewMode(viewMode);
    if (viewMode == QMdiArea::TabbedView) customizeTabBar();
    Q_FOREACH (QMdiSubWindow *subwin, d->mdiArea->subWindowList()) {
        // subwin->setOption(QMdiSubWindow::RubberBandMove, cfg.readEntry<int>("mdi_rubberband", cfg.useOpenGL()));
        subwin->setOption(QMdiSubWindow::RubberBandMove, cfg.readEntry<int>("mdi_rubberband", krimbleRubberBandDefault(cfg)));
        // subwin->setOption(QMdiSubWindow::RubberBandResize, cfg.readEntry<int>("mdi_rubberband", cfg.useOpenGL()));
        subwin->setOption(QMdiSubWindow::RubberBandResize, cfg.readEntry<int>("mdi_rubberband", krimbleRubberBandDefault(cfg)));
        if (viewMode == QMdiArea::TabbedView) {
            subwin->setWindowState(Qt::WindowMaximized);
        }

        /**
         * Dirty workaround for a bug in Qt (checked on Qt 5.6.1):
         *
         * If you make a window "Show on top" and then switch to the tabbed mode
         * the window will continue to be painted in its initial "mid-screen"
         * position. It will persist here until you explicitly switch to its tab.
         */
        if (viewMode == QMdiArea::TabbedView) {
            Qt::WindowFlags oldFlags = subwin->windowFlags();
            Qt::WindowFlags flags = oldFlags;

            flags &= ~Qt::WindowStaysOnTopHint;
            flags &= ~Qt::WindowStaysOnBottomHint;

            if (flags != oldFlags) {
                subwin->setWindowFlags(flags);
                subwin->showMaximized();
            }
        }
    }
#ifdef Q_OS_MACOS
    updateSubwindowFlags();
#endif

    KConfigGroup group( KSharedConfig::openConfig(), "theme");
#ifndef Q_OS_HAIKU
    d->themeManager->setCurrentTheme(group.readEntry("Theme", "Blue-Gray"));
#endif
#ifdef Q_OS_ANDROID
    new KrimbleCanvasOverlay(this);
    krimbleInstallBevels(this);
#endif
    d->actionManager()->updateGUI();

    QString s = cfg.getMDIBackgroundColor();
    KoColor c = KoColor::fromXML(s);
    QBrush brush(c.toQColor());
    d->mdiArea->setBackground(brush);

    QString backgroundImage = cfg.getMDIBackgroundImage();
    if (backgroundImage != "") {
        QImage image(backgroundImage);
        QBrush brush(image);
        d->mdiArea->setBackground(brush);
    }

    d->mdiArea->update();

    qApp->setFont(KisUiFont::normalFont());

    Q_FOREACH (QObject* widget, children()) {
        if (widget->inherits("QDockWidget")) {
            QDockWidget* dw = static_cast<QDockWidget*>(widget);
            dw->setFont(KisUiFont::dockFont());
        }
    }
}

KisView* KisMainWindow::newView(QObject *document, QMdiSubWindow *subWindow)
{
    KisDocument *doc = qobject_cast<KisDocument*>(document);
    KisView *view = addViewAndNotifyLoadingCompleted(doc, subWindow);
    d->actionManager()->updateGUI();

    return view;
}

void KisMainWindow::newWindow()
{
#ifdef Q_OS_ANDROID
    // Check if current mainwindow exists, just to be sure.
    if (KisPart::instance()->currentMainwindow()) {
        QMessageBox::warning(this, i18nc("@title:window", "Krimble"),
                             "Creating a New Main Window is unsupported on Android");
        return;
    }
#endif
    KisMainWindow *mainWindow = KisPart::instance()->createMainWindow();
    mainWindow->initializeGeometry();
    mainWindow->show();
}

void KisMainWindow::closeCurrentWindow()
{
    if (d->mdiArea->currentSubWindow()) {
        d->mdiArea->currentSubWindow()->close();
        d->actionManager()->updateGUI();
    }
}

void KisMainWindow::checkSanity()
{
    // print error if the lcms engine is not available
    if (!KoColorSpaceEngineRegistry::instance()->contains("icc")) {
        // need to wait 1 event since exiting here would not work.
        m_errorMessage = i18n("The Krimble LittleCMS color management plugin is not installed. Krimble will quit now.");
        m_dieOnError = true;
        QTimer::singleShot(0, this, SLOT(showErrorAndDie()));
        return;
    }

    slotStoragesWarning();

    // window is created signal (used in Python)
    // there must be some asynchronous things happening in the constructor, because the window cannot
    // be referenced until after this timeout is done
    Q_EMIT KisPart::instance()->sigMainWindowCreated();
}

void KisMainWindow::showErrorAndDie()
{
    QMessageBox::critical(qApp->activeWindow(), i18nc("@title:window", "Installation error"), m_errorMessage);
    if (m_dieOnError) {
        exit(10);
    }
}

void KisMainWindow::showAboutApplication()
{
    KisAboutApplication dlg(this);
    dlg.exec();
}

void KisMainWindow::slotVisitFeatureRequests()
{
    QDesktopServices::openUrl(QUrl("https://forum.krimble.org/t/feature-requests"));
}

void KisMainWindow::slotVisitKrimbleWebsite()
{
    QDesktopServices::openUrl(QUrl("https://krimble.org"));
}

void KisMainWindow::slotVisitKrimbleForum()
{
    QDesktopServices::openUrl(QUrl("https://forum.krimble.org"));
}

QPointer<KisView> KisMainWindow::activeKisView()
{
    if (!d->mdiArea) return 0;
    QMdiSubWindow *activeSubWindow = d->mdiArea->activeSubWindow();
    //dbgKrita << "activeKisView" << activeSubWindow;
    if (!activeSubWindow) return 0;
    return qobject_cast<KisView*>(activeSubWindow->widget());
}

void KisMainWindow::newOptionWidgets(KoCanvasController *controller, const QList<QPointer<QWidget> > &optionWidgetList)
{
    KIS_ASSERT_RECOVER_NOOP(controller == KoToolManager::instance()->activeCanvasController());
    bool isOurOwnView = false;

    Q_FOREACH (QPointer<KisView> view, KisPart::instance()->views()) {
        if (view && view->canvasController() == controller) {
            isOurOwnView = view->mainWindow() == this;
        }
    }

    if (!isOurOwnView) return;

    Q_FOREACH (QWidget *w, optionWidgetList) {
#ifdef Q_OS_MACOS
        w->setAttribute(Qt::WA_MacSmallSize, true);
#endif
        w->setFont(KisUiFont::dockFont());
    }

    if (d->toolOptionsDocker) {
        d->toolOptionsDocker->setOptionWidgets(optionWidgetList);
    }
    else {
        d->viewManager->paintOpBox()->newOptionWidgets(optionWidgetList);
    }
}

void KisMainWindow::createActions()
{
    KisActionManager *actionManager = d->actionManager();



    actionManager->createStandardAction(KStandardAction::New, this, SLOT(slotFileNew()));
    actionManager->createStandardAction(KStandardAction::Open, this, SLOT(slotFileOpen()));
    {
        KisAction *openAsLayers = actionManager->createAction("file_open_as_layers");
        openAsLayers->setText(i18n("Open as Layers..."));
        openAsLayers->setToolTip(i18n("Open several files as layers of one image"));
        connect(openAsLayers, SIGNAL(triggered()), this, SLOT(slotFileOpenAsLayers()));
    }
    actionManager->createStandardAction(KStandardAction::Quit, this, SLOT(slotFileQuit()));
    actionManager->createStandardAction(KStandardAction::ConfigureToolbars, this, SLOT(slotConfigureToolbars()));
    d->fullScreenMode = actionManager->createStandardAction(KStandardAction::FullScreen, this, SLOT(viewFullscreen(bool)));

    auto *recentFiles = new QAction(KisIconUtils::loadIcon("document-open-recent"), i18n("Recent Files"), this);
    actionCollection()->addAction(QStringLiteral("file_open_recent"), recentFiles);
    connect(recentFiles, &QAction::triggered, this, [this]() {
        const auto choice = KrimbleOpenRecent::choose(this, KisRecentDocumentsModelWrapper::instance()->model());
        if (choice.type == KrimbleOpenRecent::Choice::Recent) {
            if (!openDocument(choice.path, None)) warnKrita << "Loading" << choice.path << "failed";
        }
    });

    d->saveAction = actionManager->createStandardAction(KStandardAction::Save, this, SLOT(slotFileSave()));
    d->saveAction->setActivationFlags(KisAction::IMAGE_IS_WRITABLE);

    d->saveActionAs = actionManager->createStandardAction(KStandardAction::SaveAs, this, SLOT(slotFileSaveAs()));
    d->saveActionAs->setActivationFlags(KisAction::ACTIVE_IMAGE);

    {
        KisAction *revertAction = actionManager->createAction("file_reload_file");
        revertAction->setText(i18n("Revert"));
        revertAction->setToolTip(i18n("Go back to the saved file; changes made since the last save are lost"));
        revertAction->setActivationFlags(KisAction::ACTIVE_IMAGE);
        connect(revertAction, SIGNAL(triggered()), this, SLOT(slotFileRevert()));
    }

    d->undo = actionManager->createStandardAction(KStandardAction::Undo, this, SLOT(undo()));
    d->undo->setActivationFlags(KisAction::ACTIVE_IMAGE);

    d->redo = actionManager->createStandardAction(KStandardAction::Redo, this, SLOT(redo()));
    d->redo->setActivationFlags(KisAction::ACTIVE_IMAGE);

    d->undoActionsUpdateManager.reset(new KisUndoActionsUpdateManager(d->undo, d->redo));
    d->undoActionsUpdateManager->setCurrentDocument(d->activeView ? d->activeView->document() : 0);

    d->importAnimation  = actionManager->createAction("file_import_animation");
    connect(d->importAnimation, SIGNAL(triggered()), this, SLOT(importAnimation()));

    // Importing video requires ffmpeg, which is not available on Android.
#ifndef Q_OS_ANDROID
    d->importVideoAnimation = actionManager->createAction("file_import_video_animation");
    connect(d->importVideoAnimation, SIGNAL(triggered()), this, SLOT(importVideoAnimation()));
#endif

    d->renderAnimation = actionManager->createAction("render_animation");
    d->renderAnimation->setActivationFlags(KisAction::IMAGE_HAS_ANIMATION);
    connect( d->renderAnimation, SIGNAL(triggered()), this, SLOT(renderAnimation()));

    d->renderAnimationAgain = actionManager->createAction("render_animation_again");
    d->renderAnimationAgain->setActivationFlags(KisAction::IMAGE_HAS_ANIMATION);
    connect( d->renderAnimationAgain, SIGNAL(triggered()), this, SLOT(renderAnimationAgain()));

    d->closeAll = actionManager->createAction("file_close_all");
    connect(d->closeAll, SIGNAL(triggered()), this, SLOT(slotFileCloseAll()));

    d->visitFeatureRequests = actionManager->createAction("help_feature_request");
    connect(d->visitFeatureRequests, SIGNAL(triggered()), this, SLOT(slotVisitFeatureRequests()));

    d->visitKrimbleWebsite = actionManager->createAction("help_krimble_website");
    connect(d->visitKrimbleWebsite, SIGNAL(triggered()), this, SLOT(slotVisitKrimbleWebsite()));

    d->visitKrimbleForum = actionManager->createAction("help_krimble_forum");
    connect(d->visitKrimbleForum, SIGNAL(triggered()), this, SLOT(slotVisitKrimbleForum()));

    d->importFile  = actionManager->createAction("file_import_file");
    d->importFile->setActivationFlags(KisAction::IMAGE_IS_WRITABLE);
    connect(d->importFile, SIGNAL(triggered(bool)), this, SLOT(slotImportFile()));

    d->exportFile  = actionManager->createAction("file_export_file");
    connect(d->exportFile, SIGNAL(triggered(bool)), this, SLOT(slotExportFile()));

    d->exportFileAdvance  = actionManager->createAction("file_export_advanced");
    connect(d->exportFileAdvance, SIGNAL(triggered(bool)), this, SLOT(slotExportAdvance()));

    /* The following entry opens the document information dialog.  Since the action is named so it
        intends to show data this entry should not have a trailing ellipses (...).  */
    d->showDocumentInfo  = actionManager->createAction("file_documentinfo");
    connect(d->showDocumentInfo, SIGNAL(triggered(bool)), this, SLOT(slotDocumentInfo()));
#ifndef Q_OS_HAIKU
    d->themeManager->setThemeMenuAction(new KActionMenu(i18nc("@action:inmenu", "&Themes"), this));
    d->themeManager->registerThemeActions(actionCollection());
    connect(d->themeManager, SIGNAL(signalThemeChanged()), this, SLOT(slotThemeChanged()), Qt::QueuedConnection);
    connect(this, SIGNAL(themeChanged()), d->welcomePage, SLOT(slotUpdateThemeColors()), Qt::UniqueConnection);
#endif
    d->toggleDockers = actionManager->createAction("view_toggledockers");


    KisConfig(true).showDockers(true);
    d->toggleDockers->setChecked(true);
    connect(d->toggleDockers, SIGNAL(toggled(bool)), SLOT(toggleDockersVisibility(bool)));

    d->resetConfigurations  = actionManager->createAction("reset_configurations");
    connect(d->resetConfigurations, SIGNAL(triggered()), this, SLOT(slotResetConfigurations()));

    {
        KisAction *resetToolOptionsOnStart = actionManager->createAction("krimble_reset_tool_options_on_start");
        resetToolOptionsOnStart->setText(i18n("Reset Tool Options on Start"));
        resetToolOptionsOnStart->setToolTip(i18n("When checked, the tools start with their default options every time the program starts"));
        resetToolOptionsOnStart->setCheckable(true);
        resetToolOptionsOnStart->setChecked(KSharedConfig::openConfig()->group(QStringLiteral("Krimble")).readEntry("resetToolOptionsOnStart", false));
        connect(resetToolOptionsOnStart, &QAction::toggled, this, [](bool on) {
            KConfigGroup group = KSharedConfig::openConfig()->group(QStringLiteral("Krimble"));
            group.writeEntry("resetToolOptionsOnStart", on);
            group.sync();
        });
    }

#ifndef Q_OS_ANDROID
    d->toggleDetachCanvas = actionManager->createAction("view_detached_canvas");
    d->toggleDetachCanvas->setChecked(false);
    connect(d->toggleDetachCanvas, SIGNAL(toggled(bool)), SLOT(setCanvasDetached(bool)));
#endif
    setCanvasDetached(false);

    d->toggleDockerTitleBars = actionManager->createAction("view_toggledockertitlebars");
    d->toggleDockerTitleBars->setChecked(KisConfig(false).showDockerTitleBars());
    connect(d->toggleDockerTitleBars, SIGNAL(toggled(bool)), SLOT(showDockerTitleBars(bool)));

    actionCollection()->addAction("settings_dockers_menu", d->dockWidgetMenu);
    actionCollection()->addAction("window", d->windowMenu);

    actionCollection()->addAction("style_menu", d->styleMenu); // for widget styles: breeze, fusion, etc

    d->mdiCascade = actionManager->createAction("windows_cascade");
    connect(d->mdiCascade, SIGNAL(triggered()), d->mdiArea, SLOT(cascadeSubWindows()));

    d->mdiTile = actionManager->createAction("windows_tile");
    connect(d->mdiTile, SIGNAL(triggered()), d->mdiArea, SLOT(tileSubWindows()));

    d->mdiNextWindow = actionManager->createAction("windows_next");
    connect(d->mdiNextWindow, SIGNAL(triggered()), d->mdiArea, SLOT(activateNextSubWindow()));

    d->mdiPreviousWindow = actionManager->createAction("windows_previous");
    connect(d->mdiPreviousWindow, SIGNAL(triggered()), d->mdiArea, SLOT(activatePreviousSubWindow()));

#ifdef Q_OS_ANDROID
    d->showDonationManagementDialog = actionManager->createAction("manage_donations");
    connect(d->showDonationManagementDialog, &QAction::triggered,
            this, &KisMainWindow::slotShowDonationManagementDialog);

    KisAndroidDonations *androidDonations = KisAndroidDonations::instance();
    if (androidDonations) {
        d->manageSubscriptions = actionManager->createAction("manage_subscriptions");
        connect(d->manageSubscriptions,
                &QAction::triggered,
                androidDonations,
                &KisAndroidDonations::slotManageSubscriptions);
        connect(androidDonations,
                &KisAndroidDonations::sigShowDonationManagementDialogRequested,
                this,
                &KisMainWindow::slotShowDonationManagementDialog,
                Qt::QueuedConnection);
    }
#if KRITA_QT_HAS_ANDROID_QPLATFORMSCREEN_DENSITY_ADJUSTMENT
    KisAndroidScaling *androidScaling = KisAndroidScaling::instance();
    if (androidScaling && androidScaling->isSupported()) {
        d->changeInterfaceScale = actionManager->createAction("change_interface_scale");
        connect(d->changeInterfaceScale, &QAction::triggered, this, &KisMainWindow::slotChangeInterfaceScale);
    }
#endif
#else
    d->newWindow = actionManager->createAction("view_newwindow");
    connect(d->newWindow, SIGNAL(triggered(bool)), this, SLOT(newWindow()));
#endif

    d->close = actionManager->createStandardAction(KStandardAction::Close, this, SLOT(closeCurrentWindow()));

    d->showSessionManager = actionManager->createAction("file_sessions");
    connect(d->showSessionManager, SIGNAL(triggered(bool)), this, SLOT(slotShowSessionManager()));

    d->commandBarAction = actionManager->createAction("command_bar_open");
    connect(d->commandBarAction, SIGNAL(triggered(bool)), this, SLOT(openCommandBar()));

    actionManager->createStandardAction(KStandardAction::Preferences, this, SLOT(slotPreferences()));

    for (int i = 0; i < 2; i++) {
        d->expandingSpacers[i] = new KisAction(i18n("Expanding Spacer"));
        d->expandingSpacers[i]->setDefaultWidget(new QWidget(this));
        d->expandingSpacers[i]->defaultWidget()->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        actionManager->addAction(QString("expanding_spacer_%1").arg(i), d->expandingSpacers[i]);
    }

    {
        using namespace KisWidgetConnectionUtils;

        QAction *action = actionManager->createAction("lock_toolbars");
        connectControl(action, KisToolBar::toolBarStateModel(), "toolBarsLocked");
    }
}

void KisMainWindow::applyToolBarLayout()
{
    Q_FOREACH (KisToolBar *toolBar, toolBars()) {
        toolBar->layout()->setSpacing(4);
        toolBar->setStyleSheet("QToolBar { border: none }"); // has a border in "Fusion" style that people don't like

        // Hide text for buttons with an icon in the toolbar
        Q_FOREACH (QAction *ac, toolBar->actions()){
            if (ac->icon().pixmap(QSize(1,1)).isNull() == false){
                ac->setPriority(QAction::LowPriority);
            } else {
                ac->setIcon(QIcon());
            }
        }
    }
}

void KisMainWindow::initializeGeometry()
{
    // if the user didn's specify the geometry on the command line (does anyone do that still?),
    // we first figure out some good default size and restore the x,y position. See bug 285804Z.
    KConfigGroup cfg = d->windowStateConfig;
    QByteArray geom = QByteArray::fromBase64(cfg.readEntry("ko_geometry", QByteArray()));
    if (!restoreGeometry(geom)) {
        QRect desk = this->screen()->availableGeometry();

        quint32 x = desk.x();
        quint32 y = desk.y();
        quint32 w = 0;
        quint32 h = 0;

        // Default size -- maximize on small screens, something useful on big screens
        const int deskWidth = desk.width();
        if (deskWidth > 1024) {
            // a nice width, and slightly less than total available
            // height to compensate for the window decs
            w = (deskWidth / 3) * 2;
            h = (desk.height() / 3) * 2;
        }
        else {
            w = desk.width();
            h = desk.height();
        }

        x += (desk.width() - w) / 2;
        y += (desk.height() - h) / 2;

        move(x,y);
        setGeometry(geometry().x(), geometry().y(), w, h);
    }
#ifdef Q_OS_ANDROID
    // We handle full-screening differently on Android, see viewFullScreen.
    bool fullScreen = KisAndroidUtils::isInFullScreen();
#else
    bool fullScreen = isFullScreen();
#endif
    d->fullScreenMode->setChecked(fullScreen);
}

void KisMainWindow::showManual()
{
    QDesktopServices::openUrl(QUrl("https://krimble.org"));
}

void KisMainWindow::showDockerTitleBars(bool show)
{
    Q_FOREACH (QDockWidget *dock, dockWidgets()) {
        if (dock->titleBarWidget() && !dock->titleBarWidget()->inherits("KisUtilityTitleBar")) {
            dock->titleBarWidget()->setVisible(show || dock->isFloating());
        }
    }

    KisConfig cfg(true);
    cfg.setShowDockerTitleBars(show);
}

void KisMainWindow::slotXmlGuiMakingChanges(bool finished)
{
    if (finished) {
        subWindowActivated();
    }
}

void KisMainWindow::orientationChanged()
{
    QScreen *screen = QGuiApplication::primaryScreen();

    for (QWindow* window: QGuiApplication::topLevelWindows()) {
        // Android: we shouldn't transform Window managers independent of its child
        if ((window->type() == Qt::Popup)
            && (window->flags() & Qt::FramelessWindowHint) == 0
            && (window->geometry().topLeft() != QPoint(0, 0))) {
            // We are using reversed values. Because geometry returned is not the updated
            // one, but the previous one.
            int screenHeight = screen->geometry().width();
            int screenWidth = screen->geometry().height();

            // scaling
            int new_x = (window->position().x() * screenWidth) / screenHeight;
            int new_y = (window->position().y() * screenHeight) / screenWidth;

            // window width or height shouldn't change
            int winWidth = window->geometry().width();
            int winHeight = window->geometry().height();

            // Try best to not let the window go beyond screen.
            if (new_x > screenWidth - winWidth) {
                new_x = screenWidth - winWidth;
                if (new_x < 0)
                    new_x = 0;
            }
            if (new_y > screenHeight - winHeight) {
                new_y = screenHeight - winHeight;
                if (new_y < 0)
                    new_y = 0;
            }

            window->setPosition(QPoint(new_x, new_y));
        }
    }
}

bool KisMainWindow::checkActiveBundlesAvailable()
{
    KisStorageFilterProxyModel proxy;
    proxy.setSourceModel(KisStorageModel::instance());
    proxy.setFilter(KisStorageFilterProxyModel::ByStorageType,
                    QStringList()
                    << KisResourceStorage::storageTypeToUntranslatedString(KisResourceStorage::StorageType::Bundle));

    return (proxy.rowCount() > 0);
}

bool KisMainWindow::checkPaintOpAvailable()
{
    KisPaintOpPresetResourceServer * rserver = KisResourceServerProvider::instance()->paintOpPresetServer();
    return (rserver->resourceCount() > 0);
}

// One action has only one icon override, local XML contains ActionIconOverrides like so:
// <ActionIconOverrides>
//    <Action name="erase_action" icon="wheel-sectors"/>
//    <Action name="about_krita" icon="application-exit"/>
// </ActionIconOverrides>
// This function will rerender the actions with icons in UI (toolbars, shortcuts options etc.)
void KisMainWindow::applyActionIconOverridesFromLocalXML()
{
    QString xmlPath = KoResourcePaths::locateLocal("data", "krita5.xmlgui");
    QFile file(xmlPath);
    if (!file.exists()) {
        return;
    }

    QDomDocument doc;
    if (!file.open(QIODevice::ReadOnly) || !doc.setContent(&file)) {
        return;
    }

    QDomNodeList overridesList = doc.elementsByTagName(QStringLiteral("ActionIconOverrides"));
    if (!overridesList.isEmpty()) {
        QDomElement overridesElement = overridesList.at(0).toElement();
        QDomNodeList actions = overridesElement.elementsByTagName(QStringLiteral("Action"));
        for (int i = 0; i < actions.count(); ++i) {
            QDomElement actionElement = actions.at(i).toElement();
            QString name = actionElement.attribute(QStringLiteral("name"));
            QString icon = actionElement.attribute(QStringLiteral("icon"));
            if (!name.isEmpty() && !icon.isEmpty()) {
                QAction *qa = actionCollection()->action(name);
                if (qa) {
                    qa->setIcon(KisIconUtils::loadIcon(icon));
                }
            }
        }
    }
}

void KisMainWindow::synchronizeDynamicActions()
{
    // Add all actions with a menu property to the main window
    Q_FOREACH(QAction *action, this->actionCollection()->actions()) {
        QString menuLocation = action->property("menulocation").toString();
        if (!menuLocation.isEmpty()) {
            QAction *found = 0;
            QList<QAction *> candidates = this->menuBar()->actions();
            Q_FOREACH(const QString &name, menuLocation.split("/")) {
                Q_FOREACH(QAction *candidate, candidates) {
                    if (candidate->objectName().toLower() == name.toLower()) {
                        found = candidate;
                        candidates = candidate->menu()->actions();
                        break;
                    }
                }
                if (candidates.isEmpty()) {
                    break;
                }
            }

            if (found && found->menu()) {
                QList<QAction *> existingActions = found->menu()->actions();

                if (std::find_if(existingActions.begin(),
                                 existingActions.end(),
                                 kismpl::mem_equal_to(&QAction::objectName, action->objectName()))
                    == existingActions.end()) {

                    if (std::is_sorted(existingActions.begin(),
                                       existingActions.end(),
                                       kismpl::mem_less(&QAction::objectName))) {

                        auto it = std::upper_bound(existingActions.begin(),
                                                   existingActions.end(),
                                                   action->objectName(),
                                                   kismpl::mem_less(&QAction::objectName));
                        found->menu()->insertAction(it != existingActions.end() ? *it : nullptr, action);

                    } else {
                        found->menu()->addAction(action);
                    }
                }
            }
        }
    }
}

#include <moc_KisMainWindow.cpp>
