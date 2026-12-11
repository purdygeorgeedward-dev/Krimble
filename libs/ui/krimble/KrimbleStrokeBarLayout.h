/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <QBoxLayout>
#include <QEvent>
#include <QWidget>

namespace Krimble
{
inline void fitStrokeBar(QWidget *bar, const QWidget *view)
{
    auto *row = static_cast<QBoxLayout *>(bar->layout());
    const QMargins margins = row->contentsMargins();
    int width = margins.left() + margins.right();
    for (int i = 0; i < row->count(); ++i) {
        width += qMax(row->itemAt(i)->sizeHint().width(), row->itemAt(i)->minimumSize().width());
        if (i) width += row->spacing();
    }
    row->setDirection(width <= view->width()
        ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    row->activate();
    // A non-window child should use the button layout's actual preferred size,
    // not QWidget::adjustSize's screen-derived fallback.
    bar->resize(row->sizeHint());
    bar->move(qMax(0, (view->width() - bar->width()) / 2),
              qMax(0, view->height() - bar->height() - 36));
}

class StrokeBar : public QWidget
{
public:
    explicit StrokeBar(QWidget *view) : QWidget(view)
    {
        view->installEventFilter(this);
    }

protected:
    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (object == parentWidget() && event->type() == QEvent::Resize && isVisible() && layout()) {
            fitStrokeBar(this, parentWidget());
        }
        return QWidget::eventFilter(object, event);
    }
};
}
