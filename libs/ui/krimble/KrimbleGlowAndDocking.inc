
#ifdef Q_OS_ANDROID
#include "KrimbleGripLines.h"
static void krimbleSetButtonGlow(QAbstractButton *button, bool on)
{
    if (on) {
        if (button->graphicsEffect()) return;       // it has an effect already (this one, or another that is not ours)
        QGraphicsDropShadowEffect *glow = new QGraphicsDropShadowEffect(button);
        glow->setColor(QColor(56, 198, 255, 230));  // the blue of the selected tab and checked button
        glow->setBlurRadius(18);
        glow->setOffset(0, 0);
        button->setGraphicsEffect(glow);
    } else if (qobject_cast<QGraphicsDropShadowEffect*>(button->graphicsEffect())) {
        button->setGraphicsEffect(nullptr);
    }
}

class KrimbleGlowFilter : public QObject
{
public:
    explicit KrimbleGlowFilter(QObject *parent) : QObject(parent) {}
    void hook(QAbstractButton *button)
    {
        if (!button || !button->isCheckable() || button->property("krimbleGlowHooked").toBool()) return;
        if (!qobject_cast<QToolButton*>(button) && !qobject_cast<QPushButton*>(button)) return;   // not check boxes or radio buttons
        button->setProperty("krimbleGlowHooked", true);
        QObject::connect(button, &QAbstractButton::toggled, button, [button](bool on) { krimbleSetButtonGlow(button, on); });
        krimbleSetButtonGlow(button, button->isChecked());
    }
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::Polish) {
            if (QAbstractButton *button = qobject_cast<QAbstractButton*>(watched)) hook(button);
        }
        return false;
    }
};

static void krimbleInstallSelectionGlow(KisMainWindow *win)
{
    if (win->findChild<KrimbleGlowFilter*>(QStringLiteral("krimbleGlowFilter"))) return;
    KrimbleGlowFilter *filter = new KrimbleGlowFilter(win);
    filter->setObjectName(QStringLiteral("krimbleGlowFilter"));
    qApp->installEventFilter(filter);
    Q_FOREACH (QAbstractButton *button, win->findChildren<QAbstractButton*>()) {
        filter->hook(button);
    }
}

// View > Show > Hex (a check mark) and Hex Size...; Layer > New > Hex Pattern...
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
                        deco->lineWidth = g_krimbleHexLineWidth;   // task 41
                        deco->lineColor = g_krimbleHexLineColor;
                        deco->setVisible(on);
                        KisViewManager *manager = win->viewManager();
                        KisCanvas2 *hexCanvas = (manager && win->activeView()) ? win->activeView()->canvasBase() : nullptr;
                        if (on && hexCanvas && hexCanvas->canvasWidget() && !krimbleHexLocked()) {
                            // George: "Hex overlay should be pinch zoom then drop with a tap."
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
    KrimbleMdiTitleStyle() : QProxyStyle(new KrimbleButtonStyle(new KisWideDockSeparatorStyle(QApplication::style()))) {}
    // Krimble 2026-12-08 5:14 AM MST (he said "The minimize, maximize, and X close on the menu bar are Windows gadgets. They have to
    // go."): Qt moves a maximized image window's minimize, restore and close buttons into the menu bar's corner. With this hint
    // Qt keeps them on the window's own title bar (Krimble's square buttons) when it is maximized, so the menu bar has none.
    int styleHint(StyleHint hint, const QStyleOption *option = nullptr, const QWidget *widget = nullptr,
                  QStyleHintReturn *returnData = nullptr) const override
    {
        if (hint == QStyle::SH_Workspace_FillSpaceOnMaximize) return 1;
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }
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
    //             QProxyStyle::drawComplexControl(control, &copy, painter, widget);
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
    // int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override
    // {
    //     return QProxyStyle::pixelMetric(metric, option, widget);
    // }
    // 2026-12-07 6:05 PM MST ("Show me new image window borders." "Show me new corner gadgets."; 1.0.91 list 12: "Floating windows in Mauve have GIANT BORDERS for no reason and they are SUPER DARK for no reason." 17: "Where is the X to close a floating window???" 18: "In Dark Modern theme the minimize, maximize, and close gadgets in the corner don't reach the corner."): the image window's frame was the
    // Android minimum of 16 units (KisWideDockSeparatorStyle), then cut to roughly one logical pixel.
    // Give Qt a six-unit edge for resizing and keep the bright bevel on the outer two units.
    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override
    {
        if (metric == PM_MdiSubWindowFrameWidth) return 6;
        return QProxyStyle::pixelMetric(metric, option, widget);
    }
    // the frame: the panels' bevel (KrimbleBevelsAndTabs.inc), lit top and left, shaded right and bottom, from the theme's panel color
    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override
    {
        if (element != PE_FrameWindow) { QProxyStyle::drawPrimitive(element, option, painter, widget); return; }
        const QColor base = qApp->palette().color(QPalette::Window);
        const int t = 2;
        const QRect r = option->rect;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, false);
        painter->fillRect(r, base);
        painter->fillRect(QRect(r.left(), r.top(), r.width(), t), base.lighter(170));
        painter->fillRect(QRect(r.left(), r.top(), t, r.height()), base.lighter(150));
        painter->fillRect(QRect(r.left(), r.bottom() - t + 1, r.width(), t), base.lighter(60));
        painter->fillRect(QRect(r.right() - t + 1, r.top(), t, r.height()), base.lighter(90));
        painter->restore();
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
        // if (krimbleRightButton(sc) && r.isValid()) return r.translated(-krimbleRightShift(tb, widget), 0);
        // 2026-12-07 6:05 PM MST ("Show me new image window borders." "Show me new corner gadgets."; 1.0.91 list 12: "Floating windows in Mauve have GIANT BORDERS for no reason and they are SUPER DARK for no reason." 17: "Where is the X to close a floating window???" 18: "In Dark Modern theme the minimize, maximize, and close gadgets in the corner don't reach the corner."): the buttons were moved in 17 screen pixels
        // from the right edge. They are now squares as tall as the title bar, side by side, the last one in the corner.
        if (krimbleRightButton(sc) && r.isValid()) return krimbleButtonRect(tb, sc, widget);
        if (sc == SC_TitleBarLabel && r.isValid()) {
            int left = r.left(), right = r.right();
            if (tb->titleBarFlags & Qt::WindowSystemMenuHint) left = qMax(left, krimbleIconRect(tb, widget).right() + 1 + krimbleEdge(widget));
            // const QRect close = QProxyStyle::subControlRect(CC_TitleBar, tb, SC_TitleBarCloseButton, widget);
            // if (close.isValid()) right = qMin(right, r.right() - krimbleRightShift(tb, widget));
            const int buttonsLeft = krimbleButtonsLeft(tb, widget);   // 2026-12-07 6:05 PM MST: the title stops at the buttons
            if (buttonsLeft <= tb->rect.right()) right = qMin(right, buttonsLeft - 1 - krimbleEdge(widget));
            return QRect(QPoint(left, r.top()), QPoint(qMax(left, right), r.bottom()));
        }
        return r;
    }
    // 2026-12-07 6:05 PM MST: the buttons the base style shows, right to left in its own order, each a square as tall as the bar
    QList<SubControl> krimbleButtons(const QStyleOptionTitleBar *tb, const QWidget *widget) const
    {
        QList<QPair<int, SubControl>> found;
        for (SubControl sc : {SC_TitleBarCloseButton, SC_TitleBarMaxButton, SC_TitleBarNormalButton, SC_TitleBarMinButton,
                              SC_TitleBarShadeButton, SC_TitleBarUnshadeButton, SC_TitleBarContextHelpButton}) {
            // only the buttons the window has (Qt's own rule, QCommonStyle CC_TitleBar), not every place the base style keeps
            const Qt::WindowFlags f = tb->titleBarFlags;
            const bool minimized = tb->titleBarState & Qt::WindowMinimized, maximized = tb->titleBarState & Qt::WindowMaximized;
            bool shown = false;
            if (sc == SC_TitleBarCloseButton) shown = f & Qt::WindowSystemMenuHint;
            else if (sc == SC_TitleBarMaxButton) shown = (f & Qt::WindowMaximizeButtonHint) && !maximized;
            else if (sc == SC_TitleBarNormalButton) shown = (minimized && (f & Qt::WindowMinimizeButtonHint)) || (maximized && (f & Qt::WindowMaximizeButtonHint));
            else if (sc == SC_TitleBarMinButton) shown = (f & Qt::WindowMinimizeButtonHint) && !minimized;
            else if (sc == SC_TitleBarShadeButton) shown = (f & Qt::WindowShadeButtonHint) && !minimized;
            else if (sc == SC_TitleBarUnshadeButton) shown = (f & Qt::WindowShadeButtonHint) && minimized;
            else if (sc == SC_TitleBarContextHelpButton) shown = f & Qt::WindowContextHelpButtonHint;
            if (!shown) continue;
            const QRect b = QProxyStyle::subControlRect(CC_TitleBar, tb, sc, widget);
            if (b.isValid() && !b.isEmpty()) found << qMakePair(-b.right(), sc);
        }
        std::stable_sort(found.begin(), found.end(), [](const QPair<int, SubControl> &a, const QPair<int, SubControl> &b) { return a.first < b.first; });
        QList<SubControl> out;
        for (const auto &f : found) out << f.second;
        return out;
    }
    QRect krimbleButtonRect(const QStyleOptionTitleBar *tb, SubControl sc, const QWidget *widget) const
    {
        const QList<SubControl> order = krimbleButtons(tb, widget);
        const int i = order.indexOf(sc);
        if (i < 0) return QRect();
        const int side = tb->rect.height();
        return QRect(tb->rect.right() + 1 - (i + 1) * side, tb->rect.top(), side, side);
    }
    int krimbleButtonsLeft(const QStyleOptionTitleBar *tb, const QWidget *widget) const
    {
        return tb->rect.right() + 1 - krimbleButtons(tb, widget).size() * tb->rect.height();
    }
    // a button: raised like the panels (pressed: sunk), its sign drawn here in the title's color, so the close button is always an X
    void krimblePaintButton(QPainter *painter, const QStyleOptionTitleBar *tb, SubControl sc, const QWidget *widget) const
    {
        const QRect b = krimbleButtonRect(tb, sc, widget);
        if (!b.isValid()) return;
        const qreal dpr = krimbleDpr(widget);
        const int t = qMax(1, qRound(3.0 / dpr));
        const QColor base = qApp->palette().color(QPalette::Window);
        const bool down = (tb->activeSubControls & sc) && (tb->state & State_Sunken);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, false);
        painter->fillRect(b, down ? base.darker(130) : base);
        const QColor lit = down ? base.lighter(60) : base.lighter(170), shade = down ? base.lighter(170) : base.lighter(60);
        painter->fillRect(QRect(b.left(), b.top(), b.width(), t), lit);
        painter->fillRect(QRect(b.left(), b.top(), t, b.height()), lit);
        painter->fillRect(QRect(b.left(), b.bottom() - t + 1, b.width(), t), shade);
        painter->fillRect(QRect(b.right() - t + 1, b.top(), t, b.height()), shade);
        const QColor ink = qApp->palette().color(QPalette::WindowText);
        const qreal stroke = qMax<qreal>(1.0, b.height() / 9.0);
        const QRectF g = QRectF(b).adjusted(b.width() * 0.3, b.height() * 0.3, -b.width() * 0.3, -b.height() * 0.3);
        painter->setRenderHint(QPainter::Antialiasing, true);
        QPen pen(ink, stroke, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin);
        painter->setPen(pen);
        painter->setBrush(Qt::NoBrush);
        if (sc == SC_TitleBarCloseButton) {
            painter->drawLine(g.topLeft(), g.bottomRight());
            painter->drawLine(g.topRight(), g.bottomLeft());
        } else if (sc == SC_TitleBarMinButton) {
            painter->drawLine(QPointF(g.left(), g.bottom()), QPointF(g.right(), g.bottom()));
        } else if (sc == SC_TitleBarMaxButton) {
            painter->drawRect(g);
            painter->fillRect(QRectF(g.left(), g.top(), g.width(), stroke * 1.5), ink);
        } else if (sc == SC_TitleBarNormalButton) {
            const qreal o = g.width() * 0.3;
            painter->drawRect(QRectF(g.left() + o, g.top(), g.width() - o, g.height() - o));
            painter->fillRect(QRectF(g.left(), g.top() + o, g.width() - o, g.height() - o), down ? base.darker(130) : base);
            painter->drawRect(QRectF(g.left(), g.top() + o, g.width() - o, g.height() - o));
        } else {
            painter->drawLine(QPointF(g.left(), g.center().y()), QPointF(g.right(), g.center().y()));
        }
        painter->restore();
    }

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override
    {
        if (control == QStyle::CC_TitleBar) {
            if (const QStyleOptionTitleBar *titleBar = qstyleoption_cast<const QStyleOptionTitleBar*>(option)) {
                QStyleOptionTitleBar copy(*titleBar);
                // copy.palette.setColor(QPalette::Highlight, QColor(55, 57, 82));
                // copy.palette.setColor(QPalette::HighlightedText, QColor(230, 230, 230));
                // 2026-12-07 6:05 PM MST ("Show me new image window borders." "Show me new corner gadgets."; 1.0.91 list 12: "Floating windows in Mauve have GIANT BORDERS for no reason and they are SUPER DARK for no reason." 17: "Where is the X to close a floating window???" 18: "In Dark Modern theme the minimize, maximize, and close gadgets in the corner don't reach the corner."): the title bar took Mauve's color
                // in every theme; it now takes the theme's own panel color and words (the same in Mauve)
                copy.palette.setColor(QPalette::Highlight, qApp->palette().color(QPalette::Window));
                copy.palette.setColor(QPalette::HighlightedText, qApp->palette().color(QPalette::WindowText));
                const QString title = copy.text;
                copy.text = QString();
                copy.subControls &= ~QStyle::SC_TitleBarSysMenu;   // the icon is drawn below, scaled to the bar
                // 2026-12-07 6:05 PM MST: the buttons are drawn below (krimblePaintButton), so the close button is always an X
                const QList<SubControl> krimbleOwnButtons = krimbleButtons(titleBar, widget);
                for (SubControl sc : krimbleOwnButtons) copy.subControls &= ~sc;
                QProxyStyle::drawComplexControl(control, &copy, painter, widget);
                for (SubControl sc : krimbleOwnButtons) if (titleBar->subControls & sc) krimblePaintButton(painter, titleBar, sc, widget);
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
                // painter->setPen(QColor(230, 230, 230));
                const bool venusTitle = qApp->property("krimbleVenusTheme").toBool();
                painter->setPen(venusTitle ? QColor(Qt::white) : qApp->palette().color(QPalette::WindowText));
                const QString shown = QFontMetrics(titleFont).elidedText(title, Qt::ElideRight, textRect.width());
                painter->drawText(textRect, Qt::AlignHCenter | Qt::AlignVCenter, shown);

                // 2026-12-01 (George: "Can we have lines inside the title bar for grips?"): the panels' grip lines (KoDockWidgetTitleBar),
                // six lines 3 screen pixels thick every 9, on whole screen pixels, on each side of the title: 36 screen pixels clear of the
                // icon and the title, 70 clear of the buttons, as on the panels
                {
                    const int textWidth = QFontMetrics(titleFont).horizontalAdvance(shown);
                    const int textLeft = textRect.left() + (textRect.width() - textWidth) / 2;
                    const int textRight = textLeft + textWidth;
                    const bool chicago = qApp->property("krimbleBWTheme").toBool();
                    const int clear = chicago ? qRound(36.0 / dpr) : 6;
                    const int clearButtons = chicago ? qRound(70.0 / dpr) : 6;
                    int buttonsLeft = titleBar->rect.right();
                    for (SubControl sc : {SC_TitleBarCloseButton, SC_TitleBarMaxButton, SC_TitleBarMinButton, SC_TitleBarNormalButton,
                                          SC_TitleBarShadeButton, SC_TitleBarUnshadeButton, SC_TitleBarContextHelpButton}) {
                        if (!(titleBar->subControls & sc)) continue;
                        const QRect b = subControlRect(control, titleBar, sc, widget);
                        if (b.isValid()) buttonsLeft = qMin(buttonsLeft, b.left());
                    }
                    const int startLeft = (iconRect.isValid() ? iconRect.right() + 1 : titleBar->rect.left() + krimbleEdge(widget)) + clear;
                    const QColor c = venusTitle ? QColor(Qt::white) : titleBar->palette.color(QPalette::WindowText);
                    auto block = [&](int from, int to) {
                        if (chicago) {
                            // Keep Chicago's distinctive original decoration and title clearances.
                            if (to - from < 24) return;
                            QColor ink = c;
                            ink.setAlpha(150);
                            painter->save();
                            painter->setRenderHint(QPainter::Antialiasing, false);
                            painter->scale(1.0 / dpr, 1.0 / dpr);
                            const int L = qRound(from * dpr), R = qRound(to * dpr);
                            const int H = qRound(titleBar->rect.height() * dpr);
                            const int top = qRound(titleBar->rect.top() * dpr) + (H - (5 * 9 + 3)) / 2;
                            for (int n = 0; n < 6; ++n) painter->fillRect(QRect(L, top + n * 9, R - L, 3), ink);
                            painter->restore();
                            return;
                        }
                        krimblePaintSixGripLines(*painter, QRectF(from, titleBar->rect.top(), to - from, titleBar->rect.height()), dpr, c);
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
        if ((watched != m_dock && watched != m_dock->titleBarWidget())
            || (!m_dock->isFloating() && !m_dragging)) {
            return false;
        }
        if (event->type() == QEvent::MouseMove && m_dock->isFloating()) {
            QMouseEvent *mouse = static_cast<QMouseEvent*>(event);
            if (mouse->buttons() & Qt::LeftButton) {
                const QPoint p = mouse->globalPos();
                // 2026-12-05 5:40 PM MST (George, 1.0.89: "The side panels don't drag into order together anymore or show the light up box thing to show where they should land when you move them."): picklist 40 (Nov 27) had taken out docking onto another panel, which is how panels were put in order; it is back, after the finger has moved 120 units
                if (!m_dragging) {
                    m_startPos = p;
                    m_startDockPos = m_dock->pos();   // KRIMBLE 2026-12-07 9:45 PM MST: where it goes back to if let go over a screen dot
                    m_others.clear();
                    if (m_dock->objectName() != QLatin1String("ToolBox")) {
                        Q_FOREACH (QDockWidget *other, m_win->findChildren<QDockWidget*>()) {
                            if (other != m_dock && !other->isFloating() && other->isVisible()) m_others.append(other);
                        }
                    }
                }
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
                        allowed = Qt::NoDockWidgetArea;       // not deliberate (yet): no side of the window (panels to tab with are added below)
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
            QPointer<QDockWidget> tabTarget;
            if (krimbleDragDockingOn() && m_dock->objectName() != QLatin1String("ToolBox")
                && (releasePos - m_startPos).manhattanLength() >= QApplication::startDragDistance()) {
                for (const QPointer<QDockWidget> &other : qAsConst(m_others)) {
                    if (!other || other == m_dock || other->isFloating() || !other->isVisible()
                        || other->objectName() == QLatin1String("ToolBox")) continue;
                    bool onTarget = other->rect().contains(other->mapFromGlobal(releasePos));
                    if (!onTarget && !m_win->tabifiedDockWidgets(other).isEmpty()) {
                        for (QTabBar *bar : m_win->findChildren<QTabBar *>(QString(), Qt::FindDirectChildrenOnly)) {
                            if (!bar->isVisible() || bar->currentIndex() < 0
                                || !bar->rect().contains(bar->mapFromGlobal(releasePos))) continue;
                            QString activeTitle = bar->tabText(bar->currentIndex());
                            QString targetTitle = other->windowTitle();
                            onTarget = activeTitle.remove(QLatin1Char('&')) == targetTitle.remove(QLatin1Char('&'));
                            if (onTarget) break;
                        }
                    }
                    if (onTarget) {
                        tabTarget = other;
                        break;
                    }
                }
            }
            m_others.clear();
            const bool dwelled = m_reachMask != Qt::NoDockWidgetArea && m_reachClock.isValid() && m_reachClock.elapsed() >= DwellMs;
            m_reachMask = Qt::NoDockWidgetArea;
            // KRIMBLE 2026-12-07 9:45 PM MST ("like dragging ... the side panels or the toolbox ... to the second screen"): a panel
            // let go over a screen dot goes to that screen, back at the place its drag started.
            if (QWidget *dots = m_win->findChild<QWidget*>(QStringLiteral("krimbleScreenDots"))) {
                const int count = dots->property("krimbleScreenCount").toInt();
                const QPoint local = dots->mapFromGlobal(releasePos);
                if (count > 1 && dots->isVisible() && dots->rect().contains(local)) {
                    const int target = qBound(0, local.x() * count / qMax(1, dots->width()), count - 1);
                    QPointer<QDockWidget> sent(m_dock);
                    QPointer<QWidget> dotsGuard(dots);
                    const QPoint back = m_startDockPos;
                    QTimer::singleShot(0, m_dock, [sent, dotsGuard, back, target]() {
                        if (!sent || !dotsGuard) return;
                        sent->setAllowedAreas(Qt::AllDockWidgetAreas);
                        if (sent->isFloating()) sent->move(back);
                        dotsGuard->setProperty("krimbleSendItem", QVariant::fromValue<QObject*>(sent.data()));
                        dotsGuard->setProperty("krimbleSendTo", target);
                    });
                    return false;
                }
            }
            QPointer<QDockWidget> dock(m_dock);
            QPointer<QMainWindow> window(m_win);
            QTimer::singleShot(0, m_dock, [dock, window, tabTarget, releasePos, dwelled]() {
                if (dock) {
                    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
                }
                if (!dock || !window) return;
                if (tabTarget && !tabTarget->isFloating() && tabTarget->isVisible()) {
                    const Qt::DockWidgetArea area = window->dockWidgetArea(tabTarget);
                    if (area != Qt::NoDockWidgetArea) {
                        if (dock->isFloating()) {
                            window->addDockWidget(area, dock);
                            dock->setFloating(false);
                        }
                        window->tabifyDockWidget(tabTarget, dock);
                        dock->show();
                        dock->raise();
                        return;
                    }
                }
                // if (!dock->isFloating()) return;
                if (!dock->isFloating()) {
                    // Dec 11, 2026 ("We need to just pull the stacking feature."): Qt's own drop put the panel below or
                    // beside the panels on that side. It joins them as a tab instead.
                    krimbleTabIntoSide(window, dock, window->dockWidgetArea(dock));
                    return;
                }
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
                // const Qt::DockWidgetArea area = (nearest == toLeft) ? Qt::LeftDockWidgetArea
                //                               : (nearest == toRight) ? Qt::RightDockWidgetArea
                //                               : (nearest == toTop) ? Qt::TopDockWidgetArea
                //                               : Qt::BottomDockWidgetArea;
                // window->addDockWidget(area, dock);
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
                krimbleTabIntoSide(window, dock, area);   // Dec 11, 2026 ("We need to just pull the stacking feature."): a tab, not stacked
            });
        }
        return false;
    }

private:
    QMainWindow *m_win;
    QDockWidget *m_dock;
    bool m_dragging {false};
    QPoint m_startPos;                                       // 2026-12-05 5:40 PM MST: back from before picklist 40
    QPoint m_startDockPos;                                   // 2026-12-07 9:45 PM MST: virtual screens
    QVector<QPointer<QDockWidget>> m_others;                 // the docked panels, found once when the drag starts
    Qt::DockWidgetAreas m_reachMask {Qt::NoDockWidgetArea};
    QElapsedTimer m_reachClock;                              // since when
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
            // These actions own state-dependent labels. A menu refresh must not
            // replace the active layer, edit history, or filter caption with XML defaults.
            if (name == QLatin1String("merge_layer")
                    || name == QLatin1String("edit_undo")
                    || name == QLatin1String("edit_redo")
                    || name == QLatin1String("filter_apply_again")
                    || name == QLatin1String("settings_toggle_right_panels")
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



