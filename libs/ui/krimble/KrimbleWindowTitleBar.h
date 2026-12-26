/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <KSqueezedTextLabel>
#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QToolBar>
#include <QToolButton>
#include <QWindow>

inline void krimblePaintWindowBevel(QPainter &painter, const QRect &rect, const QColor &base, bool pressed = false)
{
    const QColor light = base.lighter(165);
    const QColor dark = base.darker(175);
    const int edge = 2;
    painter.fillRect(rect.x(), rect.y(), rect.width(), edge, pressed ? dark : light);
    painter.fillRect(rect.x(), rect.y(), edge, rect.height(), pressed ? dark : light);
    painter.fillRect(rect.x(), rect.bottom() - edge + 1, rect.width(), edge, pressed ? light : dark);
    painter.fillRect(rect.right() - edge + 1, rect.y(), edge, rect.height(), pressed ? light : dark);
}

class KrimbleWindowCloseButton : public QToolButton
{
public:
    explicit KrimbleWindowCloseButton(QWidget *parent) : QToolButton(parent)
    {
        setText(QStringLiteral("×"));
        setAccessibleName(tr("Close window"));
        setFixedSize(36, 36);
        setFocusPolicy(Qt::NoFocus);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const QColor face = palette().color(QPalette::Button);
        painter.fillRect(rect(), face);
        krimblePaintWindowBevel(painter, rect(), face, isDown());
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(palette().color(QPalette::ButtonText), 3, Qt::SolidLine, Qt::RoundCap));
        const QPointF center(width() / 2.0, height() / 2.0);
        const qreal offset = width() / 5.0;
        painter.drawLine(center + QPointF(-offset, -offset), center + QPointF(offset, offset));
        painter.drawLine(center + QPointF(-offset, offset), center + QPointF(offset, -offset));
    }
};

class KrimbleWindowBevel : public QWidget
{
public:
    explicit KrimbleWindowBevel(QWidget *parent) : QWidget(parent)
    {
        setObjectName(QStringLiteral("krimbleWindowBevel"));
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        krimblePaintWindowBevel(painter, rect(), palette().color(QPalette::Window));
    }
};

inline void krimbleUpdateWindowBevel(QWidget *widget, bool showing)
{
    auto *bevel = widget->findChild<QWidget *>(QStringLiteral("krimbleWindowBevel"), Qt::FindDirectChildrenOnly);
    const bool enabled = widget->isWindow() && (widget->windowType() == Qt::Dialog || widget->windowType() == Qt::Tool)
        && !widget->windowFlags().testFlag(Qt::FramelessWindowHint);
    if (!enabled) {
        if (bevel) bevel->hide();
        return;
    }
    if (!bevel && showing) bevel = new KrimbleWindowBevel(widget);
    if (bevel) {
        bevel->setGeometry(widget->rect());
        bevel->raise();
        if (showing) bevel->show();
    }
}

class KrimbleWindowDragGrip : public QWidget
{
public:
    explicit KrimbleWindowDragGrip(QWidget *parent, bool sixLines = false)
        : QWidget(parent)
        , m_sixLines(sixLines)
    {
        setMinimumWidth(64);
        setFixedHeight(36);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setCursor(Qt::SizeAllCursor);
        setAccessibleName(tr("Move window"));
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const QColor gripColor = qApp->property("krimbleVenusTheme").toBool() ? QColor(Qt::white) : palette().color(QPalette::WindowText);
        painter.setPen(gripColor);
        if (m_sixLines) {
            // Match the Tool Options six-line grip on whole device pixels.
            const qreal dpr = devicePixelRatioF();
            const int h = qRound(height() * dpr);
            const int left = qRound(8 * dpr);
            const int right = qRound((width() - 8) * dpr);
            const int lines = 6;
            const int thick = qMin(3, qMax(1, h / 12));
            const int gap = qMin(9, qMax(thick + 1, (h - thick) / (lines - 1)));
            const int top = (h - ((lines - 1) * gap + thick)) / 2;
            QColor color = gripColor;
            color.setAlpha(150);
            painter.setRenderHint(QPainter::Antialiasing, false);
            painter.scale(1.0 / dpr, 1.0 / dpr);
            for (int i = 0; i < lines; ++i) {
                painter.fillRect(QRect(left, top + i * gap, right - left, thick), color);
            }
            return;
        }
        const QPoint center = rect().center();
        for (int offset : {-4, 0, 4}) {
            painter.drawLine(QPoint(8, center.y() + offset), QPoint(width() - 9, center.y() + offset));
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
    bool m_sixLines;
};

class KrimbleWindowTitleBar : public QWidget
{
public:
    explicit KrimbleWindowTitleBar(QWidget *window, QWidget *logo = nullptr, bool sixLineGrip = false)
        : QWidget(window)
    {
        setObjectName(QStringLiteral("krimbleWindowTitleBar"));
        setProperty("krimbleKeepRows", true);
        setAutoFillBackground(true);
        setLayoutDirection(Qt::LeftToRight);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        auto *row = new QHBoxLayout(this);
        row->setContentsMargins(8, 0, 0, 0);
        row->setSpacing(4);

        if (logo) {
            row->addWidget(logo, 1);
        } else {
            auto *title = new KSqueezedTextLabel(window->windowTitle(), this);
            title->setTextFormat(Qt::PlainText);
            title->setTextElideMode(Qt::ElideRight);
            title->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            connect(window, &QWidget::windowTitleChanged, title, &KSqueezedTextLabel::setText);
            row->addWidget(title);
        }
        row->addWidget(new KrimbleWindowDragGrip(this, sixLineGrip), 1);

        auto *close = new KrimbleWindowCloseButton(this);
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
