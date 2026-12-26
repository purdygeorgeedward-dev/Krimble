/*
 * SPDX-FileCopyrightText: 2018 Alvin Wong <alvinhochun@gmail.com>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef KO_TOOLBOX_SCROLL_AREA_H
#define KO_TOOLBOX_SCROLL_AREA_H

#include "KoToolBox_p.h"
#include "KoToolBoxLayout_p.h"

#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QScreen>
#include <QGuiApplication>
#include <QStyleOption>
#include <QToolButton>
#include <QResizeEvent>
#include <KisKineticScroller.h>

class KoToolBoxScrollArea : public QScrollArea
{
    Q_OBJECT
public:
    KoToolBoxScrollArea(KoToolBox *toolBox, QWidget *parent)
        : QScrollArea(parent)
        , m_toolBox(toolBox)
        , m_orientation(Qt::Vertical)
        , m_scrollPrev(new QToolButton(this))
        , m_scrollNext(new QToolButton(this))
    {
        setFrameShape(QFrame::NoFrame);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

        m_toolBox->setOrientation(m_orientation);
        setWidget(m_toolBox);

        m_scrollPrev->setAutoRepeat(true);
        m_scrollPrev->setAutoFillBackground(true);
        m_scrollPrev->setFocusPolicy(Qt::NoFocus);
        connect(m_scrollPrev, &QToolButton::clicked, this, &KoToolBoxScrollArea::doScrollPrev);
        m_scrollNext->setAutoRepeat(true);
        m_scrollNext->setAutoFillBackground(true);
        m_scrollNext->setFocusPolicy(Qt::NoFocus);
        connect(m_scrollNext, &QToolButton::clicked, this, &KoToolBoxScrollArea::doScrollNext);
        // These are for filtering the mouse wheel events:
        m_scrollPrev->installEventFilter(this);
        m_scrollNext->installEventFilter(this);

        m_scrollPrev->hide();
        m_scrollNext->hide();

        // Krimble 2026-12-06 6:06 AM MST (.90; "Isn't it possible to just slide the icons up and down with a finger like the pan
        // tool instead of using a scrollbar?" / "We should make the toolbox do that when it's partially hidden too."): when part
        // of the toolbox is hidden, the tools slide with a finger (the same finger sliding the lists use). Still no scroll bars
        // and no scroll arrows. The Nov 28 removal (e8b0041c, "Make interface components simply do what they do") took this out.
        KisKineticScroller::createPreconfiguredScroller(this);
    }

    void setOrientation(Qt::Orientation orientation)
    {
        m_orientation = orientation;
        m_toolBox->setOrientation(orientation);
        layoutItems();
    }

    void setCompact(bool state) {
        m_toolBox->setCompact(state);
        layoutItems();
    }

    Qt::Orientation orientation() const
    {
        return m_orientation;
    }

    QSize minimumSizeHint() const override
    {
        // return m_toolBox->minimumSizeHint();
        // 2026-11-30 10:15 MST (.86, George: "The minimum height for the toolbox should always be defined by the contents. All tools should be visible at all times unless it goes off screen, which is fine. No cutoffs. No scrolling. A solid box.")
        // Floating and vertical: the smallest height is every tool at the current width, so Qt's own layout keeps the
        // floating box from being made shorter than its tools (no watcher, no timer). Docked, it is as before, so the
        // main window is never made taller than the screen.
        QSize s = m_toolBox->minimumSizeHint();
        if (m_orientation == Qt::Vertical && m_toolBox->isFloating()) {
            const int frame = height() - viewport()->height();
            // s.setHeight(qMax(s.height(), m_toolBox->toolBoxLayout()->heightForWidth(viewport()->width()) + frame));
            // Krimble 2026-12-06 6:08 AM MST (.90; "Should a floating toolbox stop at the screen edge so the rest slides?" / "I think so. That's especially useful in single column mode."): the smallest height is every tool, but never past the screen's
            // bottom edge; the tools below slide up with a finger.
            int full = m_toolBox->toolBoxLayout()->heightForWidth(viewport()->width()) + frame;
            if (isVisible()) {
                if (QScreen *screenPtr = screen() ? screen() : QGuiApplication::primaryScreen()) {
                    const int room = screenPtr->availableGeometry().bottom() + 1 - mapToGlobal(QPoint(0, 0)).y();
                    if (room > 0) full = qMin(full, room);
                }
            }
            s.setHeight(qMax(s.height(), full));
        }
        return s;
    }

    void setPreferredColumns(int columns)
    {
        const int wanted = qMax(1, columns);
        if (m_preferredColumns == wanted) return;
        m_preferredColumns = wanted;
        updateGeometry();
    }

    QSize sizeHint() const override
    {
        if (m_orientation == Qt::Vertical) {
            // The content has a one-cell minimum, but the preferred dock width
            // must follow the owner's column setting, not the old two-cell hint.
            const KoToolBoxLayout *grid = m_toolBox->toolBoxLayout();
            const int oneIcon = grid->minimumSize().width();
            if (oneIcon > 0) {
                const int span = m_preferredColumns * oneIcon;
                return QSize(span, grid->heightForWidth(span));
            }
        }
        return m_toolBox->sizeHint();
    }

public Q_SLOTS:

protected:
    bool event(QEvent *event) override
    {
        if (event->type() == QEvent::LayoutRequest) {
            // LayoutRequest can be triggered by icon changes, so resize the toolbox
            layoutItems();
            // The toolbox might have changed the sizeHint and minimumSizeHint
            updateGeometry();
        }
        return QScrollArea::event(event);
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        // The toolbuttons eat the wheel events, so we filter them for our use.
        if ((watched == m_scrollPrev || watched == m_scrollNext) && event->type() == QEvent::Wheel) {
            wheelEvent(static_cast<QWheelEvent *>(event));
            return true;
        }
        return QScrollArea::eventFilter(watched, event);
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QScrollArea::resizeEvent(event);
        // Lay out against the viewport after the base scroll-area resize has settled.
        layoutItems();
        updateScrollButtons();
        // 2026-11-30 (.86): a new width means a new number of columns, so a new smallest height (minimumSizeHint above)
        if (event->size().width() != event->oldSize().width()) updateGeometry();
    }

    void wheelEvent(QWheelEvent *event) override
    {
        event->ignore();
    }

    void scrollContentsBy(int dx, int dy) override
    {
        QScrollArea::scrollContentsBy(dx, dy);
        updateScrollButtons();
    }

private Q_SLOTS:
    void doScrollPrev()
    {
        if (m_orientation == Qt::Vertical) {
            verticalScrollBar()->triggerAction(QAbstractSlider::SliderSingleStepSub);
        } else {
            horizontalScrollBar()->triggerAction(QAbstractSlider::SliderSingleStepSub);
        }
    }

    void doScrollNext()
    {
        if (m_orientation == Qt::Vertical) {
            verticalScrollBar()->triggerAction(QAbstractSlider::SliderSingleStepAdd);
        } else {
            horizontalScrollBar()->triggerAction(QAbstractSlider::SliderSingleStepAdd);
        }
    }

private:
    void layoutItems()
    {
        const KoToolBoxLayout *l = m_toolBox->toolBoxLayout();
        QSize newSize = viewport()->size();
        if (m_orientation == Qt::Vertical) {
            newSize.setHeight(l->heightForWidth(newSize.width()));
        } else {
            newSize.setWidth(l->widthForHeight(newSize.height()));
        }
        m_toolBox->resize(newSize);

        updateScrollButtons();
    }

    void updateScrollButtons()
    {
        m_scrollPrev->hide();
        m_scrollNext->hide();
    }

    KoToolBox *m_toolBox;
    Qt::Orientation m_orientation;
    int m_preferredColumns {2};

    QToolButton *m_scrollPrev;
    QToolButton *m_scrollNext;
};

#endif // KO_TOOLBOX_SCROLL_AREA_H
