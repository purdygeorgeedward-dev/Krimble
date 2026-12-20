/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <QAbstractItemModel>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScreen>
#include <QScroller>
#include <QUrl>
#include <QVBoxLayout>
#include <klocalizedstring.h>

namespace KrimbleOpenRecent
{
struct Choice
{
    enum Type { Cancel, Browse, Recent };
    Type type = Cancel;
    QString path;
};

// A compact app-owned Open dialog keeps Android's storage picker intact.
inline Choice choose(QWidget *parent, const QAbstractItemModel &history)
{
    QDialog dialog(parent);
    dialog.setObjectName(QStringLiteral("krimbleOpenRecent"));
    dialog.setWindowTitle(i18n("Open"));
    auto *root = new QVBoxLayout(&dialog);
    root->addWidget(new QLabel(i18n("Recent Files"), &dialog));
    auto *list = new QListWidget(&dialog);
    list->setObjectName(QStringLiteral("krimbleOpenRecentList"));
    list->setAccessibleName(i18n("Recent Files"));
    list->setSelectionMode(QAbstractItemView::SingleSelection);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    for (int row = 0; row < history.rowCount(); ++row) {
        const QModelIndex entry = history.index(row, 0);
        const QUrl url = entry.data(Qt::UserRole + 1).toUrl();
        QString path = entry.data(Qt::ToolTipRole).toString();
        if (url.scheme() == QStringLiteral("content")) path = url.toString(QUrl::FullyEncoded);
        if (path.isEmpty() && url.isLocalFile()) path = url.toLocalFile();
        if (path.isEmpty()) continue;
        QString name = entry.data(Qt::DisplayRole).toString();
        if (name.isEmpty()) name = QFileInfo(path).fileName();
        if (name.isEmpty()) name = i18n("Untitled");
        auto *item = new QListWidgetItem(name, list);
        item->setData(Qt::UserRole, path);
        item->setToolTip(path);
        item->setSizeHint(QSize(0, qMax(36, list->fontMetrics().height() * 2)));
    }

    if (!list->count()) return {Choice::Browse, QString()};
    root->addWidget(list, 1);
    QScroller::grabGesture(list->viewport(), QScroller::TouchGesture);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Open | QDialogButtonBox::Cancel, &dialog);
    auto *open = buttons->button(QDialogButtonBox::Open);
    auto *browse = buttons->addButton(i18n("Browse…"), QDialogButtonBox::ActionRole);
    browse->setObjectName(QStringLiteral("krimbleOpenBrowse"));
    browse->setToolTip(i18n("Open the Android file picker."));
    open->setEnabled(false);
    root->addWidget(buttons);
    QObject::connect(list, &QListWidget::currentItemChanged, &dialog, [open, browse](QListWidgetItem *item) {
        open->setEnabled(item != nullptr);
        if (item) open->setDefault(true);
        else browse->setDefault(true);
    });
    QObject::connect(list, &QListWidget::itemActivated, &dialog, [&dialog, list](QListWidgetItem *item) {
        if (!item) return;
        list->setCurrentItem(item);
        dialog.accept();
    });
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    constexpr int browseResult = QDialog::Accepted + 1;
    QObject::connect(browse, &QPushButton::clicked, &dialog, [&dialog]() { dialog.done(browseResult); });
    browse->setDefault(true);
    browse->setFocus();

    if (const QScreen *screen = dialog.screen()) {
        const QSize available = screen->availableGeometry().size();
        dialog.resize(qMin(480, available.width() * 9 / 10), qMin(440, available.height() * 4 / 5));
    }
    const int result = dialog.exec();
    if (result == browseResult) return {Choice::Browse, QString()};
    if (result == QDialog::Accepted && list->currentItem()) {
        return {Choice::Recent, list->currentItem()->data(Qt::UserRole).toString()};
    }
    return {};
}
}
