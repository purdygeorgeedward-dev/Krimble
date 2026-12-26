/* This file is part of the KDE project
   SPDX-FileCopyrightText: 2007 Marijn Kruisselbrink <mkruisselbrink@kde.org>
   SPDX-FileCopyrightText: 2007 Thomas Zander <zander@kde.org>
   SPDX-FileCopyrightText: 2021 Alvin Wong <alvin@alvinhc.com>

   SPDX-License-Identifier: LGPL-2.0-or-later
*/

#include "KoDockWidgetTitleBar.h"
#include "KoDockWidgetTitleBar_p.h"
#include "KoDockWidgetTitleBarButton.h"

#include <KoIcon.h>
#include <kis_icon_utils.h>

#include <WidgetsDebug.h>
#include <klocalizedstring.h>

#include <QAbstractButton>
#include <QAction>
#include <QMenu>
#include <QMainWindow>
#include <QContextMenuEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QtMath>
#include <QApplication>
#include <QStyle>
#include <QStylePainter>
#include <QStyleOptionFrame>
#include <QMouseEvent>
#include <QPainterPath>
#include <QApplication>

#include <QTimer>
#include <QPointer>
#include <QCursor>
#include <KSqueezedTextLabel>
#include "KrimbleBWLook.h"

static inline bool hasFeature(const QDockWidget *dockwidget, QDockWidget::DockWidgetFeature feature)
{
    return (dockwidget->features() & feature) == feature;
}

constexpr int SPACING = 6;

KoDockWidgetTitleBar::KoDockWidgetTitleBar(QDockWidget* dockWidget)
        : QWidget(dockWidget), d(new Private(this))
{
    d->floatIcon = kisIcon("docker_float");
    d->floatButton = new KoDockWidgetTitleBarButton(this);
    d->floatButton->setIcon(d->floatIcon);
    connect(d->floatButton, SIGNAL(clicked()), SLOT(toggleFloating()));
    d->floatButton->setVisible(true);
    d->floatButton->setToolTip(i18nc("@info:tooltip", "Float Docker"));
    d->floatButton->setStyleSheet("border: 0");

    d->removeIcon = kisIcon("docker_close");
    d->closeButton = new KoDockWidgetTitleBarButton(this);
    d->closeButton->setIcon(d->removeIcon);
    connect(d->closeButton, SIGNAL(clicked()), dockWidget, SLOT(close()));
    d->closeButton->setVisible(true);
    d->closeButton->setToolTip(i18nc("@info:tooltip", "Close Docker"));
    d->closeButton->setStyleSheet("border: 0");

    d->lockIcon = kisIcon("docker_lock_a");
    d->lockButton = new KoDockWidgetTitleBarButton(this);
    d->lockButton->setCheckable(true);
    d->lockButton->setIcon(d->lockIcon);
    connect(d->lockButton, SIGNAL(toggled(bool)), SLOT(setLocked(bool)));
    d->lockButton->setVisible(false);
    d->lockButton->setToolTip(i18nc("@info:tooltip", "Lock Docker"));
    d->lockButton->setStyleSheet("border: 0");

    d->updateButtonSizes();

    d->titleLabel = new KSqueezedTextLabel(this);
    d->titleLabel->setTextElideMode(Qt::ElideRight);
    // Krimble 2026-12-05 11:30 PM MST (George: "Feature add: give panels long press popup menus for docking options."): the title
    // opens its docking menu by its own long press (mousePressEvent), so the app's general long press leaves it alone and the
    // menu does not open twice
    setProperty("KRITA_LONG_PRESS", false);
    d->titleLabel->setProperty("KRITA_LONG_PRESS", false);
    d->titleLabel->setText(dockWidget->windowTitle());

    QHBoxLayout *layout = new QHBoxLayout(this);
    // layout->setContentsMargins(2, 0, 2, 0);
    // 2026-12-01 (George: "Panels (most of them) need margins ... Negative space guides the viewer to the positive space." and
    // "Yes. Margins."): the panel name sat 2 units from the panel's left edge; it now starts 28 screen pixels in, the same
    // inset .85 already had and the same as the panel contents below it
    // The docker object name is assigned after construction. Scope this inset
    // by the actual Tool Options widget type, leaving every other panel alone.
    const int rightMargin = dockWidget->inherits("KoToolDocker") ? SPACING : 2;
    layout->setContentsMargins(2 + qRound(28.0 / qMax<qreal>(1.0, qApp->devicePixelRatio())), 5, rightMargin, 0);
    layout->setSpacing(SPACING);
    layout->addWidget(d->titleLabel, 1);
    layout->addWidget(d->floatButton);
    layout->addWidget(d->closeButton);

    connect(dockWidget, SIGNAL(featuresChanged(QDockWidget::DockWidgetFeatures)), SLOT(featuresChanged(QDockWidget::DockWidgetFeatures)));
    connect(dockWidget, SIGNAL(topLevelChanged(bool)), SLOT(topLevelChanged(bool)));
    connect(dockWidget, SIGNAL(windowTitleChanged(const QString &)), SLOT(dockWidgetTitleChanged(const QString &)));

    d->featuresChanged(QDockWidget::NoDockWidgetFeatures);
}

KoDockWidgetTitleBar::~KoDockWidgetTitleBar()
{
    delete d;
}

void KoDockWidgetTitleBar::setTitleTextHidden(bool hidden)
{
    d->titleTextHidden = hidden;
    QDockWidget *dock = qobject_cast<QDockWidget*>(parentWidget());
    d->titleLabel->setVisible(true);
    d->titleLabel->setText(d->shownTitle(dock ? dock->windowTitle() : QString()));
    if (dock) {
        if (QLabel *toolName = dock->findChild<QLabel*>(QStringLiteral("krimbleToolOptionsName"))) {
            const bool nameInRow = hidden && !d->tabbedTitle.isEmpty() && d->titleOverride.isEmpty();
            toolName->setVisible(!nameInRow && !toolName->text().isEmpty());
        }
    }
    update();
}

void KoDockWidgetTitleBar::setTabbedTitle(const QString &text)
{
    d->tabbedTitle = text;
    setTitleTextHidden(d->titleTextHidden);
}

void KoDockWidgetTitleBar::setTitleOverride(const QString &text)
{
    if (d->titleOverride == text) return;
    d->titleOverride = text;
    setTitleTextHidden(d->titleTextHidden);
}

void KoDockWidgetTitleBar::paintEvent(QPaintEvent*)
{
    QStylePainter p(this);

    QDockWidget *q = qobject_cast<QDockWidget*>(parentWidget());

    int fw = q->isFloating() ? q->style()->pixelMetric(QStyle::PM_DockWidgetFrameWidth, 0, q) : 0;
    int mw = q->style()->pixelMetric(QStyle::PM_DockWidgetTitleMargin, 0, q);

    QStyleOptionDockWidget titleOpt;
    titleOpt.initFrom(q);

    QSize lockButtonSize(0,0);
    if (d->lockButton->isVisible()) {
        lockButtonSize = d->lockButton->size();
    }

    int fusionTextOffset = 0;
    QRect styleTestRect = q->style()->subElementRect(QStyle::SE_DockWidgetFloatButton, &titleOpt, q);
    if (styleTestRect.width() < 16) {
        fusionTextOffset = d->lockButton->x();
    }

    titleOpt.rect = QRect(QPoint(fw + mw + lockButtonSize.width() + fusionTextOffset, 0),
                          QSize(geometry().width() - (fw * 2) -  mw - lockButtonSize.width(), geometry().height()));
    titleOpt.title = QString();
    titleOpt.closable = hasFeature(q, QDockWidget::DockWidgetClosable);
    titleOpt.floatable = hasFeature(q, QDockWidget::DockWidgetFloatable);
    p.drawControl(QStyle::CE_DockWidgetTitle, titleOpt);

    const bool venus = qApp->property("krimbleVenusTheme").toBool();
    if (venus) {
        p.fillRect(rect(), QColor(0, 0, 128));
        for (QAbstractButton *button : QList<QAbstractButton*>() << d->floatButton << d->closeButton << d->lockButton) {
            if (button && button->isVisible()) p.fillRect(button->geometry(), palette().color(QPalette::Button));
        }
    }

    // Krimble 2026-11-30 12:40 MST (.86, Cat Grey, George's values from the regular Ps; "#424242" picked on the top strip of the
    // toolbox): in Cat Grey the toolbox's title bar is #424242; the grip lines are drawn on it below
    if (qApp->property("krimbleCharcoalTheme").toBool() && q && q->objectName() == QLatin1String("ToolBox")) {
        p.fillRect(rect(), QColor(0x42, 0x42, 0x42));
    }

    // Krimble 2026-11-29 (George, refs 1000445726.jpg and 1000445749.jpg: "same lines on title sections of windows", "All"):
    // in Black and White a panel's title bar is the old Mac one: white, thin black stripes from edge to edge, the title and the
    // buttons on white, a black line under it. Lines on whole screen pixels.
    if (KrimbleBW::on()) {
        p.fillRect(rect(), Qt::white);
        KrimbleBW::paintStripes(p, QRectF(rect()).adjusted(4, 0, -4, 0));
        if (d->titleLabel && d->titleLabel->isVisible() && !d->titleLabel->text().isEmpty()) {
            const QRect g = d->titleLabel->geometry();
            const int w = d->titleLabel->fontMetrics().horizontalAdvance(d->titleLabel->text());
            p.fillRect(QRect(g.left() - 8, 0, w + 16, height()), Qt::white);
        }
        Q_FOREACH (QAbstractButton *b, QList<QAbstractButton*>() << d->floatButton << d->closeButton << d->lockButton) {
            if (b && b->isVisible()) p.fillRect(b->geometry().adjusted(-6, 0, 6, 0).intersected(QRect(b->geometry().left() - 6, 0, b->width() + 12, height())), Qt::white);
        }
        const qreal dprBW = KrimbleBW::dprOf(p);
        p.save();
        p.scale(1.0 / dprBW, 1.0 / dprBW);
        const int t = KrimbleBW::linePx(dprBW);
        const int H = qRound(height() * dprBW);
        p.fillRect(QRect(0, H - t, qRound(width() * dprBW), t), Qt::black);
        p.restore();
        return;
    }

    {
        const qreal dpr = devicePixelRatioF();
        int left = 12;
        const qreal gapDpr = qMax<qreal>(1.0, devicePixelRatioF());
        const bool toolOptions = q && q->objectName() == QLatin1String("sharedtooldocker");
        if (d->titleLabel && d->titleLabel->isVisible() && !d->titleLabel->text().isEmpty()) {
            const int textWidth = d->titleLabel->fontMetrics().horizontalAdvance(d->titleLabel->text());
            if (toolOptions) {
                const QRect label = d->titleLabel->contentsRect();
                left = d->titleLabel->geometry().left() + label.left() + qMin(label.width(), textWidth) + SPACING;
            } else {
                left = d->titleLabel->geometry().left() + textWidth + qRound(36.0 / gapDpr);
            }
        }
        // The Tool Options name label lives inside the scrollable dock body,
        // not on the title bar. It must not reserve title-bar grip space.
        if (q && !toolOptions) {
            if (QLabel *toolName = q->findChild<QLabel*>(QStringLiteral("krimbleToolOptionsName"))) {
                const int nameTop = toolName->mapTo(q, QPoint(0, 0)).y() - mapTo(q, QPoint(0, 0)).y();
                if (toolName->isVisible() && !toolName->text().isEmpty() && nameTop < height()) {
                    const int nameLeft = toolName->mapTo(q, QPoint(0, 0)).x() - mapTo(q, QPoint(0, 0)).x();
                    const int nameRight = nameLeft + toolName->contentsRect().left() + 6 + toolName->fontMetrics().horizontalAdvance(toolName->text());
                    left = qMax(left, nameRight + qRound(36.0 / gapDpr));
                }
            }
        }
        int right = width() - 12;
        Q_FOREACH (QAbstractButton *b, QList<QAbstractButton*>() << d->floatButton << d->closeButton << d->lockButton) {
            // if (b && b->isVisible()) right = qMin(right, b->geometry().left() - 12);
            // 2026-11-30 10:55 MST (.86, George: "I want the grips from the other version on the panels." "The one where the lines are on
            // the ColorLab logo and prominently featured on the other panels."): as in .85, the grip stops 70 screen pixels before the buttons
            if (b && b->isVisible()) right = qMin(right, b->geometry().left() - (toolOptions ? SPACING : qRound(70.0 / gapDpr)));
        }
        if (right - left >= 24) {
            // Krimble 2026-11-29 (George, 1000445670.jpg: "We are again having the problem with the grip pixels. Use real pixels. Don't let it do the weird thing."): drawn on whole screen pixels, so every line is the same thickness
            // const qreal thick = 3.0 / dpr;
            // const qreal gap = 9.0 / dpr;
            // QColor c = palette().color(QPalette::WindowText);
            // c.setAlpha(150);
            // const qreal mid = (height() + layout()->contentsMargins().top()) / 2.0;
            // for (int i = -1; i <= 1; ++i) p.fillRect(QRectF(left, mid + i * gap - thick / 2, right - left, thick), c);
            {
                QColor c = venus ? QColor(Qt::white) : palette().color(QPalette::WindowText);
                c.setAlpha(150);
                p.save();
                p.setRenderHint(QPainter::Antialiasing, false);
                p.scale(1.0 / dpr, 1.0 / dpr);
                // const int thickPx = 3, gapPx = 9, lines = 3;
                const int thickPx = 3, gapPx = 9, lines = 6;   // 2026-11-30 10:55 MST (.86, George, as above): six lines, as in .85
                const int L = qRound(left * dpr), R = qRound(right * dpr);
                const int top = (qRound(height() * dpr) - ((lines - 1) * gapPx + thickPx)) / 2;
                for (int n = 0; n < lines; ++n) p.fillRect(QRect(L, top + n * gapPx, R - L, thickPx), c);
                p.restore();
            }
        }
    }
}

void KoDockWidgetTitleBar::resizeEvent(QResizeEvent*)
{
    QDockWidget *q = qobject_cast<QDockWidget*>(parentWidget());

    if (q->isFloating() || (width() < (d->closeButton->width() + d->floatButton->width() + d->lockButton->width()) + 32)) {
        d->lockButton->setVisible(false);
    } else {
        d->lockButton->setVisible(false);
    }
}

void KoDockWidgetTitleBar::setLocked(bool locked)
{
    QDockWidget *q = qobject_cast<QDockWidget*>(parentWidget());

    d->locked = locked;
    d->lockButton->blockSignals(true);
    d->lockButton->setChecked(locked);
    d->lockButton->blockSignals(false);

    if (locked) {
        d->features = q->features();
        q->setFeatures(QDockWidget::NoDockWidgetFeatures);
    }
    else {
        q->setFeatures(d->features);
    }

    q->toggleViewAction()->setEnabled(!locked);
    d->closeButton->setEnabled(!locked);
    d->floatButton->setEnabled(!locked);
    d->floatButton->setVisible(!locked);

    d->updateIcons();
    q->setProperty("Locked", locked);
}

void KoDockWidgetTitleBar::updateIcons()
{
    d->updateIcons();
}

void KoDockWidgetTitleBar::Private::toggleFloating()
{
    QDockWidget *q = qobject_cast<QDockWidget*>(thePublic->parentWidget());

    q->setFloating(!q->isFloating());
    updateIcons();
}

void KoDockWidgetTitleBar::Private::topLevelChanged(bool topLevel)
{
    lockButton->setEnabled(!topLevel);
    updateIcons();
}

void KoDockWidgetTitleBar::Private::featuresChanged(QDockWidget::DockWidgetFeatures)
{
    QDockWidget *q = qobject_cast<QDockWidget*>(thePublic->parentWidget());

    closeButton->setVisible(hasFeature(q, QDockWidget::DockWidgetClosable));
    floatButton->setVisible(hasFeature(q, QDockWidget::DockWidgetFloatable));

    updateButtonSizes();
    thePublic->resizeEvent(0);
}

void KoDockWidgetTitleBar::Private::dockWidgetTitleChanged(const QString &title)
{
    titleLabel->setText(shownTitle(title));
}

void KoDockWidgetTitleBar::Private::updateIcons()
{
    lockIcon = (!locked) ? kisIcon("docker_lock_a") : kisIcon("docker_lock_b");
    lockButton->setIcon(lockIcon);

    floatButton->setIcon(kisIcon("docker_float"));
    closeButton->setIcon(kisIcon("docker_close"));

    thePublic->resizeEvent(0);
}

void KoDockWidgetTitleBar::Private::updateButtonSizes()
{
    const QDockWidget *q = qobject_cast<QDockWidget*>(thePublic->parentWidget());

    const int fw = q->isFloating() ? q->style()->pixelMetric(QStyle::PM_DockWidgetFrameWidth, 0, q) : 0;

    QStyleOptionDockWidget opt;
    opt.initFrom(q);
    opt.rect = QRect(QPoint(fw, fw), QSize(thePublic->geometry().width() - (fw * 2), thePublic->geometry().height() - (fw * 2)));
    opt.title = q->windowTitle();
    opt.closable = true;
    opt.floatable = hasFeature(q, QDockWidget::DockWidgetFloatable);

    const QRect closeRect = q->style()->subElementRect(QStyle::SE_DockWidgetCloseButton, &opt, q);
    QSize buttonSize = closeRect.size();
    if (buttonSize.width() < 16) {
        buttonSize = QSize(16, 16);
    } else if (buttonSize.width() != buttonSize.height()) {
        buttonSize.setHeight(buttonSize.width());
    }

    floatButton->setFixedSize(buttonSize);
    closeButton->setFixedSize(buttonSize);
    lockButton->setFixedSize(buttonSize);
}

#include "moc_KoDockWidgetTitleBar.cpp"

void KoDockWidgetTitleBar::contextMenuEvent(QContextMenuEvent *event)
{
    QDockWidget *dock = qobject_cast<QDockWidget*>(parentWidget());
    QMainWindow *mainWindow = dock ? qobject_cast<QMainWindow*>(dock->parentWidget()) : nullptr;
    if (!dock || !mainWindow || d->lockButton->isChecked()) {
        QWidget::contextMenuEvent(event);
        return;
    }
    ++d->krimbleHoldToken;   // a long press that is still waiting does not open a second menu
    krimbleShowDockMenu(event->globalPos());
}

void KoDockWidgetTitleBar::krimbleShowDockMenu(const QPoint &globalPos)
{
    QDockWidget *dock = qobject_cast<QDockWidget*>(parentWidget());
    QMainWindow *mainWindow = dock ? qobject_cast<QMainWindow*>(dock->parentWidget()) : nullptr;
    if (!dock || !mainWindow || d->lockButton->isChecked()) return;
    const Qt::DockWidgetArea current = dock->isFloating() ? Qt::NoDockWidgetArea : mainWindow->dockWidgetArea(dock);
    QMenu menu(this);
    const struct { QString text; Qt::DockWidgetArea area; } entries[] = {
        {i18n("Dock Left"), Qt::LeftDockWidgetArea},
        {i18n("Dock Right"), Qt::RightDockWidgetArea},
        {i18n("Dock Top"), Qt::TopDockWidgetArea},
        {i18n("Dock Bottom"), Qt::BottomDockWidgetArea}
    };
    for (const auto &entry : entries) {
        QAction *action = menu.addAction(entry.text);
        action->setCheckable(true);
        action->setChecked(current == entry.area);
        action->setEnabled(true);
        const Qt::DockWidgetArea area = entry.area;
        connect(action, &QAction::triggered, dock, [dock, mainWindow, area]() {
            dock->setAllowedAreas(Qt::AllDockWidgetAreas);
            mainWindow->addDockWidget(area, dock);
            if (dock->isFloating()) {
                dock->setFloating(false);
            }
            dock->show();
            // Dec 11, 2026 ("We need to just pull the stacking feature."): join a panel already on that side as a tab, not below it.
            // Dec 11, 2026, 6:01 PM MST ("Desktop can stack, but it makes no sense on mobile platforms"): Android only.
#ifdef Q_OS_ANDROID
            if (dock->objectName() != QLatin1String("ToolBox")) {
                Q_FOREACH (QDockWidget *other, mainWindow->findChildren<QDockWidget*>()) {
                    if (other == dock || other->isFloating() || !other->isVisible()
                        || other->objectName() == QLatin1String("ToolBox") || mainWindow->dockWidgetArea(other) != area) continue;
                    mainWindow->tabifyDockWidget(other, dock);
                    dock->raise();
                    break;
                }
            }
#endif
        });
    }
    menu.addSeparator();
    QAction *undock = menu.addAction(i18n("Undock"));
    undock->setCheckable(true);
    undock->setChecked(dock->isFloating());
    connect(undock, &QAction::triggered, dock, [dock]() { dock->setFloating(true); });

    menu.addSeparator();
    const QList<QDockWidget*> tabMates = mainWindow->tabifiedDockWidgets(dock);
    // Dec 11, 2026 ("We need to just pull the stacking feature."): Stack Below is taken out of the panel menu.
    // if (!dock->isFloating() && !tabMates.isEmpty()) {
    //     QDockWidget *mate = tabMates.first();
    //     QAction *stackBelow = menu.addAction(i18n("Stack Below %1", mate->windowTitle()));
    //     connect(stackBelow, &QAction::triggered, dock, [dock, mainWindow, mate]() {
    //         dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    //         mainWindow->splitDockWidget(mate, dock, Qt::Vertical);
    //         dock->show();
    //     });
    // }
    // Dec 11, 2026, 6:01 PM MST ("Desktop can stack, but it makes no sense on mobile platforms"): Stack Below stays on desktop.
#ifndef Q_OS_ANDROID
    if (!dock->isFloating() && !tabMates.isEmpty()) {
        QDockWidget *mate = tabMates.first();
        QAction *stackBelow = menu.addAction(i18n("Stack Below %1", mate->windowTitle()));
        connect(stackBelow, &QAction::triggered, dock, [dock, mainWindow, mate]() {
            dock->setAllowedAreas(Qt::AllDockWidgetAreas);
            mainWindow->splitDockWidget(mate, dock, Qt::Vertical);
            dock->show();
        });
    }
#endif
    QMenu *tabWith = menu.addMenu(i18n("Tab With"));
    bool anyOther = false;
    Q_FOREACH (QDockWidget *other, mainWindow->findChildren<QDockWidget*>()) {
        if (other == dock || other->isFloating() || !other->isVisible() || tabMates.contains(other)
            || other->objectName() == QLatin1String("ToolBox") || dock->objectName() == QLatin1String("ToolBox")) continue;
        anyOther = true;
        QAction *tab = tabWith->addAction(other->windowTitle());
        connect(tab, &QAction::triggered, dock, [dock, mainWindow, other]() {
            dock->setAllowedAreas(Qt::AllDockWidgetAreas);
            if (dock->isFloating()) {
                mainWindow->addDockWidget(mainWindow->dockWidgetArea(other), dock);
                dock->setFloating(false);
            }
            mainWindow->tabifyDockWidget(other, dock);
            dock->show();
            dock->raise();
        });
    }
    tabWith->setEnabled(anyOther);
    // KRIMBLE 2026-12-07 9:45 PM MST ("or send something to one, like dragging or sending the side panels or the toolbox ...
    // to the second screen"): Send to Screen. The screen dots live in the main window as "krimbleScreenDots"; setting their
    // "krimbleSendTo" property moves this panel to that screen.
    if (QWidget *dots = mainWindow->findChild<QWidget*>(QStringLiteral("krimbleScreenDots"))) {
        const int count = dots->property("krimbleScreenCount").toInt();
        if (count > 1) {
            menu.addSeparator();
            QMenu *sendMenu = menu.addMenu(i18n("Send to Screen"));
            for (int i = 0; i < count; ++i) {
                QAction *send = sendMenu->addAction(i18n("Screen %1", i + 1));
                QPointer<QWidget> dotsGuard(dots);
                connect(send, &QAction::triggered, dock, [dock, dotsGuard, i]() {
                    if (!dotsGuard) return;
                    dotsGuard->setProperty("krimbleSendItem", QVariant::fromValue<QObject*>(dock));
                    dotsGuard->setProperty("krimbleSendTo", i);
                });
            }
        }
    }
    // menu.exec(event->globalPos());
    menu.exec(globalPos);
}

void KoDockWidgetTitleBar::mousePressEvent(QMouseEvent *event)
{
    // Krimble 2026-12-05 11:30 PM MST (George: "Feature add: give panels long press popup menus for docking options."): a finger
    // held still on the title for 500 ms opens the docking menu. The press still goes on to the panel, so dragging works as
    // before; a finger that has moved away or lifted by then opens nothing.
    if (event->button() == Qt::LeftButton) {
        const int token = ++d->krimbleHoldToken;
        d->krimbleHoldGlobal = event->globalPos();
        QPointer<KoDockWidgetTitleBar> self(this);
        QTimer::singleShot(500, this, [self, token]() {
            if (!self || token != self->d->krimbleHoldToken) return;
            if (!(QApplication::mouseButtons() & Qt::LeftButton)) return;
            if ((QCursor::pos() - self->d->krimbleHoldGlobal).manhattanLength() > QApplication::startDragDistance()) return;
            self->krimbleShowDockMenu(self->d->krimbleHoldGlobal);
        });
    }
    event->ignore();
    return;
    QDockWidget *q = qobject_cast<QDockWidget*>(parentWidget());
    if (!q || q->isFloating() || event->button() != Qt::LeftButton || !hasFeature(q, QDockWidget::DockWidgetMovable)) {
        event->ignore();
        return;
    }
    d->pressed = true;
    d->dragging = false;
    d->pressGlobal = event->globalPos();
    event->accept();
}

void KoDockWidgetTitleBar::mouseMoveEvent(QMouseEvent *event)
{
    QDockWidget *q = qobject_cast<QDockWidget*>(parentWidget());
    if (!q || !d->pressed) {
        event->ignore();
        return;
    }
    if (!d->dragging) {
        if ((event->globalPos() - d->pressGlobal).manhattanLength() < QApplication::startDragDistance()) {
            event->accept();
            return;
        }
        d->grabOffset = d->pressGlobal - q->mapToGlobal(QPoint(0, 0));
        q->setFloating(true);
        d->dragging = true;
        qApp->installEventFilter(this);
    }
    q->move(event->globalPos() - d->grabOffset);
    event->accept();
}

void KoDockWidgetTitleBar::mouseReleaseEvent(QMouseEvent *event)
{
    if (!d->pressed) {
        event->ignore();
        return;
    }
    d->pressed = false;
    if (d->dragging) {
        d->dragging = false;
        qApp->removeEventFilter(this);
    }
    event->accept();
}

bool KoDockWidgetTitleBar::eventFilter(QObject *watched, QEvent *event)
{
    if (d->dragging) {
        if (event->type() == QEvent::MouseMove) {
            QDockWidget *q = qobject_cast<QDockWidget*>(parentWidget());
            if (q) q->move(static_cast<QMouseEvent*>(event)->globalPos() - d->grabOffset);
        } else if (event->type() == QEvent::MouseButtonRelease) {
            d->pressed = false;
            d->dragging = false;
            qApp->removeEventFilter(this);
        }
    }
    return QWidget::eventFilter(watched, event);
}
