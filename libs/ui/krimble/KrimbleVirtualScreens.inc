// KRIMBLE 2026-12-07 (his words, Dec 6: "Do shape extras, then multi point gradient tool, then virtual screens
// (up to 4 depending on resources), then 3d color triangle."; Nov 21 spec: "Dots make sense.").
//
// Virtual screens: up to 4 screens, each remembering one image and its own panel layout.
// Page dots sit at the bottom centre of the editor window; a tap on a dot switches screens.
// The number of screens follows the device's memory: 4 at 7.5 GB or more, 3 at 5.5 GB or more, otherwise 2.
//
// The dots are a child of the main window. The central stack controls when they are visible.

#include <QMainWindow>
#include <QMdiArea>
#include <QMouseEvent>
#include <QStackedWidget>
#include <QStatusBar>
#include <QDockWidget>
#include <QMdiSubWindow>
#include <QTabBar>
#include <QAction>
#include <QPointer>
#include <QPainter>
#include <QApplication>
#include <QResizeEvent>
#include <QTextStream>
#include <QTimer>
#include <QShowEvent>

static int krimbleVirtualScreenCount()
{
    static int count = 0;
    if (count) return count;
    count = 2;
    QFile f(QStringLiteral("/proc/meminfo"));
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&f);
        while (!in.atEnd()) {
            const QString line = in.readLine();
            if (line.startsWith(QLatin1String("MemTotal:"))) {
                const qint64 kb = line.section(QLatin1Char(' '), 1, -1, QString::SectionSkipEmpty).section(QLatin1Char(' '), 0, 0).toLongLong();
                const qreal gb = kb / (1024.0 * 1024.0);
                count = gb >= 7.5 ? 4 : (gb >= 5.5 ? 3 : 2);
                break;
            }
        }
    }
    return count;
}

// KRIMBLE 2026-12-07 9:45 PM MST: the first version below is kept, switched off. His words: "The extra screens should have
// nothing on them until you drag something over to them or send something to one, like dragging or sending the side panels
// or the toolbox or image windows to the second screen." / "They can't be copies of the main screen. It defeats the whole
// purpose of virtual screens." The first version saved and restored the whole window layout, so a new screen was a copy.
#if 0
class KrimbleScreenDots : public QWidget
{
public:
    explicit KrimbleScreenDots(QWidget *parent)
        : QWidget(parent)
        , m_screens(krimbleVirtualScreenCount())
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setFocusPolicy(Qt::NoFocus);
        setFixedSize(m_screens.size() * kCell, kCell);
        setToolTip(QStringLiteral("Screens"));
    }

    static const int kCell = 28;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        // A pill behind the dots, in the theme's own colours, so the dots read over any image.
        QColor back = palette().color(QPalette::Window);
        back.setAlpha(200);
        p.setPen(Qt::NoPen);
        p.setBrush(back);
        p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 4.5, -0.5, -4.5), (kCell - 9) / 2.0, (kCell - 9) / 2.0);

        const QColor ink = palette().color(QPalette::WindowText);
        for (int i = 0; i < m_screens.size(); ++i) {
            const QPointF c((i + 0.5) * kCell, kCell / 2.0);
            if (i == m_current) {
                p.setPen(Qt::NoPen);
                p.setBrush(ink);
                p.drawEllipse(c, 5.0, 5.0);
            } else {
                p.setPen(QPen(ink, 1.5));
                p.setBrush(m_screens[i].state.isEmpty() ? Qt::NoBrush : QBrush(QColor(ink.red(), ink.green(), ink.blue(), 90)));
                p.drawEllipse(c, 4.25, 4.25);
            }
        }
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        const int i = qBound(0, int(e->pos().x() / kCell), m_screens.size() - 1);
        switchTo(i);
        e->accept();
    }

private:
    struct Screen {
        QPointer<KisView> view;
        QByteArray state;
    };

    void switchTo(int target)
    {
        if (target == m_current) return;
        KisMainWindow *mw = qobject_cast<KisMainWindow *>(window());
        if (!mw) return;

        // Keep what this screen shows now: its image and its panel layout.
        // m_screens[m_current].view = mw->activeKisView();   // build 91 failed: activeKisView() is private
        m_screens[m_current].view = mw->activeView();
        m_screens[m_current].state = mw->saveState();

        m_current = target;
        Screen &s = m_screens[m_current];
        if (!s.state.isEmpty()) mw->restoreState(s.state);
        if (s.view) {
            QMdiSubWindow *sub = qobject_cast<QMdiSubWindow *>(s.view->parentWidget());
            if (sub && sub->mdiArea()) sub->mdiArea()->setActiveSubWindow(sub);
        }
        // A screen used for the first time starts from the screen it was opened from;
        // whatever image and panels it holds when it is left are what it remembers.
        update();
    }

    QVector<Screen> m_screens;
    int m_current {0};
};

#endif

// KRIMBLE 2026-12-07 9:45 PM MST: each screen holds only what was moved to it. A screen opened for the first time is empty.
// - Send: the panel long-press menu (KoDockWidgetTitleBar) and Window > Send Image to Screen set the property
//   "krimbleSendTo" on this widget, with "krimbleSendItem" naming the panel or image window.
// - Drag: a floating panel let go over a dot (KrimbleDockTolerance, the panels' existing filter) or an image window
//   let go over a dot (KrimbleSubWindow below) goes to that screen.
// - Whatever is showing when a screen is left belongs to that screen, so a panel opened from the menus on screen 2 stays on 2.
// - When the window closes, every screen's panels and images are put back on screen 1, so the saved layout loses nothing.
// No watcher and no event filter: the requests arrive as property changes on this widget, handled in its own event().
class KrimbleScreenDots : public QWidget
{
public:
    explicit KrimbleScreenDots(QStackedWidget *stack)
        : QWidget(stack->parentWidget())
        , m_stack(stack)
        , m_screens(krimbleVirtualScreenCount())
    {
        setObjectName(QStringLiteral("krimbleScreenDots"));
        setProperty("krimbleScreenCount", m_screens.size());
        setAttribute(Qt::WA_TranslucentBackground);
        setFocusPolicy(Qt::NoFocus);
        setFixedSize(m_screens.size() * kCell, kCell);
        setToolTip(QStringLiteral("Screens"));
        // Krimble 2026-12-08 4:35 AM MST (he said "You should be able to disable that thing just like the status bar. Not everyone needs an extra screen."):
        // View > Show Virtual Screens turns them off. Off = no dots, no Send to Screen menus, everything on screen 1. Read once; no watcher.
        KisConfig cfg(true);
        // if (!cfg.readEntry<bool>(QStringLiteral("krimbleShowVirtualScreens"), true)) {
        // Krimble 2026-12-08 4:56 AM MST (he said "Leave virtual screens off by default."): off unless turned on in View.
        if (!cfg.readEntry<bool>(QStringLiteral("krimbleShowVirtualScreens"), false)) {
            setProperty("krimbleScreensOff", true);
            setProperty("krimbleScreenCount", 1);
        }
    }

    static const int kCell = 28;

    // The screen whose dot is under a point on the screen, or -1.
    int screenAt(const QPoint &globalPos) const
    {
        if (!isVisible()) return -1;
        const QPoint local = mapFromGlobal(globalPos);
        if (!rect().contains(local)) return -1;
        return qBound(0, local.x() / kCell, m_screens.size() - 1);
    }

    void sendTo(QWidget *item, int target)
    {
        if (!item || target < 0 || target >= m_screens.size()) return;
        setHome(item, target);
        for (int i = 0; i < m_screens.size(); ++i) {
            m_screens[i].shown.removeAll(QPointer<QWidget>(item));
        }
        m_screens[target].shown.append(item);
        if (target != m_current) {
            QMdiSubWindow *sub = qobject_cast<QMdiSubWindow *>(item);
            QMdiArea *area = sub ? sub->mdiArea() : nullptr;
            const bool wasActive = area && area->activeSubWindow() == sub;
            hideItem(item);
            if (wasActive) activateFirstShown(area);
        } else {
            showItem(item);
        }
        // Krimble 2026-12-08 5:02 AM MST: a screen that got something while it was not shown has an old picture; it is dropped.
        if (target != m_current) m_screens[target].thumb = QImage();
        refreshTabBar();
        update();
        notifyPanel();
    }

    void placeOverCanvas()
    {
        if (!m_stack || m_stack->currentIndex() != 1 || property("krimbleScreensOff").toBool()) {
            hide();
            return;
        }
        const QWidget *editor = parentWidget();
        const QStatusBar *status = editor->findChild<QStatusBar *>(QString(), Qt::FindDirectChildrenOnly);
        const int bottom = status && status->isVisible() ? status->y() : editor->height();
        move(qMax(0, (editor->width() - width()) / 2), qMax(0, bottom - height() - 26));
        show();
        raise();
    }

    void switchTo(int target)
    {
        if (target == m_current || target < 0 || target >= m_screens.size()) return;
        leave(m_current);
        m_current = target;
        enter(m_current);
        placeOverCanvas();
        update();
        notifyPanel();   // Krimble 2026-12-08 5:02 AM MST
    }

    // Everything back on screen 1 (used when the window closes).
    void gatherAll()
    {
        // What the current screen shows stays as it is; what other screens hold is shown again.
        QList<QPointer<QWidget>> others;
        for (int i = 0; i < m_screens.size(); ++i) {
            if (i == m_current) continue;
            for (const QPointer<QWidget> &w : qAsConst(m_screens[i].shown)) if (w && homeOf(w) == i) others.append(w);
        }
        for (Screen &s : m_screens) { s.shown.clear(); s.active.clear(); }
        m_homes.clear();
        m_current = 0;
        for (const QPointer<QWidget> &w : qAsConst(others)) if (w) showItem(w);
        // Krimble 2026-12-08 5:02 AM MST: the thumbnails go with the screens' contents.
        for (Screen &sc : m_screens) sc.thumb = QImage();
        refreshTabBar();
        update();
        notifyPanel();
    }

    // Krimble 2026-12-08 5:02 AM MST (he asked "Can we have a panel that shows thumbnails of all virtual screens?" and said "Yes"): what the Virtual Screens panel shows.
    int screenCount() const { return m_screens.size(); }
    int currentScreen() const { return m_current; }
    bool screensOff() const { return property("krimbleScreensOff").toBool(); }
    bool screenHolds(int screen) const { return screen >= 0 && screen < m_screens.size() && holdsSomething(screen); }
    QImage thumbnail(int screen) const { return (screen >= 0 && screen < m_screens.size()) ? m_screens[screen].thumb : QImage(); }
    // The current screen's picture, taken now (the panel asks for it when it opens and after a change).
    void grabCurrentThumbnail() { grabThumb(m_current); }

protected:
    bool event(QEvent *e) override
    {
        if (e->type() == QEvent::DynamicPropertyChange) {
            const QByteArray name = static_cast<QDynamicPropertyChangeEvent *>(e)->propertyName();
            if (name == "krimbleSendTo") {
                const QVariant to = property("krimbleSendTo");
                if (to.isValid()) {
                    QWidget *item = qobject_cast<QWidget *>(property("krimbleSendItem").value<QObject *>());
                    setProperty("krimbleSendItem", QVariant());
                    setProperty("krimbleSendTo", QVariant());
                    sendTo(item, to.toInt());
                }
                return true;
            }
            // Krimble 2026-12-08 4:35 AM MST: turning the screens off puts everything back on screen 1 and hides the dots;
            // turning them on shows the dots again over the image area.
            if (name == "krimbleScreensOff") {
                const bool off = property("krimbleScreensOff").toBool();
                if (off) {
                    gatherAll();
                    setProperty("krimbleScreenCount", 1);
                    hide();
                    notifyPanel();   // Krimble 2026-12-08 5:02 AM MST
                } else {
                    setProperty("krimbleScreenCount", int(m_screens.size()));
                    placeOverCanvas();
                    notifyPanel();   // Krimble 2026-12-08 5:02 AM MST
                }
                return true;
            }
            if (name == "krimbleGatherAll") {
                if (property("krimbleGatherAll").isValid()) {
                    setProperty("krimbleGatherAll", QVariant());
                    gatherAll();
                }
                return true;
            }
        }
        return QWidget::event(e);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        // A pill behind the dots, in the theme's own colours, so the dots read over any image.
        QColor back = palette().color(QPalette::Window);
        back.setAlpha(200);
        p.setPen(Qt::NoPen);
        p.setBrush(back);
        p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 4.5, -0.5, -4.5), (kCell - 9) / 2.0, (kCell - 9) / 2.0);

        const QColor ink = palette().color(QPalette::WindowText);
        for (int i = 0; i < m_screens.size(); ++i) {
            const QPointF c((i + 0.5) * kCell, kCell / 2.0);
            if (i == m_current) {
                p.setPen(Qt::NoPen);
                p.setBrush(ink);
                p.drawEllipse(c, 5.0, 5.0);
            } else {
                // A screen that holds something shows a half-filled dot; an empty one an open ring.
                p.setPen(QPen(ink, 1.5));
                p.setBrush(holdsSomething(i) ? QBrush(QColor(ink.red(), ink.green(), ink.blue(), 90)) : QBrush(Qt::NoBrush));
                p.drawEllipse(c, 4.25, 4.25);
            }
        }
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        const int i = qBound(0, int(e->pos().x() / kCell), m_screens.size() - 1);
        switchTo(i);
        e->accept();
    }

private:
    struct Screen {
        QPointer<QMdiSubWindow> active;
        QList<QPointer<QWidget>> shown;   // what this screen shows when it is current
        QImage thumb;   // Krimble 2026-12-08 5:02 AM MST: how the screen looked when it was last shown
    };

    // Krimble 2026-12-08 5:02 AM MST: the Virtual Screens panel is told by a property on it, no filter.
    void notifyPanel()
    {
        QMainWindow *mw = mainWindow();
        QWidget *panel = mw ? mw->findChild<QWidget *>(QStringLiteral("krimbleScreensPanel")) : nullptr;
        if (panel) panel->setProperty("krimbleRefresh", true);
    }

    void grabThumb(int screen)
    {
        QMainWindow *mw = mainWindow();
        if (!mw || screen < 0 || screen >= m_screens.size() || !mw->isVisible()) return;
        m_screens[screen].thumb = mw->grab().toImage().scaled(320, 320, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    QMainWindow *mainWindow() const { return qobject_cast<QMainWindow *>(window()); }
    QMdiArea *mdiArea() const { return m_stack ? m_stack->findChild<QMdiArea *>() : nullptr; }

    QPointer<QStackedWidget> m_stack;

    QList<QWidget *> items() const
    {
        QList<QWidget *> list;
        if (QMainWindow *mw = mainWindow()) {
            Q_FOREACH (QDockWidget *dock, mw->findChildren<QDockWidget *>()) {
                // if (dock->parentWidget() == mw) list.append(dock);
                // Krimble 2026-12-08 5:02 AM MST: the Virtual Screens panel stays on every screen.
                if (dock->parentWidget() == mw && dock->objectName() != QLatin1String("KrimbleScreensDocker")) list.append(dock);
            }
        }
        if (QMdiArea *area = mdiArea()) {
            Q_FOREACH (QMdiSubWindow *sub, area->subWindowList(QMdiArea::CreationOrder)) list.append(sub);
        }
        return list;
    }

    static bool isShown(QWidget *w)
    {
        if (QDockWidget *dock = qobject_cast<QDockWidget *>(w)) return dock->toggleViewAction()->isChecked();
        return !w->isHidden();
    }

    void setTab(QMdiSubWindow *sub, bool visible)
    {
        QMdiArea *area = sub ? sub->mdiArea() : nullptr;
        if (!area || area->viewMode() != QMdiArea::TabbedView) return;
        QTabBar *bar = area->findChild<QTabBar *>();
        const int index = area->subWindowList(QMdiArea::CreationOrder).indexOf(sub);
        if (bar && index >= 0 && index < bar->count()) bar->setTabVisible(index, visible);
    }

    void hideItem(QWidget *w)
    {
        if (QMdiSubWindow *sub = qobject_cast<QMdiSubWindow *>(w)) setTab(sub, false);
        w->hide();
    }

    void showItem(QWidget *w)
    {
        w->show();
        if (QMdiSubWindow *sub = qobject_cast<QMdiSubWindow *>(w)) setTab(sub, true);
    }

    // In tabs, the tab strip shows only while the current screen has a picture.
    void refreshTabBar()
    {
        QMdiArea *area = mdiArea();
        if (!area || area->viewMode() != QMdiArea::TabbedView) return;
        QTabBar *bar = area->findChild<QTabBar *>();
        if (!bar) return;
        bool any = false;
        Q_FOREACH (QMdiSubWindow *sub, area->subWindowList()) if (!sub->isHidden()) { any = true; break; }
        // bar->setVisible(any);   // 9:55 PM: QMdiArea does not lay its tab strip out again after a hide, so it came back 0 high
        // bar->setMaximumHeight(any ? QWIDGETSIZE_MAX : 0);   // 9:58 PM: QMdiArea kept the old strip height
        // QMdiArea lays its tab strip out again when one of its tab settings changes; setting one there and back does that,
        // so the strip takes its height back after every tab was hidden.
        const bool movable = area->tabsMovable();
        area->setTabsMovable(!movable);
        area->setTabsMovable(movable);
        Q_UNUSED(bar);
        if (any && area->activeSubWindow() && !area->activeSubWindow()->isHidden()) {
            area->activeSubWindow()->showMaximized();   // a tab shown again is laid out as a tab, not as a loose window
        }
    }

    void activateFirstShown(QMdiArea *area)
    {
        if (!area) return;
        Q_FOREACH (QMdiSubWindow *sub, area->subWindowList(QMdiArea::ActivationHistoryOrder)) {
            if (!sub->isHidden()) { area->setActiveSubWindow(sub); return; }
        }
    }

    int homeOf(QWidget *w) const
    {
        for (const auto &entry : m_homes) if (entry.first == w) return entry.second;
        return -1;
    }

    void setHome(QWidget *w, int screen)
    {
        for (auto &entry : m_homes) if (entry.first == w) { entry.second = screen; return; }
        m_homes.append(qMakePair(QPointer<QWidget>(w), screen));
    }

    bool holdsSomething(int screen) const
    {
        for (const QPointer<QWidget> &w : m_screens[screen].shown) if (w && homeOf(w) == screen) return true;
        return false;
    }

    void leave(int screen)
    {
        grabThumb(screen);   // Krimble 2026-12-08 5:02 AM MST: its picture, before anything is hidden
        Screen &s = m_screens[screen];
        s.shown.clear();
        Q_FOREACH (QWidget *w, items()) {
            if (isShown(w)) {
                setHome(w, screen);
                s.shown.append(w);
            }
        }
        QMdiArea *area = mdiArea();
        s.active = area ? area->activeSubWindow() : nullptr;
        for (const QPointer<QWidget> &w : qAsConst(s.shown)) if (w) hideItem(w);
        // Drop panels and windows that have closed since.
        for (int i = m_homes.size() - 1; i >= 0; --i) if (!m_homes[i].first) m_homes.removeAt(i);
    }

    void enter(int screen)
    {
        Screen &s = m_screens[screen];
        for (const QPointer<QWidget> &w : qAsConst(s.shown)) {
            if (w && homeOf(w) == screen) showItem(w);
        }
        QMdiArea *area = mdiArea();
        if (area) {
            if (s.active && !s.active->isHidden()) area->setActiveSubWindow(s.active);
            else activateFirstShown(area);
        }
        refreshTabBar();
    }

    QVector<Screen> m_screens;
    QVector<QPair<QPointer<QWidget>, int>> m_homes;
    int m_current {0};
};

// KRIMBLE 2026-12-08 5:02 AM MST (he asked "Can we have a panel that shows thumbnails of all virtual screens?" and said "Yes"):
// the Virtual Screens panel. One thumbnail per screen, top to bottom; a tap switches to that screen. The current screen's
// picture is taken when the panel opens and after each switch or send; the others show how they looked when last left.
// It is told about changes by a property the dots set on it ("krimbleRefresh"), no filter, no timer that repeats.
class KrimbleScreensView : public QWidget
{
public:
    explicit KrimbleScreensView(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setObjectName(QStringLiteral("krimbleScreensPanel"));
        setMinimumSize(80, 80);
    }

    QSize sizeHint() const override { return QSize(220, 300); }

protected:
    bool event(QEvent *e) override
    {
        if (e->type() == QEvent::DynamicPropertyChange
            && static_cast<QDynamicPropertyChangeEvent *>(e)->propertyName() == "krimbleRefresh") {
            if (property("krimbleRefresh").isValid()) {
                setProperty("krimbleRefresh", QVariant());
                refresh();
            }
            return true;
        }
        return QWidget::event(e);
    }

    void showEvent(QShowEvent *e) override
    {
        QWidget::showEvent(e);
        refresh();
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        const QColor ink = palette().color(QPalette::WindowText);
        KrimbleScreenDots *d = dots();
        if (!d || d->screensOff()) {
            p.setPen(ink);
            p.drawText(rect().adjusted(8, 8, -8, -8), Qt::AlignCenter | Qt::TextWordWrap,
                       i18n("Virtual Screens are off. Turn them on in the View menu."));
            return;
        }
        for (int i = 0; i < d->screenCount(); ++i) {
            const QRect r = cell(i, d->screenCount());
            // the label is as wide as its column, so it is never cut
            const int colW = width() / qMax(1, m_cols);
            const QRect labelRect(r.center().x() - colW / 2, r.bottom() + 2, colW, kLabel - 2);
            p.setPen(ink);
            p.drawText(labelRect, Qt::AlignHCenter | Qt::AlignTop, i18n("Screen %1", i + 1));
            const QImage img = d->thumbnail(i);
            if (!img.isNull()) {
                p.drawImage(r, img);
            } else {
                p.setPen(Qt::NoPen);
                p.setBrush(palette().color(QPalette::Base));
                p.drawRect(r);
                p.setPen(palette().color(QPalette::Mid));
                p.drawText(r, Qt::AlignCenter | Qt::TextWordWrap, d->screenHolds(i) ? i18n("Tap to see") : i18n("Empty"));
            }
            p.setBrush(Qt::NoBrush);
            if (i == d->currentScreen()) {
                p.setPen(QPen(palette().color(QPalette::Highlight), 3));
                p.drawRect(QRectF(r).adjusted(-1.5, -1.5, 1.5, 1.5));
            } else {
                p.setPen(QPen(palette().color(QPalette::Mid), 1));
                p.drawRect(QRectF(r).adjusted(-0.5, -0.5, 0.5, 0.5));
            }
        }
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        KrimbleScreenDots *d = dots();
        if (!d || d->screensOff()) return;
        for (int i = 0; i < d->screenCount(); ++i) {
            if (cell(i, d->screenCount()).adjusted(0, 0, 0, kLabel).contains(e->pos())) {
                if (i == d->currentScreen()) refresh();
                else d->switchTo(i);   // the dots tell this panel, which takes the new picture
                e->accept();
                return;
            }
        }
    }

private:
    static const int kLabel = 20;
    static const int kGap = 8;
    mutable int m_cols {1};

    KrimbleScreenDots *dots() const
    {
        for (QWidget *w = parentWidget(); w; w = w->parentWidget()) {
            if (QMainWindow *mw = qobject_cast<QMainWindow *>(w)) {
                return mw->findChild<KrimbleScreenDots *>(QStringLiteral("krimbleScreenDots"));
            }
        }
        return nullptr;
    }

    // Each thumbnail keeps the window's shape. The thumbnails are set in the number of columns that makes them
    // largest in the panel's width and height (one column in a tall panel, side by side in a wide one).
    QRect cell(int i, int count) const
    {
        KrimbleScreenDots *d = dots();
        QMainWindow *mw = d ? qobject_cast<QMainWindow *>(d->window()) : nullptr;
        const qreal aspect = (mw && mw->width() > 0) ? qreal(mw->height()) / mw->width() : 0.6;
        count = qMax(1, count);
        int bestW = 0, bestCols = 1;
        for (int cols = 1; cols <= count; ++cols) {
            const int rows = (count + cols - 1) / cols;
            const int availW = (width() - kGap) / cols - kGap;
            const int availH = (height() - kGap) / rows - kLabel - kGap;
            if (availW < 10 || availH < 10) continue;
            int w = availW;
            if (qRound(w * aspect) > availH) w = qRound(availH / aspect);
            if (w > bestW) { bestW = w; bestCols = cols; }
        }
        m_cols = bestCols;
        const int w = qMax(10, bestW);
        const int h = qMax(6, qRound(w * aspect));
        const int col = i % bestCols, row = i / bestCols;
        const int colW = width() / bestCols;
        const int x = col * colW + (colW - w) / 2;
        const int y = kGap + row * (h + kLabel + kGap);
        return QRect(x, y, w, h);
    }

    void refresh()
    {
        update();
        if (!isVisible()) return;
        // A moment later, so panels and windows just shown are laid out before the picture is taken.
        QTimer::singleShot(150, this, [this]() {
            KrimbleScreenDots *d = dots();
            if (d && !d->screensOff() && isVisible()) d->grabCurrentThumbnail();
            update();
        });
    }
};

// KRIMBLE 2026-12-07 9:45 PM MST: an image window let go over a screen dot goes to that screen, and goes back to where
// the drag started so it sits there on its new screen. Its own mouse handlers, no filter.
class KrimbleSubWindow : public QMdiSubWindow
{
public:
    explicit KrimbleSubWindow(QWidget *parent = nullptr)
        : QMdiSubWindow(parent) {}

protected:
    void mousePressEvent(QMouseEvent *e) override
    {
        m_pressGeometry = geometry();
#ifdef Q_OS_ANDROID
        if (e->button() == Qt::LeftButton && !isMaximized() && !isMinimized()
                && mdiArea() && mdiArea()->viewMode() == QMdiArea::SubWindowView) {
            const int frame = style()->pixelMetric(QStyle::PM_MdiSubWindowFrameWidth, nullptr, this);
            if (frame > 0 && rect().contains(e->pos())
                    && !rect().adjusted(frame, frame, -frame, -frame).contains(e->pos())) {
                // Qt initializes its native resize operation on a mouse move
                // without a held button. A finger can press the edge without
                // any preceding hover, so prime that operation at the press.
                // Keep the real Qt geometry, frame, and rubber-band settings.
                QMouseEvent hover(QEvent::MouseMove, QPointF(e->pos()), QPointF(e->globalPos()),
                                  Qt::NoButton, Qt::NoButton, e->modifiers());
                QMdiSubWindow::mouseMoveEvent(&hover);
            }
        }
#endif
        QMdiSubWindow::mousePressEvent(e);
    }

    void mouseReleaseEvent(QMouseEvent *e) override
    {
        QMdiSubWindow::mouseReleaseEvent(e);
        if (isMaximized() || !m_pressGeometry.isValid() || geometry() == m_pressGeometry) return;
        // Resizing across a virtual-screen dot is not a title-bar move.
        if (size() != m_pressGeometry.size()) return;
        QWidget *top = window();
        KrimbleScreenDots *dots = top ? top->findChild<KrimbleScreenDots *>(QStringLiteral("krimbleScreenDots")) : nullptr;
        const int target = dots ? dots->screenAt(e->globalPos()) : -1;
        if (target < 0) return;
        setGeometry(m_pressGeometry);
        dots->sendTo(this, target);
    }

private:
    QRect m_pressGeometry;
};

class KrimbleScreenStack : public QStackedWidget
{
public:
    explicit KrimbleScreenStack(QWidget *parent)
        : QStackedWidget(parent)
    {
        m_dots = new KrimbleScreenDots(this);
        m_dots->hide();
        QObject::connect(this, &QObject::destroyed, m_dots.data(), &QObject::deleteLater);
        QObject::connect(this, &QStackedWidget::currentChanged, m_dots.data(), [this](int) { placeDots(); });
    }

    void placeDots()
    {
        if (m_dots) m_dots->placeOverCanvas();
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QStackedWidget::resizeEvent(event);
        placeDots();
    }

private:
    QPointer<KrimbleScreenDots> m_dots;
};
