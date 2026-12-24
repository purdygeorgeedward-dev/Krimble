
#ifdef Q_OS_ANDROID
class KrimbleMenuPlacer : public QObject
{
public:
    KrimbleMenuPlacer(QMenu *menu, QMenuBar *bar, QAction *nameAction) : QObject(menu), m_menu(menu), m_bar(bar), m_action(nameAction)
    {
        menu->installEventFilter(this);
        menu->setProperty("krimbleBarMenu", true);
        auto krimbleFrame = [menu, bar]() {
            QScreen *screen = bar->screen() ? bar->screen() : QGuiApplication::primaryScreen();
            const QRect full = screen->geometry();
            const QRect avail = screen->availableGeometry();
            const int above = qMax(bar->height(), bar->mapToGlobal(QPoint(0, bar->height())).y() - full.top());
            const int below = qMax(0, full.bottom() - avail.bottom());
            menu->setProperty("krimbleMenuDeskFrame", qMax(8, (above + below + 1) / 2 + 2));
        };
        krimbleFrame();
        QObject::connect(menu, &QMenu::aboutToShow, menu, krimbleFrame);
    }
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_menu && event->type() == QEvent::Show && m_bar && m_menu->isWindow()) {
            const qreal dpr = qMax<qreal>(1.0, m_menu->devicePixelRatioF());
            const QRect nameRect = m_bar->actionGeometry(m_action);
            // QPoint wanted = m_bar->mapToGlobal(QPoint(nameRect.left(), qMin(m_bar->height(), nameRect.bottom() + 1) - qRound(6.0 / dpr)));
            // Krimble 2026-12-01 4:58 AM MST (George, .85 c66ebcb: "3. File still opens under orange K." "Didn't we just move the file
            // menu a few pixels to the right to fix this?"): the Nov 20 change moved the word File, not the menu. The File item is
            // wider than its word (the word is centered in it), and its left edge starts under the K. The menu now starts where the
            // word starts. Same on .85 and .86.
            const QString krimbleTitle = m_action ? QString(m_action->text()).remove(QLatin1Char('&')) : QString();
            const int krimbleWordInset = qMax(0, (nameRect.width() - QFontMetrics(m_bar->font()).horizontalAdvance(krimbleTitle)) / 2);
            // QPoint wanted = m_bar->mapToGlobal(QPoint(nameRect.left() + krimbleWordInset, qMin(m_bar->height(), nameRect.bottom() + 1) - qRound(6.0 / dpr)));
            // Krimble 2026-12-06 4:27 AM MST (.90; Dec 5 2:09 PM: "You don't have to start at the titles left edge, but there does need
            // to be 100% edge contact between the title area and the menu. No gaps." Dec 6 4:23 AM: "3. Fix."): the menu starts at the
            // title's left edge, so its top runs under the whole title, and its top sits on the title's bottom edge (the 6-pixel
            // overlap up into the title is gone). The K now has its own full room (KrimbleMenuBarAndQuickAdjust.inc), so File's
            // left edge is clear of it.
            Q_UNUSED(krimbleWordInset);
            Q_UNUSED(dpr);
            QPoint wanted = m_bar->mapToGlobal(QPoint(nameRect.left(), qMin(m_bar->height(), nameRect.bottom() + 1)));
            QScreen *screen = QGuiApplication::screenAt(wanted);
            if (!screen) screen = QGuiApplication::primaryScreen();
            const QRect avail = screen->availableGeometry();
            // QMenuPrivate::popup() caps native width at the screen, while
            // actionGeometry retains full-width columns. Restore natural
            // width without changing column breaks or row height.
            const int naturalWidth = m_menu->sizeHint().width();
            if (naturalWidth > m_menu->width()) m_menu->resize(naturalWidth, m_menu->height());
            wanted.setY(qMax(wanted.y(), avail.top()));
            // wanted.setX(qMin(wanted.x(), avail.right() + 1 - m_menu->width()));
            // Krimble 2026-12-06 4:39 AM MST (.90; "When a menu title is at the far right side of the screen you can't fit the menu if
            // it starts from the left edge."): a menu that does not fit from its title's left edge ends at its title's right edge
            // instead, so it still runs under the whole title.
            if (wanted.x() + m_menu->width() > avail.right() + 1)
                wanted.setX(m_bar->mapToGlobal(QPoint(nameRect.right() + 1, 0)).x() - m_menu->width());
            wanted.setX(qMin(wanted.x(), avail.right() + 1 - m_menu->width()));
            wanted.setX(qMax(wanted.x(), avail.left()));
            if (m_menu->pos() != wanted) m_menu->move(wanted);
        }
        if (watched == m_menu && m_bar && (event->type() == QEvent::Show || event->type() == QEvent::Hide)) {
            QPointer<QMenuBar> bar = m_bar;
            QTimer::singleShot(0, bar, [bar]() {
                if (!bar) return;
                if (QWidget *overlay = bar->findChild<QWidget*>(QStringLiteral("krimbleBevelOverlay"), Qt::FindDirectChildrenOnly)) overlay->update();
            });
        }
        return false;
    }
private:
    QPointer<QMenu> m_menu;
    QPointer<QMenuBar> m_bar;
    QPointer<QAction> m_action;
};

// A submenu (Edit > Fill, Edit > Transform...) gets the same row height and the same room before and after the text
// as the menu it opens from. Without this, Fill's submenu had no room at the left of its words and looked cramped.
// The values are measured from the parent menu each time the submenu opens (the screen's density decides them).
static void krimbleMatchSubmenu(QMenu *parent, QMenu *sub)
{
    if (!parent || !sub) return;
    QAction *sample = nullptr;
    Q_FOREACH (QAction *a, parent->actions()) {
        if (a->isVisible() && !a->isSeparator() && !a->menu()) { sample = a; break; }
    }
    if (!sample) return;
    const int rowH = parent->actionGeometry(sample).height();
    if (rowH <= 0) return;
    const int textH = sub->fontMetrics().height();
    const int vertical = qMax(0, (rowH - textH) / 2);
    const int left = qRound(rowH * 0.68);   // on the phone the parent's words start 47 real px in, on 69 real px rows
    const QString sheet = QStringLiteral("QMenu::item { padding: %1px %2px %3px %4px; } QMenu::item:selected { color: #ffffff; background: #0b87dd; }")
                              .arg(vertical).arg(left).arg(rowH - textH - vertical).arg(left);
    if (sub->styleSheet() != sheet) sub->setStyleSheet(sheet);
}

// Krimble 2026-12-06 4:39 AM MST (.90; landscape menus split into columns: "If splitting the menu makes sense, do the splits on
// the separators wherever possible so the horizontal separator becomes the vertical one."): when a menu is too tall for the screen
// and Qt splits it into columns, each break is moved up to the last separator in the column. The separator is hidden and an empty,
// untappable spacer fills the rest of the column, so the group after it starts the next column; the line between the columns is
// drawn by the style (KrimbleButtonStyle.h krimblePaintMenuDividers). A separator that already falls at a break is just hidden.
// Undone and worked out again each time the menu opens, so turning the phone is followed.
// 2026-12-07 9:27 PM MST ("Dividing up the panels menu based on the separators looks ok when they fit on screen, but in a 365% view the
// last section disappears." / "Yes." to: split at separators only when it doesn't add a column, otherwise keep Qt's own breaks): moving a
// break up to a separator leaves room at the bottom of the column, which can push rows into one more column than Qt made, and that column
// can land past the screen's edge. The columns Qt makes are counted first;
// if separator-aligned breaks create an additional column, keep Qt's original
// breaks. Existing columns may extend outward past the screen at full width.
static void krimbleUndoColumnBreaks(QMenu *menu)
{
    Q_FOREACH (QAction *a, menu->actions()) {
        if (a->objectName() == QLatin1String("krimbleColumnFiller")) {
            menu->removeAction(a);
            a->deleteLater();
        } else if (a->property("krimbleHiddenSeparator").toBool()) {
            a->setProperty("krimbleHiddenSeparator", false);
            a->setVisible(true);
        }
    }
}

static int krimbleMenuColumnCount(QMenu *menu)
{
    QList<int> lefts;
    Q_FOREACH (QAction *a, menu->actions()) {
        if (!a->isVisible()) continue;
        const QRect g = menu->actionGeometry(a);
        if (g.isEmpty()) continue;
        if (!lefts.contains(g.left())) lefts << g.left();
    }
    return lefts.size();
}

static void krimbleBreakColumnsAtSeparatorsInner(QMenu *menu);

static void krimbleBreakColumnsAtSeparators(QMenu *menu)
{
    if (!menu) return;
    krimbleUndoColumnBreaks(menu);
    // Filter has only a few commands before its long category list. Moving its break
    // back to a separator leaves almost the entire first column blank. Let Qt fill
    // each column in order, keeping the original separators and command grouping.
    if (menu->objectName() == QLatin1String("Filter")) return;
    const int qtColumns = krimbleMenuColumnCount(menu);
    if (qtColumns < 2) return;
    krimbleBreakColumnsAtSeparatorsInner(menu);
    if (krimbleMenuColumnCount(menu) > qtColumns) krimbleUndoColumnBreaks(menu);
}

// static void krimbleBreakColumnsAtSeparators(QMenu *menu)
// {
//     if (!menu) return;
//     Q_FOREACH (QAction *a, menu->actions()) {
//         if (a->objectName() == QLatin1String("krimbleColumnFiller")) {
//             menu->removeAction(a);
//             a->deleteLater();
//         } else if (a->property("krimbleHiddenSeparator").toBool()) {
//             a->setProperty("krimbleHiddenSeparator", false);
//             a->setVisible(true);
//         }
//     }
static void krimbleBreakColumnsAtSeparatorsInner(QMenu *menu)   // 2026-12-07 9:27 PM MST: the splits themselves, unchanged
{
    for (int pass = 0; pass < 8; ++pass) {
        QList<QAction *> shown;
        Q_FOREACH (QAction *a, menu->actions()) {
            if (a->isVisible() && !menu->actionGeometry(a).isEmpty()) shown << a;
        }
        if (shown.size() < 2) return;
        QList<int> lefts;
        Q_FOREACH (QAction *a, shown) {
            const int left = menu->actionGeometry(a).left();
            if (!lefts.contains(left)) lefts << left;
        }
        if (lefts.size() <= pass + 1) return;
        int first = -1, last = -1;
        for (int i = 0; i < shown.size(); ++i) {
            if (menu->actionGeometry(shown[i]).left() != lefts[pass]) continue;
            if (first < 0) first = i;
            last = i;
        }
        if (first < 0 || last + 1 >= shown.size()) return;
        QAction *next = shown[last + 1];
        if (next->isSeparator()) {
            next->setProperty("krimbleHiddenSeparator", true);
            next->setVisible(false);
            continue;
        }
        if (shown[last]->isSeparator()) {
            shown[last]->setProperty("krimbleHiddenSeparator", true);
            shown[last]->setVisible(false);
            continue;
        }
        int sep = -1;
        for (int i = last - 1; i > first; --i) {
            if (shown[i]->isSeparator()) { sep = i; break; }
        }
        if (sep < 0) continue;   // no separator in this column: Qt's own break stays
        const int fill = menu->actionGeometry(shown[last]).bottom() - menu->actionGeometry(shown[sep]).top() + 1;
        QWidget *spacer = new QWidget(menu);
        spacer->setFixedSize(1, qMax(1, fill));
        spacer->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        spacer->setEnabled(false);
        QWidgetAction *filler = new QWidgetAction(menu);
        filler->setObjectName(QStringLiteral("krimbleColumnFiller"));
        filler->setDefaultWidget(spacer);
        filler->setEnabled(false);
        menu->insertAction(shown[sep], filler);
        shown[sep]->setProperty("krimbleHiddenSeparator", true);
        shown[sep]->setVisible(false);
    }
}

static void krimbleInstallMenuShortcutStripping(QMainWindow *win)
{
    Q_FOREACH (QAction *top, win->menuBar()->actions()) {
        QMenu *menu = top->menu();
        if (!menu || menu->property("krimbleShortcutsStripped").toBool()) continue;
        menu->setProperty("krimbleShortcutsStripped", true);
        new KrimbleMenuPlacer(menu, win->menuBar(), top);
        QObject::connect(menu, &QMenu::aboutToShow, menu, [menu]() {
            Q_FOREACH (QAction *a, menu->actions()) {
                if (QMenu *sub = a->menu()) {
                    if (sub->property("krimbleSubmenuMatched").toBool()) continue;
                    sub->setProperty("krimbleSubmenuMatched", true);
                    QPointer<QMenu> parentMenu = menu;
                    QObject::connect(sub, &QMenu::aboutToShow, sub, [parentMenu, sub]() { krimbleMatchSubmenu(parentMenu, sub); });
                }
            }
        });
        QSharedPointer<KrimbleSavedShortcuts> saved(new KrimbleSavedShortcuts());
        QObject::connect(menu, &QMenu::aboutToShow, menu, [menu, saved]() {
            krimbleStripShortcuts(menu, saved.data(), 0);
        });
        QObject::connect(menu, &QMenu::aboutToShow, menu, [menu]() { krimbleBreakColumnsAtSeparators(menu); });   // 2026-12-06 4:39 AM
        QObject::connect(menu, &QMenu::aboutToHide, menu, [saved]() {
            for (int i = 0; i < saved->size(); ++i) {
                if (saved->at(i).first) saved->at(i).first->setShortcuts(saved->at(i).second);
            }
            saved->clear();
        });
#if 0
        QString menuTitle = top->text();
        menuTitle.remove(QLatin1Char('&'));
        QObject::connect(menu, &QMenu::aboutToShow, menu, [menu, menuTitle]() {
            if (menu->findChild<QWidgetAction*>(QStringLiteral("krimbleMenuHeading"))) {
                // still there from the last time: make sure it is the first one
                QAction *headingAction = menu->findChild<QWidgetAction*>(QStringLiteral("krimbleMenuHeading"));
                if (menu->actions().value(0) == headingAction) return;
            }
            int itemCount = 0;
            Q_FOREACH (QAction *a, menu->actions()) {
                if (!a->isSeparator() && a->isVisible()) ++itemCount;
            }
            if (itemCount < 12) return;
            QWidgetAction *heading = menu->findChild<QWidgetAction*>(QStringLiteral("krimbleMenuHeading"));
            QAction *divider = menu->findChild<QAction*>(QStringLiteral("krimbleMenuHeadingDivider"));
            if (!heading) {
                heading = new QWidgetAction(menu);
                heading->setObjectName(QStringLiteral("krimbleMenuHeading"));
                QLabel *label = new QLabel(menuTitle);
                label->setStyleSheet(QStringLiteral("QLabel { font-weight: bold; padding: 8px 14px; color: #e6e6e6; background-color: #373952; }"));
                heading->setDefaultWidget(label);
                divider = new QAction(menu);
                divider->setObjectName(QStringLiteral("krimbleMenuHeadingDivider"));
                divider->setSeparator(true);
            }
            menu->removeAction(heading);
            menu->removeAction(divider);
            QAction *firstAction = menu->actions().value(0);
            menu->insertAction(firstAction, heading);
            menu->insertAction(firstAction, divider);
        });
#endif
    }
}
#endif

#ifdef Q_OS_ANDROID
static void krimbleRemoveMinimumWidths(QMainWindow *win)
{
    Q_FOREACH (QDockWidget *dock, win->findChildren<QDockWidget*>()) {
        // George: "Minimum width for the toolbox should be one column." The toolbox is left out: its smallest width stays what its layout
        // gives (one column of icons).
        if (dock->objectName() == QLatin1String("ToolBox")) continue;
        if (QWidget *content = dock->widget()) {
            if (content->minimumWidth() != 1) content->setMinimumWidth(1);
        }
        if (QWidget *title = dock->titleBarWidget()) {
            if (title->minimumWidth() != 1) title->setMinimumWidth(1);
        }
    }
    if (QWidget *central = win->centralWidget()) {
        if (central->minimumWidth() != 1) central->setMinimumWidth(1);
    }
    Q_FOREACH (QDockWidget *dock, win->findChildren<QDockWidget*>()) {
        if (dock->objectName() != QLatin1String("KisLayerBox")) continue;
        QWidget *content = dock->widget();
        if (!content || content->property("krimbleEdgeMargin").toBool()) continue;
        content->setProperty("krimbleEdgeMargin", true);
        QComboBox *blendCombo = content->findChild<QComboBox*>();
        if (blendCombo) {
            QBoxLayout *rowLayout = nullptr;
            std::function<QBoxLayout*(QLayout*)> findRow = [&](QLayout *layout) -> QBoxLayout* {
                if (!layout) return nullptr;
                for (int i = 0; i < layout->count(); ++i) {
                    QLayoutItem *item = layout->itemAt(i);
                    if (item->widget() == blendCombo) return qobject_cast<QBoxLayout*>(layout);
                    if (QLayout *child = item->layout()) {
                        if (QBoxLayout *found = findRow(child)) return found;
                    }
                }
                return nullptr;
            };
            rowLayout = findRow(content->layout());
            if (rowLayout && (rowLayout->direction() == QBoxLayout::LeftToRight)) {
                rowLayout->insertSpacing(0, 24);
            }
            // Krimble 2026-12-05 11:21 PM MST (George: "Layers has two full rows of dead space. One on top and one at the bottom."):
            // the extra 20 units above the Layers top rows are gone; the panel keeps its own 6-unit top margin.
            // QMargins topMargins = content->contentsMargins();
            // topMargins.setTop(topMargins.top() + 20);
            // content->setContentsMargins(topMargins);
        }
    }
}
#endif

