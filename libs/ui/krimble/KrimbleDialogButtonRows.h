/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QVector>

namespace KrimbleDialogButtonRows
{
// Return true for button strips we handled (even if no reflow was necessary).
// Mixed editor/control rows still use the original dialog fitting rules.
inline bool fit(QHBoxLayout *row, int availableWidth)
{
    int buttons = 0;
    for (int i = 0; i < row->count(); ++i) {
        QLayoutItem *item = row->itemAt(i);
        if (qobject_cast<QAbstractButton *>(item->widget())) {
            ++buttons;
        } else if (!item->spacerItem() && !qobject_cast<QLabel *>(item->widget())) {
            return false;
        }
    }
    if (buttons < 2) return false;
    if (row->minimumSize().width() <= availableWidth) return true;

    struct Entry { QLayoutItem *item; int stretch; };
    QVector<QVector<Entry>> groups(1);
    while (row->count() > 0) {
        const int stretch = row->stretch(0);
        QLayoutItem *item = row->takeAt(0);
        if (auto *spacer = item->spacerItem()) {
            if (!groups.last().isEmpty() && (stretch > 0 || (spacer->expandingDirections() & Qt::Horizontal))) {
                groups.append(QVector<Entry>());
            }
            delete item;
        } else {
            groups.last().append({item, stretch});
        }
    }

    const auto margins = row->contentsMargins();
    const int limit = qMax(0, availableWidth - margins.left() - margins.right());
    const int gap = qBound(0, row->spacing(), 6);
    auto *wrapped = new QVBoxLayout();
    wrapped->setContentsMargins(0, 0, 0, 0);
    wrapped->setSpacing(qMax(3, gap));
    // Don't let another fitting pass undo the intentional compact rows.
    wrapped->setProperty("krimbleKeepRows", true);
    QHBoxLayout *line = nullptr;
    int lineWidth = 0;
    auto startLine = [&] {
        if (line) line->addStretch(1);
        line = new QHBoxLayout();
        line->setContentsMargins(0, 0, 0, 0);
        line->setSpacing(gap);
        wrapped->addLayout(line);
        lineWidth = 0;
    };

    for (const auto &group : groups) {
        if (group.isEmpty()) continue;
        int groupWidth = 0;
        for (const auto &entry : group) {
            const int width = entry.item->minimumSize().width();
            groupWidth += width + (groupWidth && width ? gap : 0);
        }
        // Prefer keeping semantic groups together (e.g. Cancel and OK to the
        // right of a footer spacer) when the whole group fits on its own row.
        if (!line || (lineWidth && groupWidth <= limit && lineWidth + gap + groupWidth > limit)) {
            startLine();
        }
        for (const auto &entry : group) {
            const int width = entry.item->minimumSize().width();
            if (lineWidth && width && lineWidth + gap + width > limit) startLine();
            if (lineWidth && width) lineWidth += gap;
            lineWidth += width;
            line->addItem(entry.item);
            line->setStretch(line->count() - 1, entry.stretch);
        }
    }
    if (line) line->addStretch(1);
    row->addLayout(wrapped);
    return true;
}
}
