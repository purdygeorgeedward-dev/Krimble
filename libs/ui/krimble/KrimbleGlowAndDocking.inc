
#ifdef Q_OS_ANDROID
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
        const auto *subWindow = qobject_cast<const QMdiSubWindow *>(widget);
        const bool tabbedImage = subWindow && subWindow->mdiArea()
            && subWindow->mdiArea()->viewMode() == QMdiArea::TabbedView;
        // Tabbed image documents merge into the workspace; floating frames keep their bottom shadow.
        if (!tabbedImage) painter->fillRect(QRect(r.left(), r.bottom() - t + 1, r.width(), t), base.lighter(60));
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

    // The desktop style rounds title corners using stair-stepped dark points.
    // Retain the existing window mask and hit geometry, but paint the floating
    // image title face and its smooth inset highlight in one pass.
    void krimblePaintFloatingTitleFace(QPainter *painter, const QStyleOptionTitleBar *tb,
                                      const QWidget *widget) const
    {
        const QRectF r(tb->rect);
        const QColor base = tb->palette.color(QPalette::Window);
        const qreal dpr = krimbleDpr(widget);
        const qreal stroke = 2.0 / dpr;
        const qreal inset = qMax<qreal>(1.0, stroke);
        const qreal radius = qMin<qreal>(6.0, qMin(r.width()/2.0, r.height()/2.0));
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        QLinearGradient face(r.topLeft(), r.bottomLeft());
        face.setColorAt(0.0, base.lighter(114));
        face.setColorAt(0.5, base.lighter(102));
        face.setColorAt(1.0, base);
        painter->fillRect(r, face);
        if (radius > inset && r.width() > 2 * radius && r.height() > radius + inset) {
            QPainterPath highlight;
            highlight.moveTo(r.left() + inset, r.bottom() - inset);
            highlight.lineTo(r.left() + inset, r.top() + radius);
            highlight.quadTo(r.left() + inset, r.top() + inset, r.left() + radius, r.top() + inset);
            highlight.lineTo(r.right() - radius, r.top() + inset);
            painter->setPen(QPen(base.lighter(120), stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(highlight);
        }
        // Existing lower title separator, distinct from the tabbed image bottom edge.
        painter->setRenderHint(QPainter::Antialiasing, false);
        painter->fillRect(QRectF(r.left(), r.bottom() - stroke, r.width(), stroke), base.darker(180));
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
                const auto *subWindow = qobject_cast<const QMdiSubWindow *>(widget);
                const bool floatingImage = subWindow && !subWindow->isMaximized() && subWindow->mdiArea()
                    && subWindow->mdiArea()->viewMode() == QMdiArea::SubWindowView;
                if (floatingImage) krimblePaintFloatingTitleFace(painter, &copy, widget);
                else QProxyStyle::drawComplexControl(control, &copy, painter, widget);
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

                // Image document title bars are too small for grip lines. Only panel/dialog title grips remain.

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

// Visible only during a deliberate floating-panel drag, never a hit target.
class KrimbleDockDropPreview : public QWidget
{
public:
    explicit KrimbleDockDropPreview(QWidget *parent) : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        hide();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const QColor accent(0x0b, 0x87, 0xdd);
        QColor fill = accent;
        fill.setAlpha(58);
        painter.fillRect(rect(), fill);
        const qreal px = 2.0 / qMax<qreal>(1.0, devicePixelRatioF());
        const QRectF border = QRectF(rect()).adjusted(px / 2, px / 2, -px / 2, -px / 2);
        painter.setPen(QPen(accent, px));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(border);
    }
};

class KrimbleDockTolerance : public QObject
{
public:
    static constexpr int DwellMs = 500;
    static constexpr int SideReach = 12;
    static constexpr int RightReach = 16;

    KrimbleDockTolerance(QMainWindow *win, QDockWidget *dock)
        : QObject(dock), m_win(win), m_dock(dock)
    {
        m_previewTimer.setSingleShot(true);
        m_previewTimer.setTimerType(Qt::PreciseTimer);
        QObject::connect(&m_previewTimer, &QTimer::timeout, this, [this]() {
            if (!m_dragging || !m_dock->isFloating() || !krimbleDragDockingOn()) return;
            const Target now = targetAt(m_lastPos);
            if (!sameTarget(now, m_hover) || !valid(now)) return;
            const qint64 remaining = DwellMs - m_hoverClock.elapsed();
            if (remaining > 0) m_previewTimer.start(int(remaining));
            else showPreview(now);
        });
    }

    ~KrimbleDockTolerance() override
    {
        delete m_preview.data();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched != m_dock && watched != m_dock->titleBarWidget()) return false;
        if (m_dragging && watched == m_dock && event->type() == QEvent::Hide) {
            clearHover();
            m_dragging = false;
            m_dock->setAllowedAreas(m_savedAreas);
            return false;
        }
        if (!m_dock->isFloating() && !m_dragging) return false;

        if (event->type() == QEvent::MouseMove && m_dock->isFloating()) {
            const auto *mouse = static_cast<QMouseEvent*>(event);
            if (!(mouse->buttons() & Qt::LeftButton)) {
                if (m_dragging) {
                    clearHover();
                    m_dragging = false;
                    m_dock->setAllowedAreas(m_savedAreas);
                }
                return false;
            }

            const QPoint p = mouse->globalPos();
            if (!m_dragging) {
                m_startPos = p;
                m_startDockPos = m_dock->pos();
                m_savedAreas = m_dock->allowedAreas();
                m_dragging = true;
                clearHover();
            }
            // Only our explicitly lit target can finish a dock. Suppress Qt's
            // independent native snap until after the release event is handled.
            if (m_dock->allowedAreas() != Qt::NoDockWidgetArea)
                m_dock->setAllowedAreas(Qt::NoDockWidgetArea);
            m_lastPos = p;
            updateHover(targetAt(p));
        } else if (event->type() == QEvent::MouseButtonRelease && m_dragging) {
            const auto *mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() != Qt::LeftButton) return false;
            const QPoint releasePos = mouse->globalPos();
            const Target now = targetAt(releasePos);
            const bool confirmed = valid(now) && sameTarget(now, m_hover)
                && m_hoverClock.isValid() && m_hoverClock.elapsed() >= DwellMs
                && m_preview && m_preview->isVisible();
            const bool approvedTab = confirmed && now.tab;
            const QPointer<QDockWidget> tabTarget = approvedTab ? now.panel : QPointer<QDockWidget>();
            const Qt::DockWidgetArea approvedArea = confirmed ? now.area : Qt::NoDockWidgetArea;
            const Qt::DockWidgetAreas restoreAreas = m_savedAreas;
            clearHover();
            m_dragging = false;

            // Preserve virtual-screen drag transfer independently of docking.
            if (QWidget *dots = m_win->findChild<QWidget*>(QStringLiteral("krimbleScreenDots"))) {
                const int count = dots->property("krimbleScreenCount").toInt();
                const QPoint local = dots->mapFromGlobal(releasePos);
                if (count > 1 && dots->isVisible() && dots->rect().contains(local)) {
                    const int target = qBound(0, local.x() * count / qMax(1, dots->width()), count - 1);
                    QPointer<QDockWidget> sent(m_dock);
                    QPointer<QWidget> dotsGuard(dots);
                    const QPoint back = m_startDockPos;
                    QTimer::singleShot(0, m_dock, [sent, dotsGuard, back, target, restoreAreas]() {
                        if (!sent) return;
                        sent->setAllowedAreas(restoreAreas);
                        if (!dotsGuard) return;
                        if (sent->isFloating()) sent->move(back);
                        dotsGuard->setProperty("krimbleSendItem", QVariant::fromValue<QObject*>(sent.data()));
                        dotsGuard->setProperty("krimbleSendTo", target);
                    });
                    return false;
                }
            }

            QPointer<QDockWidget> dock(m_dock);
            QPointer<QMainWindow> window(m_win);
            QTimer::singleShot(0, m_dock, [dock, window, tabTarget, approvedTab, approvedArea, restoreAreas]() {
                if (!dock) return;
                dock->setAllowedAreas(restoreAreas);
                if (!window || !dock->isFloating() || !krimbleDragDockingOn()
                    || approvedArea == Qt::NoDockWidgetArea || !restoreAreas.testFlag(approvedArea)) return;

                if (approvedTab) {
                    if (!tabTarget || tabTarget->isFloating() || !tabTarget->isVisible()
                        || window->dockWidgetArea(tabTarget) != approvedArea) return;
                    window->addDockWidget(approvedArea, dock);
                    dock->setFloating(false);
                    window->tabifyDockWidget(tabTarget, dock);
                    dock->show();
                    dock->raise();
                    return;
                }

                if (dock->objectName() == QLatin1String("ToolBox")) {
                    // A deliberate left-edge drop still pins the floating toolbox.
                    if (approvedArea == Qt::LeftDockWidgetArea) {
                        QMetaObject::invokeMethod(dock, "krimbleSnapToLeftEdge");
                        return;
                    }
                    const bool side = approvedArea == Qt::RightDockWidgetArea;
                    window->addDockWidget(approvedArea, dock, side ? Qt::Horizontal : Qt::Vertical);
                } else {
                    window->addDockWidget(approvedArea, dock);
                }
                dock->setFloating(false);
                dock->show();
                krimbleTabIntoSide(window, dock, approvedArea);
            });
        }
        return false;
    }

private:
    struct Target {
        QPointer<QDockWidget> panel;
        Qt::DockWidgetArea area = Qt::NoDockWidgetArea;
        QRect rect;
        bool tab = false;
    };

    static bool valid(const Target &target)
    {
        return target.area != Qt::NoDockWidgetArea && !target.rect.isEmpty()
            && (!target.tab || target.panel);
    }

    static bool sameTarget(const Target &a, const Target &b)
    {
        return a.panel == b.panel && a.area == b.area && a.tab == b.tab;
    }

    Target targetAt(const QPoint &p) const
    {
        if (!krimbleDragDockingOn()
            || (p - m_startPos).manhattanLength() < QApplication::startDragDistance()) return {};
        const QRect bounds(m_win->mapToGlobal(QPoint(0, 0)), m_win->size());
        if (!bounds.contains(p)) return {};
        // Virtual-screen controls take precedence and are not dock targets.
        if (QWidget *dots = m_win->findChild<QWidget*>(QStringLiteral("krimbleScreenDots"))) {
            if (dots->property("krimbleScreenCount").toInt() > 1 && dots->isVisible()
                && dots->rect().contains(dots->mapFromGlobal(p))) return {};
        }
        const bool toolbox = m_dock->objectName() == QLatin1String("ToolBox");
        if (!toolbox) {
            Q_FOREACH (QDockWidget *other, m_win->findChildren<QDockWidget*>(QString(), Qt::FindDirectChildrenOnly)) {
                if (other == m_dock || other->isFloating() || !other->isVisible()
                    || other->objectName() == QLatin1String("ToolBox")) continue;
                const Qt::DockWidgetArea area = m_win->dockWidgetArea(other);
                if (area == Qt::NoDockWidgetArea || !m_savedAreas.testFlag(area)) continue;
                QRect targetRect(other->mapToGlobal(QPoint(0, 0)), other->size());
                bool onTarget = targetRect.contains(p);
                if (!onTarget && !m_win->tabifiedDockWidgets(other).isEmpty()) {
                    for (QTabBar *bar : m_win->findChildren<QTabBar *>(QString(), Qt::FindDirectChildrenOnly)) {
                        if (!bar->isVisible() || bar->currentIndex() < 0
                            || !bar->rect().contains(bar->mapFromGlobal(p))) continue;
                        QString activeTitle = bar->tabText(bar->currentIndex());
                        QString targetTitle = other->windowTitle();
                        if (activeTitle.remove(QLatin1Char('&')) == targetTitle.remove(QLatin1Char('&'))) {
                            onTarget = true;
                            targetRect = targetRect.united(QRect(bar->mapToGlobal(QPoint(0, 0)), bar->size()));
                            break;
                        }
                    }
                }
                if (onTarget) return {QPointer<QDockWidget>(other), area, targetRect.intersected(bounds), true};
            }
        }
        const int left = p.x() - bounds.left(), right = bounds.right() - p.x();
        const int top = p.y() - bounds.top(), bottom = bounds.bottom() - p.y();
        const int nearest = qMin(qMin(left, right), qMin(top, bottom));
        const int reach = nearest == right ? RightReach : SideReach;
        if (nearest > reach) return {};
        Qt::DockWidgetArea area = nearest == left ? Qt::LeftDockWidgetArea
            : nearest == right ? Qt::RightDockWidgetArea
            : nearest == top ? Qt::TopDockWidgetArea : Qt::BottomDockWidgetArea;
        if (toolbox && area == Qt::TopDockWidgetArea) {
            if (right <= RightReach) area = Qt::RightDockWidgetArea;
            else if (left <= SideReach) area = Qt::LeftDockWidgetArea;
        }
        if (!m_savedAreas.testFlag(area)) return {};
        const int w = qBound(1, m_dock->width(), qMax(1, bounds.width() / 2));
        const int h = qBound(1, m_dock->height(), qMax(1, bounds.height() / 2));
        QRect targetRect;
        if (area == Qt::LeftDockWidgetArea)
            targetRect = QRect(bounds.left(), bounds.top(), w, bounds.height());
        else if (area == Qt::RightDockWidgetArea)
            targetRect = QRect(bounds.right() - w + 1, bounds.top(), w, bounds.height());
        else if (area == Qt::TopDockWidgetArea)
            targetRect = QRect(bounds.left(), bounds.top(), bounds.width(), h);
        else
            targetRect = QRect(bounds.left(), bounds.bottom() - h + 1, bounds.width(), h);
        return {QPointer<QDockWidget>(), area, targetRect};
    }

    void showPreview(const Target &target)
    {
        if (!m_preview) m_preview = new KrimbleDockDropPreview(m_win);
        m_preview->setGeometry(QRect(m_win->mapFromGlobal(target.rect.topLeft()), target.rect.size()));
        m_preview->show();
        m_preview->raise();
    }

    void clearHover()
    {
        m_previewTimer.stop();
        m_hoverClock.invalidate();
        m_hover = {};
        if (m_preview) m_preview->hide();
    }

    void updateHover(const Target &target)
    {
        if (!valid(target)) {
            clearHover();
            return;
        }
        if (!sameTarget(target, m_hover)) {
            clearHover();
            m_hover = target;
            m_hoverClock.start();
            m_previewTimer.start(DwellMs);
        } else {
            m_hover.rect = target.rect;
            if (m_preview && m_preview->isVisible()) showPreview(target);
        }
    }

    QMainWindow *m_win;
    QDockWidget *m_dock;
    bool m_dragging = false;
    QPoint m_startPos, m_startDockPos, m_lastPos;
    Qt::DockWidgetAreas m_savedAreas = Qt::AllDockWidgetAreas;
    Target m_hover;
    QElapsedTimer m_hoverClock;
    QTimer m_previewTimer;
    QPointer<KrimbleDockDropPreview> m_preview;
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



