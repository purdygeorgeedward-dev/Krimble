/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <QAbstractItemModel>
#include <QDialog>
#include <QDialogButtonBox>
#include <QItemSelectionModel>
#include <QLabel>
#include <QListView>
#include <QPushButton>
#include <QScreen>
#include <QScroller>
#include <QSortFilterProxyModel>
#include <QUrl>
#include <QVBoxLayout>
#include <klocalizedstring.h>

namespace KrimbleOpenRecent
{
struct Choice
{
    enum Type { Cancel, Recent };
    Type type = Cancel;
    QString path;
};

inline QString pathFor(const QModelIndex &entry)
{
    const QUrl url = entry.data(Qt::UserRole + 1).toUrl();
    if (url.scheme() == QStringLiteral("content")) return url.toString(QUrl::FullyEncoded);
    if (url.isLocalFile()) return url.toLocalFile();
    return entry.data(Qt::ToolTipRole).toString();
}

class GalleryModel final : public QSortFilterProxyModel
{
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override
    {
        return !pathFor(sourceModel()->index(row, 0, parent)).isEmpty();
    }
};

// A live view of the history model picks up its asynchronously loaded thumbnails.
inline Choice choose(QWidget *parent, QAbstractItemModel &history)
{
    QDialog dialog(parent);
    dialog.setObjectName(QStringLiteral("krimbleOpenRecent"));
    dialog.setWindowTitle(i18n("Recent Files"));
    auto *root = new QVBoxLayout(&dialog);
    auto *list = new QListView(&dialog);
    list->setObjectName(QStringLiteral("krimbleOpenRecentList"));
    list->setAccessibleName(i18n("Recent Files"));
    list->setViewMode(QListView::IconMode);
    list->setResizeMode(QListView::Adjust);
    list->setMovement(QListView::Static);
    list->setWrapping(true);
    list->setWordWrap(true);
    list->setIconSize(QSize(88, 72));
    list->setGridSize(QSize(108, 110));
    list->setSelectionMode(QAbstractItemView::SingleSelection);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    auto *model = new GalleryModel(list);
    model->setSourceModel(&history);
    list->setModel(model);
    if (!model->rowCount()) {
        root->addWidget(new QLabel(i18n("No recent files."), &dialog));
        list->hide();
    } else {
        root->addWidget(list, 1);
        QScroller::grabGesture(list->viewport(), QScroller::TouchGesture);
    }

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Open | QDialogButtonBox::Cancel, &dialog);
    auto *open = buttons->button(QDialogButtonBox::Open);
    open->setEnabled(false);
    root->addWidget(buttons);
    QObject::connect(list->selectionModel(), &QItemSelectionModel::currentChanged,
                     &dialog, [open](const QModelIndex &entry) { open->setEnabled(!pathFor(entry).isEmpty()); });
    QObject::connect(list, &QListView::activated, &dialog, [&dialog, list](const QModelIndex &entry) {
        if (pathFor(entry).isEmpty()) return;
        list->setCurrentIndex(entry);
        dialog.accept();
    });
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (const QScreen *screen = dialog.screen()) {
        const QSize available = screen->availableGeometry().size();
        dialog.resize(qMin(480, available.width() * 9 / 10), qMin(440, available.height() * 4 / 5));
    }
    if (dialog.exec() == QDialog::Accepted) {
        const QString path = pathFor(list->currentIndex());
        if (!path.isEmpty()) return {Choice::Recent, path};
    }
    return {};
}
}
