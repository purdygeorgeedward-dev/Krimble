
#ifdef Q_OS_ANDROID
class KisFloatingDockSizeGrip : public QWidget
{
public:
    explicit KisFloatingDockSizeGrip(QWidget *parent)
        : QWidget(parent)
    {
        setFixedSize(20, 20);
        // Looked up by this name (see the topLevelChanged handler). This class has no
        // Q_OBJECT, so findChild<KisFloatingDockSizeGrip*>() would match any widget.
        setObjectName(QStringLiteral("krimbleResizeHandle"));
    }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            m_pressPos = event->globalPos();
            m_startSize = window()->size();
            event->accept();
        } else {
            event->ignore();
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (event->buttons() & Qt::LeftButton) {
            const QPoint delta = event->globalPos() - m_pressPos;
            window()->resize(qMax(1, m_startSize.width() + delta.x()),
                             qMax(1, m_startSize.height() + delta.y()));
            event->accept();
        }
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QPen pen(palette().color(QPalette::WindowText));
        pen.setWidthF(2.0);
        p.setPen(pen);
        for (int i = 1; i <= 3; ++i) {
            const qreal offset = i * 4.5;     // was i * 6 (26 px handle) and i * 8 (36 px handle)
            p.drawLine(QPointF(width() - 2.5 - offset, height() - 2.5), QPointF(width() - 2.5, height() - 2.5 - offset));
        }
    }

private:
    QPoint m_pressPos;
    QSize m_startSize;
};

// Keeps the resize handle in the lower right corner of its floating panel.
class KisFloatingDockGripPlacer : public QObject
{
public:
    KisFloatingDockGripPlacer(QWidget *dock, QWidget *grip)
        : QObject(dock)
        , m_dock(dock)
        , m_grip(grip)
    {
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_dock && (event->type() == QEvent::Resize || event->type() == QEvent::Show)) {
            m_grip->move(m_dock->width() - m_grip->width(), m_dock->height() - m_grip->height());
            m_grip->raise();
        }
        return false;
    }

private:
    QWidget *m_dock;
    QWidget *m_grip;
};

// Remembers the size a panel had while it was docked, so that it can be given
// back when the panel is detached (used for the toolbox).
class KisDockedSizeTracker : public QObject
{
public:
    explicit KisDockedSizeTracker(QDockWidget *dock)
        : QObject(dock)
        , m_dock(dock)
    {
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_dock && event->type() == QEvent::Resize && !m_dock->isFloating()) {
            m_dock->setProperty("krimbleDockedSize", m_dock->size());
        }
        if (watched == m_dock && m_dock->isFloating()
                && (event->type() == QEvent::Move || event->type() == QEvent::Resize)) {
            m_dock->setProperty("krimbleFloatingCenter", m_dock->geometry().center());
        }
        return false;
    }

private:
    QDockWidget *m_dock;
};
#endif

// Dec 11, 2026 ("We need to just pull the stacking feature."): a panel docked on a side joins a panel already there
// as a tab. Panels are no longer stacked one below another.
static bool krimbleTabIntoSide(QMainWindow *win, QDockWidget *dock, Qt::DockWidgetArea area)
{
#ifndef Q_OS_ANDROID
    // Dec 11, 2026, 6:01 PM MST ("Desktop can stack, but it makes no sense on mobile platforms"): only on Android.
    Q_UNUSED(win);
    Q_UNUSED(dock);
    Q_UNUSED(area);
    return false;
#endif
    if (!win || !dock || area == Qt::NoDockWidgetArea || dock->isFloating()
        || dock->objectName() == QLatin1String("ToolBox")) return false;
    const QList<QDockWidget *> mates = win->tabifiedDockWidgets(dock);
    if (!mates.isEmpty()) return false;   // already a tab (Qt's own drop onto a panel)
    for (QDockWidget *other : win->findChildren<QDockWidget *>(QString(), Qt::FindDirectChildrenOnly)) {
        if (other == dock || mates.contains(other) || !other->isVisible() || other->isFloating()
            || other->objectName() == QLatin1String("ToolBox") || win->dockWidgetArea(other) != area) continue;
        win->tabifyDockWidget(other, dock);
        dock->show();
        dock->raise();
        return true;
    }
    return false;
}

static void krimbleAttachDockWhereItIs(QMainWindow *win, QDockWidget *dock, const QPoint &center)
{
    const QRect windowRect = win->geometry();
    if (windowRect.width() <= 0 || windowRect.height() <= 0) {
        dock->setFloating(false);
        return;
    }
    // Set while this runs, so the "docked again" handler in createDockWidget() does not
    // start a second placement.
    dock->setProperty("krimbleAttaching", true);

    // Left or right: the side of the main window the panel is nearest to. (Panels are
    // not put above or below the canvas.)
    const qreal fx = qreal(center.x() - windowRect.left()) / windowRect.width();
    const Qt::DockWidgetArea area = (fx < 0.5) ? Qt::LeftDockWidgetArea : Qt::RightDockWidgetArea;

    QDockWidget *nearest = nullptr;
    int distance = 0;
    for (QDockWidget *other : win->findChildren<QDockWidget *>(QString(), Qt::FindDirectChildrenOnly)) {
        if (other == dock || !other->isVisible() || other->isFloating()
            || other->objectName() == QLatin1String("ToolBox") || win->dockWidgetArea(other) != area) continue;
        const QPoint otherCenter = other->mapToGlobal(other->rect().center());
        const int gap = qAbs(otherCenter.y() - center.y());
        if (!nearest || gap < distance) {
            nearest = other;
            distance = gap;
        }
    }

    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    win->addDockWidget(area, dock);
    if (nearest) win->tabifyDockWidget(nearest, dock);
    dock->setFloating(false);
    dock->show();
    dock->raise();
    dock->setProperty("krimbleAttaching", false);
    dock->setProperty("krimbleFloatingCenter", QVariant());
}

static void krimbleAttachDockWhereItIs(QMainWindow *win, QDockWidget *dock)
{
    krimbleAttachDockWhereItIs(win, dock, dock->geometry().center());
}


static int krimbleRubberBandDefault(KisConfig &cfg)
{
#ifdef Q_OS_ANDROID
    Q_UNUSED(cfg);
    return 0;
#else
    return cfg.useOpenGL();
#endif
}

static void krimbleStackToolBars(QMainWindow *win)
{
    QList<QToolBar*> top;
    Q_FOREACH (QToolBar *toolBar, win->findChildren<QToolBar*>()) {
        if (toolBar->parentWidget() == win && win->toolBarArea(toolBar) == Qt::TopToolBarArea && !toolBar->isHidden()) {
            top.append(toolBar);
        }
    }
    std::sort(top.begin(), top.end(), [](QToolBar *a, QToolBar *b) {
        if (a->geometry().y() != b->geometry().y()) return a->geometry().y() < b->geometry().y();
        return a->geometry().x() < b->geometry().x();
    });
    for (int i = 1; i < top.size(); ++i) {
        if (!win->toolBarBreak(top[i])) {
            win->insertToolBarBreak(top[i]);
        }
    }
}

#ifdef Q_OS_ANDROID
static void krimbleHideMenuShortcuts(QMenu *menu, int depth)
{
    if (!menu || depth > 6) return;
    Q_FOREACH (QAction *action, menu->actions()) {
        if (action->isShortcutVisibleInContextMenu()) {
            action->setShortcutVisibleInContextMenu(false);
        }
        if (action->menu()) krimbleHideMenuShortcuts(action->menu(), depth + 1);
    }
}
#endif

#ifdef Q_OS_ANDROID
typedef QList<QPair<QPointer<QAction>, QList<QKeySequence> > > KrimbleSavedShortcuts;
static void krimbleStripShortcuts(QMenu *menu, KrimbleSavedShortcuts *saved, int depth)
{
    if (!menu || depth > 6) return;
    Q_FOREACH (QAction *action, menu->actions()) {
        const QList<QKeySequence> keys = action->shortcuts();
        if (!keys.isEmpty()) {
            saved->append(qMakePair(QPointer<QAction>(action), keys));
            action->setShortcuts(QList<QKeySequence>());
        }
        if (action->menu()) krimbleStripShortcuts(action->menu(), saved, depth + 1);
    }
}
#endif
