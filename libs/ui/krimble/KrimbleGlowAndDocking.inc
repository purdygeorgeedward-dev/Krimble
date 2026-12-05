
#ifdef Q_OS_ANDROID
static void krimbleSetButtonGlow(QAbstractButton *button, bool on)
{
    if (on) {
        if (button->graphicsEffect()) return;
        QGraphicsDropShadowEffect *glow = new QGraphicsDropShadowEffect(button);
        glow->setColor(QColor(11, 135, 221, 230));
        glow->setBlurRadius(18);
        glow->setOffset(0, 0);
        button->setGraphicsEffect(glow);
    } else if (qobject_cast<QGraphicsDropShadowEffect*>(button->graphicsEffect())) {
        button->setGraphicsEffect(nullptr);
    }
}

static bool krimbleAquaButtonEligible(QAbstractButton *button)
{
    if (!button) return false;
    if (QPushButton *push = qobject_cast<QPushButton*>(button)) {
        if (!push->isCheckable() || push->isChecked()) return push->isEnabled() && !push->isFlat();
    }
    if (!button->isCheckable() || !button->isChecked()) return false;
    if (QToolButton *tool = qobject_cast<QToolButton*>(button)) {
        if (tool->menu() && tool->popupMode() == QToolButton::MenuButtonPopup) return false;
        return true;
    }
    return qobject_cast<QPushButton*>(button) != nullptr;
}

static void krimblePaintAquaButton(QAbstractButton *button)
{
    QPainter p(button);
    const QRectF r = QRectF(button->rect()).adjusted(1, 1, -1, -1);
    const qreal radius = qMin(r.width(), r.height()) * 0.22;
    // krimblePaintAqua(p, r, radius, button->isDown() ? QColor(0x00, 0x57, 0xe0) : QColor(11, 135, 221));
    Q_UNUSED(radius);   // 2026-12-01 (George: "No Aqua!!!"): no aqua; this painter is unhooked (line ~208)
    if (button->isDown()) {
        p.save();
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(QColor(0x9b, 0xe8, 0xff), 3));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r.adjusted(1.5, 1.5, -1.5, -1.5), radius - 1.5, radius - 1.5);
        p.restore();
    }
    if (QToolButton *tool = qobject_cast<QToolButton*>(button)) {
        QStyleOptionToolButton opt;
        opt.initFrom(tool);
        opt.rect = tool->rect();
        opt.icon = tool->icon();
        opt.iconSize = tool->iconSize();
        opt.text = tool->text();
        opt.toolButtonStyle = tool->toolButtonStyle();
        opt.font = tool->font();
        opt.arrowType = tool->arrowType();
        if (opt.arrowType != Qt::NoArrow) opt.features |= QStyleOptionToolButton::Arrow;
        opt.state |= QStyle::State_On;
        opt.palette.setColor(QPalette::ButtonText, Qt::white);
        tool->style()->drawControl(QStyle::CE_ToolButtonLabel, &opt, &p, tool);
    } else if (QPushButton *push = qobject_cast<QPushButton*>(button)) {
        QStyleOptionButton opt;
        opt.initFrom(push);
        opt.text = push->text();
        opt.icon = push->icon();
        opt.iconSize = push->iconSize();
        opt.state |= QStyle::State_On;
        opt.palette.setColor(QPalette::ButtonText, Qt::white);
        push->style()->drawControl(QStyle::CE_PushButtonLabel, &opt, &p, push);
    }
}

class KrimbleAquaButtonPainter : public QObject
{
public:
    explicit KrimbleAquaButtonPainter(QObject *parent) : QObject(parent) {}
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::Paint) {
            QAbstractButton *button = static_cast<QAbstractButton*>(watched);
            if (qApp->property("krimbleCyberTheme").toBool()) return false;
            if (krimbleAquaButtonEligible(button)) {
                krimblePaintAquaButton(button);
                return true;
            }
        }
        return false;
    }
};

class KrimbleScrollBarGrip : public QObject
{
public:
    explicit KrimbleScrollBarGrip(QObject *parent) : QObject(parent) {}
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() != QEvent::Paint || m_busy) return false;
        QScrollBar *bar = qobject_cast<QScrollBar*>(watched);
        if (!bar || bar->maximum() <= bar->minimum()) return false;
        m_busy = true;
        watched->event(event);
        m_busy = false;
        QStyleOptionSlider opt;
        opt.initFrom(bar);
        opt.orientation = bar->orientation();
        opt.minimum = bar->minimum();
        opt.maximum = bar->maximum();
        opt.sliderPosition = bar->sliderPosition();
        opt.sliderValue = bar->value();
        opt.pageStep = bar->pageStep();
        opt.singleStep = bar->singleStep();
        opt.upsideDown = bar->invertedAppearance();
        opt.subControls = QStyle::SC_All;
        const QRectF handle = bar->style()->subControlRect(QStyle::CC_ScrollBar, &opt, QStyle::SC_ScrollBarSlider, bar);
        if (handle.width() < 6 || handle.height() < 6) return true;
        const QColor base = bar->palette().color(QPalette::Window);
        const QColor light = base.lighter(165);
        const QColor dark = base.darker(230);
        QPainter p(bar);
        const QRectF r = handle.adjusted(0.5, 0.5, -0.5, -0.5);
        p.setPen(QPen(light, 1));
        p.drawLine(r.topLeft(), r.topRight());
        p.drawLine(r.topLeft(), r.bottomLeft());
        p.setPen(QPen(dark, 1));
        p.drawLine(r.bottomLeft(), r.bottomRight());
        p.drawLine(r.topRight(), r.bottomRight());
        const bool vertical = bar->orientation() == Qt::Vertical;
        const qreal gap = 3.0;
        const int ridges = qMax(2, int((vertical ? handle.height() : handle.width()) * 0.40 / gap));
        const qreal across = (vertical ? handle.width() : handle.height()) * 0.55;
        const QPointF c = handle.center();
        for (int i = 0; i < ridges; ++i) {
            const qreal offset = (i - (ridges - 1) / 2.0) * gap;
            if (vertical) {
                const qreal y = qRound(c.y() + offset);
                p.setPen(QPen(light, 1));
                p.drawLine(QPointF(c.x() - across / 2, y), QPointF(c.x() + across / 2, y));
                p.setPen(QPen(dark, 1));
                p.drawLine(QPointF(c.x() - across / 2, y + 1), QPointF(c.x() + across / 2, y + 1));
            } else {
                const qreal x = qRound(c.x() + offset);
                p.setPen(QPen(light, 1));
                p.drawLine(QPointF(x, c.y() - across / 2), QPointF(x, c.y() + across / 2));
                p.setPen(QPen(dark, 1));
                p.drawLine(QPointF(x + 1, c.y() - across / 2), QPointF(x + 1, c.y() + across / 2));
            }
        }
        return true;
    }
private:
    bool m_busy {false};
};

static void krimbleMenuBottomRoom(QMenu *menu)
{
    if (!menu) return;
    menu->setProperty("krimbleMenuRoom", true);
    menu->setContentsMargins(0, 0, 0, 16);
}

class KrimbleCyberTabPainter : public QObject
{
public:
    explicit KrimbleCyberTabPainter(QObject *parent) : QObject(parent) {}
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() != QEvent::Paint || !qApp->property("krimbleCyberTheme").toBool()) return false;
        QTabBar *bar = qobject_cast<QTabBar*>(watched);
        if (!bar) return false;
        QPainter p(bar);
        QFont font(QStringLiteral("Rajdhani"));
        font.setWeight(QFont::DemiBold);
        for (int i = 0; i < bar->count(); ++i) {
            QRect r = bar->tabRect(i);
            r.setWidth(r.width() - 1);
            krimbleCyberPaintTab(p, QRectF(r), i == bar->currentIndex(), bar->tabText(i), font);
        }
        return true;
    }
};

class KrimbleGlowFilter : public QObject
{
public:
    explicit KrimbleGlowFilter(QObject *parent) : QObject(parent), m_painter(new KrimbleAquaButtonPainter(this)), m_grip(new KrimbleScrollBarGrip(this)) {}
    void hookScrollBar(QScrollBar *bar)
    {
        if (!bar || bar->property("krimbleGripHooked").toBool()) return;
        bar->setProperty("krimbleGripHooked", true);
        bar->installEventFilter(m_grip);
        bar->update();
    }
    void hook(QAbstractButton *button)
    {
        if (!button || button->property("krimbleGlowHooked").toBool()) return;
        if (!button->isCheckable() && !qobject_cast<QPushButton*>(button)) return;
        if (QPushButton *push = qobject_cast<QPushButton*>(button)) {
            if (QByteArray(push->metaObject()->className()) != "QPushButton" || !push->styleSheet().isEmpty()) return;
        }
        if (!qobject_cast<QToolButton*>(button) && !qobject_cast<QPushButton*>(button)) return;
        if (QByteArray(button->metaObject()->className()) == "KoToolBoxButton") return;
        if (KoGroupButton *grouped = qobject_cast<KoGroupButton*>(button)) {
            if (grouped->groupPosition() != KoGroupButton::NoGroup) return;
        }
        button->setProperty("krimbleGlowHooked", true);
        krimbleSetButtonGlow(button, false);
        // Krimble 2026-11-29 (George: "Fix it in .80 please." - outline buttons, solid blue selections): the aqua painter
        // watcher is no longer hooked; the app style (KrimbleScrollBarStyle.h) draws buttons once. Kept, commented out:
        // QObject::connect(button, &QAbstractButton::toggled, button, [button](bool) { button->update(); });
        // button->installEventFilter(m_painter);
        button->update();
    }
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::Polish) {
            if (QAbstractButton *button = qobject_cast<QAbstractButton*>(watched)) hook(button);
            if (QTabBar *tabs = qobject_cast<QTabBar*>(watched)) {
                if (qobject_cast<QMainWindow*>(tabs->parentWidget()) && !tabs->property("krimbleCyberTabs").toBool()) {
                    tabs->setProperty("krimbleCyberTabs", true);
                    tabs->installEventFilter(new KrimbleCyberTabPainter(tabs));
                }
            }
            if (QMenu *menu = qobject_cast<QMenu*>(watched)) {
                if (qApp->property("krimbleSeeThroughMenus").toBool() && !menu->testAttribute(Qt::WA_TranslucentBackground)) menu->setAttribute(Qt::WA_TranslucentBackground);
                if (!menu->property("krimbleMenuDecor").toBool()) {
                    menu->setProperty("krimbleMenuDecor", true);
                    menu->installEventFilter(new KrimbleMenuColumnDividers(menu));
                    krimbleMenuBottomRoom(menu);
                }
            }
        }
        if (event->type() == QEvent::Show) {
            if (QMenu *menu = qobject_cast<QMenu*>(watched)) {
                if (!menu->property("krimbleMenuRoom").toBool()) {
                    krimbleMenuBottomRoom(menu);
                    menu->resize(menu->sizeHint());
                }
            }
        }
        return false;
    }
private:
    KrimbleAquaButtonPainter *m_painter;
    KrimbleScrollBarGrip *m_grip;
};

static void krimbleInstallSelectionGlow(KisMainWindow *win)
{
    Q_FOREACH (QWidget *krimbleWidget, QApplication::allWidgets()) {
        if (QMenu *menu = qobject_cast<QMenu*>(krimbleWidget)) {
            if (!menu->property("krimbleMenuRoom").toBool()) krimbleMenuBottomRoom(menu);
        }
    }
    if (win->findChild<KrimbleGlowFilter*>(QStringLiteral("krimbleGlowFilter"))) return;
    KrimbleGlowFilter *filter = new KrimbleGlowFilter(win);
    filter->setObjectName(QStringLiteral("krimbleGlowFilter"));
    qApp->installEventFilter(filter);
    Q_FOREACH (QAbstractButton *button, win->findChildren<QAbstractButton*>()) {
        filter->hook(button);
    }
}

static void krimbleInstallHexMenus(KisMainWindow *win)
{
    static bool s_hexFollowHooked = false;
    if (!s_hexFollowHooked) {
        s_hexFollowHooked = true;
        krimbleHexLoadState();
        QObject::connect(win, &KisMainWindow::activeViewChanged, win, [win]() {
            QTimer::singleShot(300, win, [win]() { krimbleHexFollowView(win); });
        });
    }
    Q_FOREACH (QAction *top, win->menuBar()->actions()) {
        QMenu *menu = top->menu();
        if (!menu || menu->property("krimbleHexMenus").toBool()) continue;
        QString topTitle = top->text();
        topTitle.remove(QLatin1Char('&'));
        const bool isView = (topTitle == QLatin1String("View"));
        const bool isLayer = (topTitle == QLatin1String("Layer"));
        if (!isView && !isLayer) continue;
        menu->setProperty("krimbleHexMenus", true);
        QObject::connect(menu, &QMenu::aboutToShow, menu, [win, menu, isView, isLayer]() {
            Q_FOREACH (QAction *action, menu->actions()) {
                QString text = action->text();
                text.remove(QLatin1Char('&'));
                QMenu *sub = action->menu();
                if (!sub) continue;
                if (isView && text == QLatin1String("Show")) {
                    if (sub->findChild<QAction*>(QStringLiteral("krimbleHex"))) {
                        QAction *hexAction = sub->findChild<QAction*>(QStringLiteral("krimbleHex"));
                        KrimbleHexDecoration *deco = krimbleHexDecorationOf(win, false);
                        QSignalBlocker blocker(hexAction);
                        hexAction->setChecked(deco && deco->visible());
                        if (QAction *lockAct = sub->findChild<QAction*>(QStringLiteral("krimbleHexLock"))) {
                            QSignalBlocker lockBlocker(lockAct);
                            lockAct->setChecked(krimbleHexLocked());
                        }
                        continue;
                    }
                    QAction *hexAction = new QAction(i18n("Hex"), sub);
                    hexAction->setObjectName(QStringLiteral("krimbleHex"));
                    hexAction->setCheckable(true);
                    QObject::connect(hexAction, &QAction::toggled, win, [win](bool on) {
                        g_krimbleHexOn = on;
                        krimbleHexSaveState();
                        KrimbleHexDecoration *deco = krimbleHexDecorationOf(win, on);
                        if (!deco) return;
                        deco->size = g_krimbleHexSize;
                        deco->flatTop = g_krimbleHexFlat;
                        deco->lineWidth = g_krimbleHexLineWidth;
                        deco->lineColor = g_krimbleHexLineColor;
                        deco->setVisible(on);
                        KisViewManager *manager = win->viewManager();
                        KisCanvas2 *hexCanvas = (manager && win->activeView()) ? win->activeView()->canvasBase() : nullptr;
                        if (on && hexCanvas && hexCanvas->canvasWidget() && !krimbleHexLocked()) {
                            deco->adjusting = true;
                            KrimbleHexAdjustFilter *adjustFilter = new KrimbleHexAdjustFilter(hexCanvas->canvasWidget(), deco, hexCanvas);
                            adjustFilter->setOnDrop([win]() {
                                if (QMessageBox::question(win, i18n("Hex Pattern"),
                                        i18n("Make this a layer? It is a transparent vector layer with the hexes at the size you set."),
                                        QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
                                    krimbleMakeHexLayer(win);
                                }
                            });
                        } else {
                            deco->adjusting = false;
                        }
                        if (hexCanvas) hexCanvas->updateCanvas();
                    });
                    QAction *sizeAction = new QAction(i18n("Hex Size..."), sub);
                    sizeAction->setObjectName(QStringLiteral("krimbleHexSize"));
                    QObject::connect(sizeAction, &QAction::triggered, win, [win]() {
                        if (krimbleHexRefuseWhenLocked(win, i18n("Hex Size"))) return;
                        qreal thickness = g_krimbleHexThickness;
                        QColor color = g_krimbleHexColor;
                        if (!krimbleAskHex(win, false, &g_krimbleHexSize, &g_krimbleHexFlat, &thickness, &color)) return;
                        krimbleHexSaveState();
                        KrimbleHexDecoration *deco = krimbleHexDecorationOf(win, false);
                        if (deco) {
                            deco->size = g_krimbleHexSize;
                            deco->flatTop = g_krimbleHexFlat;
                            KisViewManager *manager = win->viewManager();
                            if (manager && win->activeView() && win->activeView()->canvasBase()) win->activeView()->canvasBase()->updateCanvas();
                        }
                    });
                    QAction *linesAction = new QAction(i18n("Hex Lines..."), sub);
                    linesAction->setObjectName(QStringLiteral("krimbleHexLines"));
                    QObject::connect(linesAction, &QAction::triggered, win, [win]() {
                        if (krimbleHexRefuseWhenLocked(win, i18n("Hex Lines"))) return;
                        auto apply = [win]() {
                            KrimbleHexDecoration *deco = krimbleHexDecorationOf(win, false);
                            if (deco) {
                                deco->lineWidth = g_krimbleHexLineWidth;
                                deco->lineColor = g_krimbleHexLineColor;
                                if (win->activeView() && win->activeView()->canvasBase()) win->activeView()->canvasBase()->updateCanvas();
                            }
                        };
                        if (krimbleAskHexLines(win, &g_krimbleHexLineWidth, &g_krimbleHexLineColor, apply)) {
                            krimbleHexSaveState();
                        }
                    });
                    QAction *lockAction = new QAction(i18n("Lock Hex Settings"), sub);
                    lockAction->setObjectName(QStringLiteral("krimbleHexLock"));
                    lockAction->setCheckable(true);
                    lockAction->setChecked(krimbleHexLocked());
                    QObject::connect(lockAction, &QAction::toggled, win, [](bool on) { krimbleHexSetLocked(on); });
                    sub->addAction(hexAction);
                    sub->addAction(sizeAction);
                    sub->addAction(linesAction);
                    sub->addAction(lockAction);
                } else if (isLayer && text == QLatin1String("New")) {
                    if (!sub->findChild<QAction*>(QStringLiteral("krimbleStarLayer"))) {
                        QAction *starAction = new QAction(i18n("Star..."), sub);
                        starAction->setObjectName(QStringLiteral("krimbleStarLayer"));
                        QObject::connect(starAction, &QAction::triggered, win, [win]() { krimbleMakeStarLayer(win); });
                        sub->addAction(starAction);
                    }
                    if (sub->findChild<QAction*>(QStringLiteral("krimbleHexLayer"))) continue;
                    QAction *layerAction = new QAction(i18n("Hex Pattern..."), sub);
                    layerAction->setObjectName(QStringLiteral("krimbleHexLayer"));
                    QObject::connect(layerAction, &QAction::triggered, win, [win]() { krimbleMakeHexLayer(win); });
                    sub->addAction(layerAction);
                }
            }
        });
    }
}

class KrimbleMdiTitleStyle : public QProxyStyle
{
public:
    // KrimbleMdiTitleStyle() : QProxyStyle(QApplication::style()->objectName()) {}
    // Krimble 2026-12-01 (George, .85 c66ebcb: "9. There are tiny little skinny scrollbars on the images in tab view, and with no
    // ridge lines for grips. Fix it so all scrollbars everywhere in the app look the same. Always"): this style is set on each
    // image window, and with the app's style sheet everything inside the window (the image area's scroll bars too) inherits it.
    // It was built on a plain base style, so those scroll bars skipped the app style: thin, no ridges. It is now built on the
    // same chain as the app style (KisApplication.cpp), so the image's scroll bars are the app's: 24 wide, with ridges.
    KrimbleMdiTitleStyle() : QProxyStyle(new KrimbleScrollBarStyle(new KisWideDockSeparatorStyle(QApplication::style()))) {}
    // 2026-12-01: the old drawing, before George's answers on the image title bar (commented, not deleted):
    // int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override
    // {
    //     const int base = QProxyStyle::pixelMetric(metric, option, widget);
    //     if (metric == QStyle::PM_TitleBarHeight) return int(base * 1.25);
    //     return base;
    // }
    // void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override
    // {
    //     if (control == QStyle::CC_TitleBar) {
    //         if (const QStyleOptionTitleBar *titleBar = qstyleoption_cast<const QStyleOptionTitleBar*>(option)) {
    //             QStyleOptionTitleBar copy(*titleBar);
    //             copy.palette.setColor(QPalette::Highlight, QColor(55, 57, 82));
    //             copy.palette.setColor(QPalette::HighlightedText, QColor(230, 230, 230));
    //             const QString title = copy.text;
    //             copy.text = QString();
    //             copy.subControls &= ~QStyle::SC_TitleBarSysMenu;
    //             QProxyStyle::drawComplexControl(control, &copy, painter, widget);
    //             if (!titleBar->icon.isNull()) {
    //                 const int kSize = QProxyStyle::pixelMetric(QStyle::PM_SmallIconSize, titleBar, widget);
    //                 const qreal dpr = widget ? widget->devicePixelRatioF() : qApp->devicePixelRatio();
    //                 const QPixmap kPix = titleBar->icon.pixmap(kSize, kSize);
    //                 const QImage kImage = kPix.toImage().convertToFormat(QImage::Format_ARGB32);
    //                 int kBlank = kImage.width();
    //                 for (int y = 0; y < kImage.height(); ++y) {
    //                     for (int x = 0; x < kBlank; ++x) {
    //                         if (qAlpha(kImage.pixel(x, y)) > 40) { kBlank = x; break; }
    //                     }
    //                 }
    //                 if (kBlank >= kImage.width()) kBlank = 0;
    //                 const qreal kPixDpr = qMax<qreal>(1.0, kPix.devicePixelRatioF());
    //                 const qreal kLeft = titleBar->rect.left() + 17.0 / qMax<qreal>(1.0, dpr) - kBlank / kPixDpr;
    //                 const QRectF kRect(kLeft, titleBar->rect.top() + (titleBar->rect.height() - kSize) / 2.0, kSize, kSize);
    //                 painter->drawPixmap(kRect, kPix, QRectF(QPointF(0, 0), QSizeF(kPix.size())));
    //             }
    //             const QRect textRect = subControlRect(control, titleBar, QStyle::SC_TitleBarLabel, widget);
    //             painter->save();
    //             QFont titleFont = painter->font();
    //             titleFont.setBold(true);
    //             painter->setFont(titleFont);
    //             painter->setPen(QColor(230, 230, 230));
    //             painter->drawText(textRect, Qt::AlignHCenter | Qt::AlignVCenter,
    //                               QFontMetrics(titleFont).elidedText(title, Qt::ElideRight, textRect.width()));
    //             painter->restore();
    //             return;
    //         }
    //     }
    //     QProxyStyle::drawComplexControl(control, option, painter, widget);
    // }
    // 2026-12-01 (George: "The title bar is too tall also."): the image window's title bar was made 1.25 times the normal height;
    // it is back to the normal height
    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override
    {
        return QProxyStyle::pixelMetric(metric, option, widget);
    }

    // 2026-12-01 (George: "The icon on the image title bar is too small because it does not scale to fit the title bar." and "The X on
    // the title bar is too far to the right."): the title bar's parts are placed here, so the drawing and the taps agree. The icon is a
    // square as tall as the bar less a small margin, its left edge the same distance in from the window's left edge as the X's right
    // edge is in from the window's right edge (the X sat almost against the right edge)
    static qreal krimbleDpr(const QWidget *widget) { return qMax<qreal>(1.0, widget ? widget->devicePixelRatioF() : qApp->devicePixelRatio()); }
    static int krimbleEdge(const QWidget *widget) { return qRound(17.0 / krimbleDpr(widget)); }
    static bool krimbleRightButton(SubControl sc)
    {
        return sc == SC_TitleBarCloseButton || sc == SC_TitleBarMaxButton || sc == SC_TitleBarMinButton || sc == SC_TitleBarNormalButton
            || sc == SC_TitleBarShadeButton || sc == SC_TitleBarUnshadeButton || sc == SC_TitleBarContextHelpButton;
    }
    QRect krimbleIconRect(const QStyleOptionTitleBar *tb, const QWidget *widget) const
    {
        const int margin = qMax(1, tb->rect.height() / 8);
        const int side = qMax(1, tb->rect.height() - 2 * margin);
        return QRect(tb->rect.left() + krimbleEdge(widget), tb->rect.top() + margin, side, side);
    }
    int krimbleRightShift(const QStyleOptionTitleBar *tb, const QWidget *widget) const
    {
        const QRect close = QProxyStyle::subControlRect(CC_TitleBar, tb, SC_TitleBarCloseButton, widget);
        if (!close.isValid()) return 0;
        return qMax(0, krimbleEdge(widget) - (tb->rect.right() - close.right()));
    }
    QRect subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl sc, const QWidget *widget = nullptr) const override
    {
        QRect r = QProxyStyle::subControlRect(control, option, sc, widget);
        if (control != CC_TitleBar) return r;
        const QStyleOptionTitleBar *tb = qstyleoption_cast<const QStyleOptionTitleBar*>(option);
        if (!tb) return r;
        if (sc == SC_TitleBarSysMenu && r.isValid()) return krimbleIconRect(tb, widget);
        if (krimbleRightButton(sc) && r.isValid()) return r.translated(-krimbleRightShift(tb, widget), 0);
        if (sc == SC_TitleBarLabel && r.isValid()) {
            int left = r.left(), right = r.right();
            if (tb->titleBarFlags & Qt::WindowSystemMenuHint) left = qMax(left, krimbleIconRect(tb, widget).right() + 1 + krimbleEdge(widget));
            const QRect close = QProxyStyle::subControlRect(CC_TitleBar, tb, SC_TitleBarCloseButton, widget);
            if (close.isValid()) right = qMin(right, r.right() - krimbleRightShift(tb, widget));
            return QRect(QPoint(left, r.top()), QPoint(qMax(left, right), r.bottom()));
        }
        return r;
    }

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override
    {
        if (control == QStyle::CC_TitleBar) {
            if (const QStyleOptionTitleBar *titleBar = qstyleoption_cast<const QStyleOptionTitleBar*>(option)) {
                QStyleOptionTitleBar copy(*titleBar);
                copy.palette.setColor(QPalette::Highlight, QColor(55, 57, 82));
                copy.palette.setColor(QPalette::HighlightedText, QColor(230, 230, 230));
                const QString title = copy.text;
                copy.text = QString();
                copy.subControls &= ~QStyle::SC_TitleBarSysMenu;   // the icon is drawn below, scaled to the bar
                QProxyStyle::drawComplexControl(control, &copy, painter, widget);
                const qreal dpr = krimbleDpr(widget);
                painter->save();
                painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

                // the icon: its visible part (transparent rows and columns around it trimmed) scaled to fill the square
                QRect iconRect;
                if ((titleBar->subControls & QStyle::SC_TitleBarSysMenu) && (titleBar->titleBarFlags & Qt::WindowSystemMenuHint) && !titleBar->icon.isNull()) {
                    iconRect = krimbleIconRect(titleBar, widget);
                    const QSize biggest = titleBar->icon.actualSize(QSize(512, 512));
                    const QImage image = titleBar->icon.pixmap(biggest).toImage().convertToFormat(QImage::Format_ARGB32);
                    QRect seen;
                    for (int y = 0; y < image.height(); ++y) {
                        const QRgb *row = reinterpret_cast<const QRgb*>(image.constScanLine(y));
                        for (int x = 0; x < image.width(); ++x) {
                            if (qAlpha(row[x]) > 40) seen |= QRect(x, y, 1, 1);
                        }
                    }
                    if (seen.isEmpty()) seen = image.rect();
                    QSizeF fit = QSizeF(seen.size()).scaled(QSizeF(iconRect.size()), Qt::KeepAspectRatio);
                    const QRectF target(iconRect.left(), iconRect.top() + (iconRect.height() - fit.height()) / 2.0, fit.width(), fit.height());
                    painter->drawImage(target, image, QRectF(seen));
                }

                const QRect textRect = subControlRect(control, titleBar, QStyle::SC_TitleBarLabel, widget);
                QFont titleFont = painter->font();
                titleFont.setBold(true);
                painter->setFont(titleFont);
                painter->setPen(QColor(230, 230, 230));
                const QString shown = QFontMetrics(titleFont).elidedText(title, Qt::ElideRight, textRect.width());
                painter->drawText(textRect, Qt::AlignHCenter | Qt::AlignVCenter, shown);

                // 2026-12-01 (George: "Can we have lines inside the title bar for grips?"): the panels' grip lines (KoDockWidgetTitleBar),
                // six lines 3 screen pixels thick every 9, on whole screen pixels, on each side of the title: 36 screen pixels clear of the
                // icon and the title, 70 clear of the buttons, as on the panels
                {
                    const int textWidth = QFontMetrics(titleFont).horizontalAdvance(shown);
                    const int textLeft = textRect.left() + (textRect.width() - textWidth) / 2;
                    const int textRight = textLeft + textWidth;
                    const int clear = qRound(36.0 / dpr), clearButtons = qRound(70.0 / dpr);
                    int buttonsLeft = titleBar->rect.right();
                    for (SubControl sc : {SC_TitleBarCloseButton, SC_TitleBarMaxButton, SC_TitleBarMinButton, SC_TitleBarNormalButton,
                                          SC_TitleBarShadeButton, SC_TitleBarUnshadeButton, SC_TitleBarContextHelpButton}) {
                        if (!(titleBar->subControls & sc)) continue;
                        const QRect b = subControlRect(control, titleBar, sc, widget);
                        if (b.isValid()) buttonsLeft = qMin(buttonsLeft, b.left());
                    }
                    const int startLeft = (iconRect.isValid() ? iconRect.right() + 1 : titleBar->rect.left() + krimbleEdge(widget)) + clear;
                    QColor c = titleBar->palette.color(QPalette::WindowText);
                    c.setAlpha(150);
                    const int thickPx = 3, gapPx = 9, lines = 6;
                    painter->setRenderHint(QPainter::Antialiasing, false);
                    painter->scale(1.0 / dpr, 1.0 / dpr);
                    const int H = qRound(titleBar->rect.height() * dpr);
                    const int top = qRound(titleBar->rect.top() * dpr) + (H - ((lines - 1) * gapPx + thickPx)) / 2;
                    auto block = [&](int from, int to) {
                        if (to - from < 24) return;
                        const int L = qRound(from * dpr), R = qRound(to * dpr);
                        for (int n = 0; n < lines; ++n) painter->fillRect(QRect(L, top + n * gapPx, R - L, thickPx), c);
                    };
                    if (shown.isEmpty()) {
                        block(startLeft, buttonsLeft - clearButtons);
                    } else {
                        block(startLeft, textLeft - clear);
                        block(textRight + clear, buttonsLeft - clearButtons);
                    }
                }
                painter->restore();
                return;
            }
        }
        QProxyStyle::drawComplexControl(control, option, painter, widget);
    }
};

class KrimbleTabKFilter : public QObject
{
public:
    explicit KrimbleTabKFilter(QTabBar *bar) : QObject(bar) { bar->installEventFilter(this); }
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        QTabBar *bar = qobject_cast<QTabBar *>(watched);
        if (!bar || event->type() != QEvent::Paint || m_painting) return false;
        const QIcon k = qApp->windowIcon();
        if (k.isNull()) return false;
        const qreal dpr = qMax<qreal>(1.0, bar->devicePixelRatioF());
        const QSize iconSize = bar->iconSize();
        if (m_blank.isNull() || m_blankSize != iconSize) {
            QPixmap blank(iconSize * dpr);
            blank.setDevicePixelRatio(dpr);
            blank.fill(Qt::transparent);
            m_blank = QIcon(blank);
            m_blankSize = iconSize;
        }
        for (int i = 0; i < bar->count(); ++i) {
            if (!bar->tabIcon(i).isNull() && bar->tabIcon(i).cacheKey() != m_blank.cacheKey()) bar->setTabIcon(i, m_blank);
        }
        m_painting = true;
        static_cast<QObject *>(bar)->event(event);
        m_painting = false;
        const int kSize = iconSize.height();
        const QPixmap kPix = k.pixmap(kSize, kSize);
        const QImage kImage = kPix.toImage().convertToFormat(QImage::Format_ARGB32);
        int kBlank = kImage.width();
        for (int y = 0; y < kImage.height(); ++y) {
            for (int x = 0; x < kBlank; ++x) {
                if (qAlpha(kImage.pixel(x, y)) > 40) { kBlank = x; break; }
            }
        }
        if (kBlank >= kImage.width()) kBlank = 0;
        const qreal kPixDpr = qMax<qreal>(1.0, kPix.devicePixelRatioF());
        QPainter painter(bar);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        for (int i = 0; i < bar->count(); ++i) {
            const QRect tab = bar->tabRect(i);
            // const qreal kLeft = tab.left() + 17.0 / dpr - kBlank / kPixDpr;
            // 2026-12-04 9:05 PM MST (George, 1.0.87 list: "4. K icon on image window title too small and too close to edge." "Fix it."):
            // the K sat 17 real pixels from the tab's left edge. It now starts where the tab's own left padding ends (13, the
            // QTabBar::tab padding in KrimbleVisualStyle.h), where the tab's icon belongs
            const qreal kLeft = tab.left() + 13.0 - kBlank / kPixDpr;
            painter.drawPixmap(QRectF(kLeft, tab.top() + (tab.height() - kSize) / 2.0, kSize, kSize), kPix, QRectF(QPointF(0, 0), QSizeF(kPix.size())));
        }
        return true;
    }
private:
    QIcon m_blank;
    QSize m_blankSize;
    bool m_painting {false};
};

static bool krimbleDragDockingOn()
{
    QVariant v = qApp->property("krimbleDragDocking");
    if (!v.isValid()) {
        v = QSettings().value(QStringLiteral("krimble/DragDocking"), true).toBool();
        qApp->setProperty("krimbleDragDocking", v);
    }
    return v.toBool();
}

class KrimbleDockTolerance : public QObject
{
public:
    static const int Distance = 4;
    static const int DwellMs = 350;

    KrimbleDockTolerance(QMainWindow *win, QDockWidget *dock)
        : QObject(dock), m_win(win), m_dock(dock) {}

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched != m_dock || !m_dock->isFloating()) {
            return false;
        }
        if (event->type() == QEvent::MouseMove) {
            QMouseEvent *mouse = static_cast<QMouseEvent*>(event);
            if (mouse->buttons() & Qt::LeftButton) {
                const QPoint p = mouse->globalPos();
                const QRect r(m_win->mapToGlobal(QPoint(0, 0)), m_win->size());
                Qt::DockWidgetAreas allowed = Qt::NoDockWidgetArea;
                if (p.x() - r.left() < Distance) allowed |= Qt::LeftDockWidgetArea;
                if (r.right() - p.x() < Distance) allowed |= Qt::RightDockWidgetArea;
                if (p.y() - r.top() < Distance) allowed |= Qt::TopDockWidgetArea;
                if (r.bottom() - p.y() < Distance) allowed |= Qt::BottomDockWidgetArea;
                {
                    Qt::DockWidgetAreas reachAreas = Qt::NoDockWidgetArea;
                    if (p.x() - r.left() < 14) reachAreas |= Qt::LeftDockWidgetArea;
                    if (r.right() - p.x() < 28) reachAreas |= Qt::RightDockWidgetArea;
                    if (p.y() - r.top() < 14) reachAreas |= Qt::TopDockWidgetArea;
                    if (r.bottom() - p.y() < 14) reachAreas |= Qt::BottomDockWidgetArea;
                    if (reachAreas != m_reachMask) {
                        m_reachMask = reachAreas;
                        m_reachClock.restart();
                    }
                    if (m_reachMask == Qt::NoDockWidgetArea || m_reachClock.elapsed() < DwellMs) {
                        allowed = Qt::NoDockWidgetArea;
                    }
                }
                if (m_dock->objectName() == QLatin1String("ToolBox")) allowed = Qt::NoDockWidgetArea;
                if (!krimbleDragDockingOn()) allowed = Qt::NoDockWidgetArea;
                if (m_dock->allowedAreas() != allowed) {
                    m_dock->setAllowedAreas(allowed);
                }
                m_dragging = true;
            }
        } else if (event->type() == QEvent::MouseButtonRelease && m_dragging) {
            m_dragging = false;
            const QPoint releasePos = static_cast<QMouseEvent*>(event)->globalPos();
            const bool dwelled = m_reachMask != Qt::NoDockWidgetArea && m_reachClock.isValid() && m_reachClock.elapsed() >= DwellMs;
            m_reachMask = Qt::NoDockWidgetArea;
            QPointer<QDockWidget> dock(m_dock);
            QPointer<QMainWindow> window(m_win);
            QTimer::singleShot(0, m_dock, [dock, window, releasePos, dwelled]() {
                if (dock) {
                    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
                }
                if (!dock || !window || !dock->isFloating()) return;
                if (!dwelled) return;
                if (!krimbleDragDockingOn()) return;
                const QRect r(window->mapToGlobal(QPoint(0, 0)), window->size());
                const int toLeft = releasePos.x() - r.left();
                const int toRight = r.right() - releasePos.x();
                const int toTop = releasePos.y() - r.top();
                const int toBottom = r.bottom() - releasePos.y();
                const int nearest = qMin(qMin(toLeft, toRight), qMin(toTop, toBottom));
                const int reach = (nearest == toRight) ? 28 : 14;
                if (nearest > reach) return;
                Qt::DockWidgetArea area = (nearest == toLeft) ? Qt::LeftDockWidgetArea
                                        : (nearest == toRight) ? Qt::RightDockWidgetArea
                                        : (nearest == toTop) ? Qt::TopDockWidgetArea
                                        : Qt::BottomDockWidgetArea;
                if (dock->objectName() == QLatin1String("ToolBox")) {
                    if (area == Qt::TopDockWidgetArea) {
                        if (toRight <= 28) area = Qt::RightDockWidgetArea;
                        else if (toLeft <= 14) area = Qt::LeftDockWidgetArea;
                    }
                    // Krimble 2026-11-29 (poo1: "no column"): let go at the left edge, the toolbox is pinned there, still floating
                    if (area == Qt::LeftDockWidgetArea) { QMetaObject::invokeMethod(dock, "krimbleSnapToLeftEdge"); return; }
                    const bool side = (area == Qt::LeftDockWidgetArea || area == Qt::RightDockWidgetArea);
                    window->addDockWidget(area, dock, side ? Qt::Horizontal : Qt::Vertical);
                } else {
                    window->addDockWidget(area, dock);
                }
                dock->setFloating(false);
                dock->show();
            });
        }
        return false;
    }

private:
    QMainWindow *m_win;
    QDockWidget *m_dock;
    bool m_dragging {false};
    Qt::DockWidgetAreas m_reachMask {Qt::NoDockWidgetArea};
    QElapsedTimer m_reachClock;
};
#endif

static void krimbleApplyXmlGuiLabels(KisMainWindow *win)
{
    static QHash<QString, QString> labels;
    if (labels.isEmpty()) {
        const QDomDocument doc = win->domDocument();
        const QDomNodeList actions = doc.elementsByTagName(QStringLiteral("Action"));
        for (int i = 0; i < actions.count(); ++i) {
            const QDomElement element = actions.at(i).toElement();
            const QString name = element.attribute(QStringLiteral("name"));
            const QDomElement text = element.firstChildElement(QStringLiteral("text"));
            if (name.isEmpty() || text.isNull() || text.text().trimmed().isEmpty()) {
                continue;
            }
            if (name == QLatin1String("settings_toggle_right_panels")
                    || name == QLatin1String("settings_attach_panel_menu")
                    || name == QLatin1String("settings_detach_panel_menu")) {
                continue;
            }
            labels.insert(name, text.text().trimmed());
        }
    }
    if (labels.isEmpty()) {
        return;
    }
    QList<QAction*> candidates;
    QList<QObject*> roots;
    roots << win << KoToolManager::instance();
    Q_FOREACH (QObject *root, roots) {
        candidates << root->findChildren<QAction*>();
    }
    Q_FOREACH (QMenu *menu, win->findChildren<QMenu*>()) {
        candidates << menu->actions();
    }
    if (win->menuBar()) {
        Q_FOREACH (QMenu *menu, win->menuBar()->findChildren<QMenu*>()) {
            candidates << menu->actions();
        }
    }
    Q_FOREACH (QAction *action, candidates) {
        const auto it = labels.constFind(action->objectName());
        if (it != labels.constEnd() && action->text() != it.value()) {
            action->setText(it.value());
        }
    }
}

