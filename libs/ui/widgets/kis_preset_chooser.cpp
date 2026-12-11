/*
 *  SPDX-FileCopyrightText: 2002 Patrick Julien <freak@codepimps.org>
 *  SPDX-FileCopyrightText: 2009 Sven Langkamp <sven.langkamp@gmail.com>
 *  SPDX-FileCopyrightText: 2011 Silvio Heinrich <plassy@web.de>
 *  SPDX-FileCopyrightText: 2011 Srikanth Tiyyagura <srikanth.tulasiram@gmail.com>
 *  SPDX-FileCopyrightText: 2011 José Luis Vergara <pentalis@gmail.com>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "kis_preset_chooser.h"
#include "kis_preset_stroke_preview.h"

#include <QVBoxLayout>
#include <QPainter>
#include <QAbstractItemDelegate>
#include <QStyleOptionViewItem>
#include <QCache>
#include <QHash>
#include <QPointer>
#include <QQueue>
#include <QTimer>
#include <KisResourceModel.h>
#include <QApplication>

#include <utility>

#include <kis_config.h>
#include <klocalizedstring.h>
#include <KisKineticScroller.h>

#include <KoIcon.h>
#include <KisResourceItemChooser.h>
#include <KisResourceItemChooserSync.h>
#include <KisResourceItemListView.h>
#include <KisResourceLocator.h>
#include <KisResourceTypes.h>

#include <brushengine/kis_paintop_settings.h>
#include <brushengine/kis_paintop_preset.h>
#include "kis_config_notifier.h"
#include <kis_icon.h>
#include <KisResourceModelProvider.h>
#include <KisTagFilterResourceProxyModel.h>
#include <KisResourceMetaDataModel.h>

static const QColor presetPreviewPaper(237, 238, 241);

// Brush preset tiles share the same engine output in the grid and Details view.
class KisPresetDelegate : public QAbstractItemDelegate
{
public:
    explicit KisPresetDelegate(KisResourceItemListView *view)
        : QAbstractItemDelegate(view)
        , m_view(view)
        , m_renderer(nullptr)
    {
        connect(view->model(), &QAbstractItemModel::dataChanged, this,
                [this](const QModelIndex &first, const QModelIndex &last, const QVector<int> &roles) {
            if (!roles.isEmpty() && !roles.contains(Qt::UserRole + KisAbstractResourceModel::Thumbnail)
                && !roles.contains(Qt::UserRole + KisAbstractResourceModel::Dirty)) {
                return;
            }
            for (int row = first.row(); row <= last.row(); ++row) {
                const QModelIndex index = first.sibling(row, first.column());
                m_previews.remove(previewKey(index));
                m_previewRetries.remove(previewKey(index));
                if (index == m_activeIndex) m_activeIndex = QPersistentModelIndex();
            }
        });
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &) const override
    {
        return option.decorationSize;
    }

    void setShowText(bool showText) { m_showText = showText; }
    void setUseDirtyPresets(bool value) { m_useDirtyPresets = value; }

    QImage preview(const QModelIndex &index) const
    {
        const QImage *image = m_previews.object(previewKey(index));
        if (!image || image->isNull()) return QImage();
        QImage swatch(image->size(), QImage::Format_RGB32);
        swatch.fill(presetPreviewPaper);
        QPainter painter(&swatch);
        painter.drawImage(QPoint(), *image);
        painter.end();
        return swatch;
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        if (!index.isValid()) return;
        const QRect tile = option.rect.adjusted(1, 1, -1, -1);
        if (tile.isEmpty()) return;

        painter->save();
        painter->setClipRect(option.rect);
        painter->setRenderHint(QPainter::SmoothPixmapTransform);
        if (!(option.state & QStyle::State_Enabled)) painter->setOpacity(0.35);
        painter->fillRect(tile, option.palette.base());

        QRect sampleArea = tile.adjusted(3, 3, -3, -3);
        if (m_showText) {
            sampleArea.setWidth(qMin(tile.width() / 2, sampleArea.height() * 2));
        }
        const QString key = previewKey(index);
        const QImage *stroke = m_previews.object(key);
        if (!stroke) {
            if (m_previewRetries.value(key) > maxPreviewRetries) {
                painter->setPen(option.palette.text().color());
                painter->drawText(sampleArea, Qt::AlignCenter,
                                  option.fontMetrics.elidedText(i18n("Preview delayed"), Qt::ElideRight, sampleArea.width()));
            } else {
                requestPreview(index);
            }
        } else if (!stroke->isNull()) {
            const QSize sampleSize = stroke->size().scaled(sampleArea.size(), Qt::KeepAspectRatio);
            QRect sample(QPoint(), sampleSize);
            sample.moveCenter(sampleArea.center());
            painter->fillRect(sample, presetPreviewPaper);
            painter->drawImage(sample, *stroke);
        } else {
            painter->setPen(option.palette.text().color());
            painter->drawText(sampleArea, Qt::AlignCenter,
                              option.fontMetrics.elidedText(i18n("No preview"), Qt::ElideRight, sampleArea.width()));
        }

        const bool dirty = m_useDirtyPresets && index.data(Qt::UserRole + KisAbstractResourceModel::Dirty).toBool();
        if (m_showText) {
            const QRect textArea = tile.adjusted(sampleArea.right() - tile.left() + 7, 1, -5, -1);
            QString name = index.data(Qt::UserRole + KisAbstractResourceModel::Name).toString().replace('_', ' ');
            if (dirty) name.append(QLatin1Char('*'));
            painter->setPen(option.palette.text().color());
            painter->drawText(textArea, Qt::AlignLeft | Qt::AlignVCenter,
                              option.fontMetrics.elidedText(name, Qt::ElideRight, textArea.width()));
        }
        if (dirty && !m_showText) {
            KisIconUtils::loadIcon("dirty-preset").paint(painter, QRect(tile.topLeft(), QSize(14, 14)));
        }
        if (index.data(Qt::UserRole + KisAbstractResourceModel::BrokenStatus).toBool()) {
            KisIconUtils::loadIcon("broken-preset").paint(painter, QRect(tile.right() - 15, tile.top(), 16, 16));
        }
        if (option.state & QStyle::State_Selected) {
            painter->setPen(QPen(option.palette.highlight(), 2));
            painter->drawRect(tile.adjusted(1, 1, -1, -1));
        }
        painter->restore();
    }

private:
    static QString previewKey(const QModelIndex &index)
    {
        return index.data(Qt::UserRole + KisAbstractResourceModel::Id).toString()
            + QLatin1Char('/') + index.data(Qt::UserRole + KisAbstractResourceModel::MD5).toString();
    }

    void requestPreview(const QModelIndex &index) const
    {
        if (index == m_activeIndex || m_pending.contains(index)) return;
        m_pending.enqueue(index);
        schedulePreview();
    }

    void schedulePreview() const
    {
        if (m_previewInProgress || m_pending.isEmpty()) return;
        m_previewInProgress = true;
        QMetaObject::invokeMethod(&m_renderer, [this] { renderNext(); }, Qt::QueuedConnection);
    }

    void renderNext() const
    {
        if (!m_view->isVisible()) m_pending.clear();
        while (!m_pending.isEmpty()) {
            const QPersistentModelIndex index = m_pending.dequeue();
            if (!index.isValid() || !m_view->visualRect(index).intersects(m_view->viewport()->rect())) continue;
            const QString key = previewKey(index);
            if (m_previews.contains(key)) continue;

            m_activeIndex = index;
            const auto *model = dynamic_cast<const KisAbstractResourceModel *>(index.model());
            const auto preset = model ? model->resourceForIndex(index).dynamicCast<KisPaintOpPreset>() : KisPaintOpPresetSP();
            m_renderer.render(preset, [this, key](std::optional<QImage> stroke) {
                // A preset can change or disappear while the engine is rendering it.
                if (m_activeIndex.isValid() && previewKey(m_activeIndex) == key) {
                    if (stroke.has_value()) {
                        m_previews.insert(key, new QImage(std::move(*stroke)));
                        m_previewRetries.remove(key);
                    } else {
                        const int retries = ++m_previewRetries[key];
                        if (retries <= maxPreviewRetries) {
                            // Do not cache a timeout as "No preview" or run other
                            // tiles against an image whose previous stroke is busy.
                            const QPersistentModelIndex retryIndex = m_activeIndex;
                            QTimer::singleShot(500 * retries, &m_renderer, [this, retryIndex, key] {
                                if (retryIndex.isValid() && previewKey(retryIndex) == key)
                                    m_pending.prepend(retryIndex);
                                m_activeIndex = QPersistentModelIndex();
                                m_previewInProgress = false;
                                schedulePreview();
                            });
                            return;
                        }
                    }
                    m_view->update(m_activeIndex);
                }
                m_activeIndex = QPersistentModelIndex();
                m_previewInProgress = false;
                schedulePreview();
            });
            return;
        }
        m_previewInProgress = false;
    }

    KisResourceItemListView *m_view;
    bool m_showText = false;
    bool m_useDirtyPresets = false;
    static constexpr int maxPreviewRetries = 2;
    mutable QCache<QString, QImage> m_previews {128};
    mutable QHash<QString, int> m_previewRetries;
    mutable QQueue<QPersistentModelIndex> m_pending;
    mutable QPersistentModelIndex m_activeIndex;
    mutable bool m_previewInProgress = false;
    mutable KisPresetStrokePreview m_renderer;
};

KisPresetChooser::KisPresetChooser(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("KisPresetChooser");

    QVBoxLayout * layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_chooser = new KisResourceItemChooser(ResourceType::PaintOpPresets, false, this);
    m_chooser->setRowHeight(50);
    m_delegate = new KisPresetDelegate(m_chooser->itemView());
    m_chooser->setItemDelegate(m_delegate);
    m_chooser->itemView()->setToolTipThumbnailProvider([delegate = QPointer<KisPresetDelegate>(m_delegate)](const QModelIndex &index) {
        return delegate ? delegate->preview(index) : QImage();
    });
    m_chooser->setSynced(true);
    m_chooser->showImportExportBtns(false);
    layout->addWidget(m_chooser);

    connect(m_chooser, SIGNAL(resourceSelected(KoResourceSP )),
            this, SLOT(slotResourceWasSelected(KoResourceSP )));

    connect(m_chooser, SIGNAL(resourceSelected(KoResourceSP )),
            this, SIGNAL(resourceSelected(KoResourceSP )));
    connect(m_chooser, SIGNAL(resourceClicked(KoResourceSP )),
            this, SIGNAL(resourceClicked(KoResourceSP )));

    connect(m_chooser, &KisResourceItemChooser::listViewModeChanged, this, &KisPresetChooser::showHideBrushNames);

    m_mode = ViewMode::THUMBNAIL;

    connect(KisConfigNotifier::instance(), SIGNAL(configChanged()),
            SLOT(notifyConfigChanged()));


    notifyConfigChanged();
}

KisPresetChooser::~KisPresetChooser()
{
}

void KisPresetChooser::setViewMode(KisPresetChooser::ViewMode mode)
{
    m_mode = mode;
    updateViewSettings();
}

void KisPresetChooser::setViewModeToThumbnail()
{
    setViewMode(KisPresetChooser::ViewMode::THUMBNAIL);
}

void KisPresetChooser::setViewModeToDetail()
{
    setViewMode(KisPresetChooser::ViewMode::DETAIL);
}

void KisPresetChooser::notifyConfigChanged()
{
    KisConfig cfg(true);
    m_delegate->setUseDirtyPresets(cfg.useDirtyPresets());
    setIconSize(cfg.presetIconSize());
}

void KisPresetChooser::slotResourceWasSelected(KoResourceSP resource)
{
    m_currentPresetConnections.clear();
    if (!resource) return;

    KisPaintOpPresetSP preset = resource.dynamicCast<KisPaintOpPreset>();
    KIS_SAFE_ASSERT_RECOVER_RETURN(preset);

    m_currentPresetConnections.addUniqueConnection(
        preset->updateProxy(), SIGNAL(sigSettingsChanged()),
        this, SLOT(slotCurrentPresetChanged()));
}

void KisPresetChooser::slotCurrentPresetChanged()
{
    KoResourceSP currentResource = m_chooser->currentResource();
    if (!currentResource) return;

    QModelIndex index = m_chooser->tagFilterModel()->indexForResource(currentResource);
    Q_EMIT m_chooser->tagFilterModel()->dataChanged(index,
                                               index,
                                               {Qt::UserRole + KisAbstractResourceModel::Thumbnail});
}

void KisPresetChooser::updateViewSettings()
{
    switch (m_mode) {
    case ViewMode::THUMBNAIL: {
        m_chooser->setListViewMode(ListViewMode::IconGrid);
        m_delegate->setShowText(false);
        break;
    }
    case ViewMode::DETAIL: {
        m_chooser->setListViewMode(ListViewMode::Detail);
        m_delegate->setShowText(true);
        break;
    }
    }
}

void KisPresetChooser::setCurrentResource(KoResourceSP resource)
{
    m_chooser->setCurrentResource(resource);
}

KoResourceSP KisPresetChooser::currentResource() const
{
    return m_chooser->currentResource();
}

void KisPresetChooser::showTaggingBar(bool show)
{
    m_chooser->showTaggingBar(show);
}

KisResourceItemChooser *KisPresetChooser::itemChooser()
{
    return m_chooser;
}

void KisPresetChooser::setPresetFilter(const QString& paintOpId)
{
    QMap<QString, QVariant> metaDataFilter;
    if (!paintOpId.isEmpty()) { // empty means "all"
        metaDataFilter["paintopid"] = paintOpId;
    }
    m_chooser->tagFilterModel()->setMetaDataFilter(metaDataFilter);
    updateViewSettings();
}

void KisPresetChooser::setIconSize(int newSize)
{
    KisResourceItemChooserSync* chooserSync = KisResourceItemChooserSync::instance();
    chooserSync->setBaseLength(newSize);
}

int KisPresetChooser::iconSize()
{
    KisResourceItemChooserSync* chooserSync = KisResourceItemChooserSync::instance();
    return chooserSync->baseLength();
}

void KisPresetChooser::saveIconSize()
{
    // save icon size
    if (KisConfig(true).presetIconSize() != iconSize()) {
        KisConfig(false).setPresetIconSize(iconSize());
    }
}

void KisPresetChooser::showHideBrushNames(ListViewMode newViewMode)
{
    switch (newViewMode) {
    case ListViewMode::Detail: {
        m_delegate->setShowText(true);
        break;
    }
    default: {
        m_delegate->setShowText(false);
    }
    }
}
