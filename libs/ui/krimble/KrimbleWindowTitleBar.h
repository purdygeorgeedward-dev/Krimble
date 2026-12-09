/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QToolBar>
#include <QToolButton>
#include <QWindow>

class KrimbleWindowDragGrip : public QWidget
{
public:
    explicit KrimbleWindowDragGrip(QWidget *parent)
        : QWidget(parent)
    {
        setFixedSize(44, 36);
        setCursor(Qt::SizeAllCursor);
        setAccessibleName(tr("Move window"));
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setPen(palette().color(QPalette::WindowText));
        const QPoint center = rect().center();
        for (int offset : {-4, 0, 4}) {
            painter.drawLine(center + QPoint(-8, offset), center + QPoint(8, offset));
        }
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() != Qt::LeftButton) {
            event->ignore();
            return;
        }
        m_dragOffset = event->globalPos() - window()->pos();
        event->accept();
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!(event->buttons() & Qt::LeftButton)) {
            return;
        }
        window()->move(event->globalPos() - m_dragOffset);
        event->accept();
    }

private:
    QPoint m_dragOffset;
};

class KrimbleWindowTitleBar : public QWidget
{
public:
    explicit KrimbleWindowTitleBar(QWidget *window)
        : QWidget(window)
    {
        setObjectName(QStringLiteral("krimbleWindowTitleBar"));
        setAutoFillBackground(true);
        setLayoutDirection(Qt::LeftToRight);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        auto *row = new QHBoxLayout(this);
        row->setContentsMargins(8, 0, 0, 0);
        row->setSpacing(4);

        auto *title = new QLabel(window->windowTitle(), this);
        title->setTextFormat(Qt::PlainText);
        title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        connect(window, &QWidget::windowTitleChanged, title, &QLabel::setText);
        row->addWidget(title, 1);
        row->addWidget(new KrimbleWindowDragGrip(this));

        auto *close = new QToolButton(this);
        close->setText(QStringLiteral("×"));
        close->setAccessibleName(tr("Close window"));
        close->setFixedSize(36, 36);
        close->setFocusPolicy(Qt::NoFocus);
        connect(close, &QToolButton::clicked, window, &QWidget::close);
        row->addWidget(close);
    }
};

inline void krimblePrepareWindowChrome(QWidget *widget)
{
    if (!widget || !widget->isWindow()) return;

    QWindow *window = widget->windowHandle();
    if (!window || window->isVisible()) return;

    const bool decorated = (widget->windowType() == Qt::Dialog || widget->windowType() == Qt::Tool)
        && !widget->windowFlags().testFlag(Qt::FramelessWindowHint);
    QWidget *titleBar = widget->findChild<QWidget *>(QStringLiteral("krimbleWindowTitleBar"), Qt::FindDirectChildrenOnly);
    if (!decorated) {
        // A detachable popup can reuse its widget when it returns to popup mode.
        if (titleBar) titleBar->hide();
        return;
    }

    // The Android platform creates its separate decoration window when this
    // QWindow becomes visible, after the QWidget's Show event. Change the
    // platform flag without reparenting the QWidget during its show sequence.
    window->setFlag(Qt::FramelessWindowHint);

    if (titleBar) {
        titleBar->show();
    } else if (QMainWindow *mainWindow = qobject_cast<QMainWindow *>(widget)) {
        // Keep the editor's existing menu and XMLGUI toolbars.
        if (mainWindow->findChild<QToolBar *>(QStringLiteral("krimbleWindowChromeToolbar"), Qt::FindDirectChildrenOnly)) return;
        auto *bar = new QToolBar(mainWindow);
        bar->setObjectName(QStringLiteral("krimbleWindowChromeToolbar"));
        bar->setMovable(false);
        bar->setFloatable(false);
        bar->toggleViewAction()->setVisible(false);
        bar->addWidget(new KrimbleWindowTitleBar(mainWindow));
        mainWindow->addToolBarBreak(Qt::TopToolBarArea);
        mainWindow->addToolBar(Qt::TopToolBarArea, bar);
        bar->show();
    } else if (QLayout *layout = widget->layout()) {
        if (!layout->menuBar()) {
            auto *bar = new KrimbleWindowTitleBar(widget);
            layout->setMenuBar(bar);
            bar->show();
            if (widget->width() < bar->minimumSizeHint().width()) {
                widget->resize(bar->minimumSizeHint().width(), widget->height());
            }
        }
    }
}
