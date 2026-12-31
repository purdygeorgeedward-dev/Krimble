/*
 *  LayerBox.cc - part of Krita aka Krayon aka KimageShop
 *
 *  SPDX-FileCopyrightText: 2002 Patrick Julien <freak@codepimps.org>
 *  SPDX-FileCopyrightText: 2006 Gábor Lehel <illissius@gmail.com>
 *  SPDX-FileCopyrightText: 2007 Thomas Zander <zander@kde.org>
 *  SPDX-FileCopyrightText: 2007 Boudewijn Rempt <boud@valdyas.org>
 *  SPDX-FileCopyrightText: 2011 José Luis Vergara <pentalis@gmail.com>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <QLabel>
#include <QHBoxLayout>
#include <QEvent>
#include <QGridLayout>
#include "LayerBox.h"
#include <QDockWidget>

#include <QApplication>
#include <QToolButton>
#include <QLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QToolTip>
#include <QWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QWheelEvent>
#include <QPointer>
#include <QTimer>
#include <QFrame>
#include <QScrollArea>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QPixmap>
#include <QBitmap>
#include <QList>
#include <QMenu>
#include <QWidgetAction>
#include <QColorDialog>
#include <KSharedConfig>
#include <KConfigGroup>
#include <QProxyStyle>
#include <QStyleFactory>

#include <kis_debug.h>
#include <klocalizedstring.h>

#include <kis_icon.h>
#include <KoColorSpace.h>
#include <KoColorSpaceConstants.h>
#include <KoCompositeOp.h>
#include <QtMath>
#include <QPainterPath>
#include <KoCompositeOpRegistry.h>
#include <KisDocument.h>
#include <kis_time_span.h>

#include <kis_types.h>
#include <kis_image.h>
#include <kis_paint_device.h>
#include <kis_layer.h>
#include <kis_group_layer.h>
#include <kis_mask.h>
#include <kis_node.h>
#include <kis_base_node.h>
#include <kis_composite_ops_model.h>
#include <kis_keyframe_channel.h>
#include <kis_image_animation_interface.h>
#include <KoProperties.h>

#include <kis_action.h>
#include "kis_action_manager.h"
#include "widgets/kis_cmb_composite.h"
#include "kis_slider_spin_box.h"
#include "KisViewManager.h"
#include "kis_node_manager.h"
#include "kis_node_model.h"
#include <kis_clipboard.h>

#include "canvas/kis_canvas2.h"
#include "kis_dummies_facade_base.h"
#include "kis_shape_controller.h"
#include "kis_selection_mask.h"
#include "kis_config.h"
#include "KisView.h"
#include "krita_utils.h"
#include "kis_color_label_selector_widget.h"
#include "kis_signals_blocker.h"
#include "kis_color_filter_combo.h"
#include "kis_node_filter_proxy_model.h"
#include <KisSpinBoxI18nHelper.h>

#include "kis_selection.h"
#include "kis_processing_applicator.h"
#include "commands/kis_set_global_selection_command.h"
#include "KisSelectionActionsAdapter.h"
#include "KisIdleTasksManager.h"

#include "kis_layer_utils.h"

#include "ui_WdgLayerBox.h"
#include "NodeView.h"
#include "SyncButtonAndAction.h"
#include "KisMenuStyleDontCloseOnAlt.h"

#ifdef Q_OS_ANDROID
// Keep the approved panel inset outside the horizontally clipped layer content.
// QScrollArea may scroll to a focused child even with both scrollbars hidden;
// putting the margin inside that widget lets it disappear at the viewport edge.
class KrimbleLayersClipArea : public QScrollArea
{
public:
    explicit KrimbleLayersClipArea(QWidget *parent) : QScrollArea(parent)
    {
        setViewportMargins(6, 6, 6, 6);
    }
};
#endif

class LayerBoxStyle : public QProxyStyle
{
public:
    LayerBoxStyle(QStyle *baseStyle = 0) : QProxyStyle(baseStyle) {}

    void drawPrimitive(PrimitiveElement element,
                       const QStyleOption *option,
                       QPainter *painter,
                       const QWidget *widget) const override
    {
        if (element == QStyle::PE_IndicatorItemViewItemDrop)
        {
            QColor color(widget->palette().color(QPalette::Highlight).lighter());

            if (option->rect.height() == 0) {
                QBrush brush(color);

                QRect r(option->rect);
                r.setTop(r.top() - 2);
                r.setBottom(r.bottom() + 2);

                painter->fillRect(r, brush);
            } else {
                color.setAlpha(200);
                QBrush brush(color);
                painter->fillRect(option->rect, brush);
            }
        }
        else
        {
            QProxyStyle::drawPrimitive(element, option, painter, widget);
        }
    }
};

inline void LayerBox::connectActionToButton(KisViewManager* viewManager, QAbstractButton *button, const QString &id)
{
    if (!viewManager || !button) return;

    KisAction *action = viewManager->actionManager()->actionByName(id);

    if (!action) return;

    connect(button, SIGNAL(clicked()), action, SLOT(trigger()));
    connect(action, SIGNAL(sigEnableSlaves(bool)), button, SLOT(setEnabled(bool)));
    connect(viewManager->mainWindowAsQWidget(), SIGNAL(themeChanged()), this, SLOT(slotUpdateIcons()));
}

inline void LayerBox::addActionToMenu(QMenu *menu, const QString &id)
{
    if (m_canvas) {
        menu->addAction(m_canvas->viewManager()->actionManager()->actionByName(id));
    }
}

qint32 LayerBox::convertOpacityToInt(qreal opacity)
{
    /**
     * Scales opacity from the range 0...100
     * to the integer range 0...255
     */

    return qMin(255, int(opacity * 2.55 + 0.5));
}

#ifdef Q_OS_ANDROID
class KrimbleLongPressOpen : public QObject
{
public:
    // explicit KrimbleLongPressOpen(QComboBox *combo, int delayMs = 500) : QObject(combo), m_combo(combo)
    explicit KrimbleLongPressOpen(QComboBox *combo, int delayMs = 400) : QObject(combo), m_combo(combo)   // Krimble 2026-11-23: 400 ms (George: "Set it to 400ms.")
    {
        combo->installEventFilter(this);
        m_timer.setSingleShot(true);
        m_timer.setInterval(delayMs);
        QObject::connect(&m_timer, &QTimer::timeout, this, [this]() { if (m_combo && m_combo->isEnabled()) m_combo->showPopup(); });
    }
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched != m_combo) return false;
        switch (event->type()) {
        case QEvent::MouseButtonPress:
            if (static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) m_timer.start();
            return true;
        case QEvent::MouseButtonRelease:
        case QEvent::MouseButtonDblClick:
            m_timer.stop();
            return true;
        case QEvent::Wheel:
            return true;
        default:
            return false;
        }
    }
private:
    QPointer<QComboBox> m_combo;
    QTimer m_timer;
};


class KrimbleLayerButtonsFilter : public QObject
{
public:
    KrimbleLayerButtonsFilter(QWidget *box, QGridLayout *grid, const QList<QToolButton*> &buttons)
        : QObject(box), m_box(box), m_grid(grid), m_buttons(buttons)
    {
        box->installEventFilter(this);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        Q_UNUSED(watched);
        if (event->type() == QEvent::Resize) relayout();
        return false;
    }

private:
    // George: "If all else fails make the buttons smaller." One row of normal buttons (icons 18 px) if they fit; else one row of smaller ones (14 px) if those fit;
    // else two rows of three, normal size.
    bool fits(int iconSize)
    {
        int needed = 16;
        Q_FOREACH (QToolButton *button, m_buttons) {
            button->setIconSize(QSize(iconSize, iconSize));
            needed += button->sizeHint().width() + 2;
        }
        return m_box->width() >= needed;
    }

    void relayout()
    {
        int state = 0;   // 0: two rows, 18 px icons; 1: one row, 18 px; 2: one row, 14 px
        if (fits(18)) state = 1;
        else if (fits(14)) state = 2;
        const int iconSize = (state == 2) ? 14 : 18;
        Q_FOREACH (QToolButton *button, m_buttons) button->setIconSize(QSize(iconSize, iconSize));
        if (state == m_state) return;
        m_state = state;
        const bool oneRow = (state != 0);
        Q_FOREACH (QToolButton *button, m_buttons) m_grid->removeWidget(button);
        for (int i = 0; i < m_buttons.size(); ++i) {
            m_grid->addWidget(m_buttons.at(i), oneRow ? 0 : i / 3, oneRow ? i : i % 3);
        }
    }

    QWidget *m_box;
    QGridLayout *m_grid;
    QList<QToolButton*> m_buttons;
    int m_state {0};
};
#endif

LayerBox::LayerBox()
    : QDockWidget(i18n("Layers"))
    , m_canvas(0)
    , m_wdgLayerBox(new Ui_WdgLayerBox)
    , m_colorLabelCompressor(500, KisSignalCompressor::FIRST_INACTIVE)
    , m_thumbnailSizeCompressor(100, KisSignalCompressor::FIRST_INACTIVE)
    , m_treeIndentationCompressor(100, KisSignalCompressor::FIRST_INACTIVE)
    , m_infoTextOpacityCompressor(100, KisSignalCompressor::FIRST_INACTIVE)
    , m_nodeOpacityCompressor(200, KisSignalCompressor::FIRST_INACTIVE)
{
    KisConfig cfg(false);

    QWidget* mainWidget = new QWidget(this);
#ifdef Q_OS_ANDROID
    // Krimble 2026-12-18 1:11-1:12 PM MST (George: "The pieces of the layers menu should never overlap." "There should be a
    // rendered minimum area of the app that slides off together to the right. They shouldn't reassemble in clusters as the panel
    // is resized." "I okay it all."): the panel's contents keep one fixed minimum layout at full size. A panel narrower than
    // that shows the left part of it; the rest runs off the right edge as one piece instead of squeezing or overlapping.
    // (krimbleRemoveMinimumWidths in KrimbleMenus.inc sets the dock content's minimum width to 1; that is now this frame,
    // so the layout inside keeps its own minimum.)
    // setWidget(mainWidget);
    {
        QScrollArea *krimbleLayersArea = new KrimbleLayersClipArea(this);
        krimbleLayersArea->setObjectName(QStringLiteral("krimbleLayersArea"));
        krimbleLayersArea->setFrameShape(QFrame::NoFrame);
        krimbleLayersArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        krimbleLayersArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        krimbleLayersArea->setWidgetResizable(true);   // wider than the minimum: the contents grow with the panel, as before
        krimbleLayersArea->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        krimbleLayersArea->setFocusPolicy(Qt::NoFocus);
        krimbleLayersArea->setWidget(mainWidget);
        setWidget(krimbleLayersArea);
    }
#else
    setWidget(mainWidget);
#endif

    m_wdgLayerBox->setupUi(mainWidget);

    QStyle *newStyle = QStyleFactory::create(m_wdgLayerBox->listLayers->style()->objectName());
    // proxy style steals the ownership of the style and deletes it later
    LayerBoxStyle *proxyStyle = new LayerBoxStyle(newStyle);

    proxyStyle->setParent(m_wdgLayerBox->listLayers);
    m_wdgLayerBox->listLayers->setStyle(proxyStyle);

    connect(m_wdgLayerBox->listLayers,
            SIGNAL(contextMenuRequested(QPoint,QModelIndex)),
            this, SLOT(slotContextMenuRequested(QPoint,QModelIndex)));
    connect(m_wdgLayerBox->listLayers,
            SIGNAL(collapsed(QModelIndex)), SLOT(slotCollapsed(QModelIndex)));
    connect(m_wdgLayerBox->listLayers,
            SIGNAL(expanded(QModelIndex)), SLOT(slotExpanded(QModelIndex)));
    connect(m_wdgLayerBox->listLayers,
            SIGNAL(selectionChanged(QModelIndexList)), SLOT(selectionChanged(QModelIndexList)));

    slotUpdateIcons();

    m_wdgLayerBox->bnAdd->setIconSize(QSize(22, 22));
    m_wdgLayerBox->bnDelete->setIconSize(QSize(22, 22));
    m_wdgLayerBox->bnRaise->setIconSize(QSize(22, 22));
    m_wdgLayerBox->bnLower->setIconSize(QSize(22, 22));
    m_wdgLayerBox->bnProperties->setIconSize(QSize(22, 22));
    m_wdgLayerBox->bnDuplicate->setIconSize(QSize(22, 22));

#ifdef Q_OS_ANDROID
    {
        QToolButton *layerButtons[] = {
            m_wdgLayerBox->bnAdd, m_wdgLayerBox->bnDuplicate, m_wdgLayerBox->bnLower,
            m_wdgLayerBox->bnRaise, m_wdgLayerBox->bnProperties, m_wdgLayerBox->bnDelete
        };
        for (QToolButton *button : layerButtons) {
            button->setIconSize(QSize(18, 18));
        }
        if (QHBoxLayout *buttonRow = findChild<QHBoxLayout*>(QStringLiteral("hbox1"))) {
            QGridLayout *buttonGrid = new QGridLayout;
            buttonGrid->setContentsMargins(0, 0, 0, 0);
            buttonGrid->setSpacing(2);
            for (int i = 0; i < 6; ++i) {
                buttonRow->removeWidget(layerButtons[i]);
                layerButtons[i]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
                layerButtons[i]->setMinimumHeight(34);
                // buttonGrid->addWidget(layerButtons[i], i / 3, i % 3);
                // Krimble 2026-12-18 (George: "They shouldn't reassemble in clusters as the panel is resized."): one row, normal size,
                // at every panel width; a narrow panel lets the row run off the right edge with the rest of the panel.
                buttonGrid->addWidget(layerButtons[i], 0, i);
            }
            buttonRow->insertLayout(0, buttonGrid, 1);
            // The resize filter that switched between one row, smaller icons and two rows of three is off (same message).
            // QList<QToolButton*> buttonList;
            // for (int i = 0; i < 6; ++i) buttonList.append(layerButtons[i]);
            // new KrimbleLayerButtonsFilter(this, buttonGrid, buttonList);
        }
    }
#endif

    m_wdgLayerBox->bnLower->setEnabled(false);
    m_wdgLayerBox->bnRaise->setEnabled(false);

    QLineEdit *krimbleSearch = new QLineEdit(mainWidget);
    krimbleSearch->setPlaceholderText(i18n("Search layers"));
    krimbleSearch->setClearButtonEnabled(true);
    krimbleSearch->setMinimumHeight(34);
    krimbleSearch->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    {
        QVBoxLayout *panel = m_wdgLayerBox->verticalLayout;
        QComboBox *blend = m_wdgLayerBox->cmbComposite;
        QWidget *opacityBar = m_wdgLayerBox->doubleOpacity;
        panel->removeItem(m_wdgLayerBox->hbox2);
        panel->removeItem(m_wdgLayerBox->opacityLayout);
        m_wdgLayerBox->hbox2->removeWidget(blend);
        m_wdgLayerBox->hbox2->removeWidget(m_wdgLayerBox->bnLayerFilters);
        m_wdgLayerBox->opacityLayout->removeWidget(m_wdgLayerBox->opacityLabel);
        m_wdgLayerBox->opacityLayout->removeWidget(opacityBar);
        m_wdgLayerBox->opacityLayout->removeWidget(m_wdgLayerBox->configureLayerDockerToolbar);
        delete m_wdgLayerBox->hbox2;
        m_wdgLayerBox->hbox2 = nullptr;
        delete m_wdgLayerBox->opacityLayout;
        m_wdgLayerBox->opacityLayout = nullptr;
        m_wdgLayerBox->opacityLabel->hide();   // the bar says "Opacity: n%" itself
        QGridLayout *header = new QGridLayout;
        header->setContentsMargins(0, 0, 0, 0);
        header->setHorizontalSpacing(6);
        header->setVerticalSpacing(6);
        blend->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        blend->setMinimumHeight(34);
        blend->setMaximumWidth(QWIDGETSIZE_MAX);
        opacityBar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        opacityBar->setMinimumHeight(34);
#ifdef Q_OS_ANDROID
        new KrimbleLongPressOpen(blend);
#endif
        {
            QHBoxLayout *topRow = new QHBoxLayout;
            topRow->setContentsMargins(0, 0, 0, 0);
            topRow->setSpacing(6);
            krimbleSearch->hide();
            topRow->addStretch(1);
            // Krimble 2026-12-18 1:21 PM MST (George: "I had also asked for smaller icons on the top buttons and text labels." "Yes"):
            // the .101 review build's top-row buttons, brought into master: 14 px icons with a short label under each.
            const auto krimbleLabelButton = [](QToolButton *button, const QString &label) {
                button->setText(label);
                button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
                // button->setIconSize(QSize(14, 14));
                // 1:26 PM MST (George: "Those icons are too small. The previous icons were only a little too big."): 22 px, between 14 and the old 26
                button->setIconSize(QSize(22, 22));
                QFont labelFont = button->font();
                labelFont.setPixelSize(12);
                button->setFont(labelFont);
                button->setStyleSheet(QStringLiteral("QToolButton { padding: 0px 2px; border: none; }"));
                button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
                button->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
                // button->setMinimumWidth(30);
                button->setMinimumWidth(0);   // clears the form's 32 on the filter button, so it too keeps its full labelled size
                // button->setFixedHeight(qMax(32, button->fontMetrics().height() + 18));
                button->setFixedHeight(qMax(32, button->iconSize().height() + button->fontMetrics().height() + 6));
                // No set minimum width: with the Fixed policy the layout keeps each button at its full size, so a label is never
                // cut ("Buttons don't resize."; a minimum of 30 let a narrow panel cut "Reset" to "R...t").
            };
            blend->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
            blend->setFixedWidth(110);
            // Krimble 2026-11-23: a bold "Type:" label left of the blend drop-down, about 15% bigger than its text
            // (George: "Please put the word "Type:" next to the layer type selector", "too small and should be bold", "Better. Push it.")
            {
                QLabel *krimbleTypeLabel = new QLabel(i18n("Type:"));
                QFont krimbleTypeFont = blend->font();
                krimbleTypeFont.setBold(true);
                // if (krimbleTypeFont.pointSizeF() > 0) krimbleTypeFont.setPointSizeF(krimbleTypeFont.pointSizeF() * 1.15);
                if (krimbleTypeFont.pointSizeF() > 0) krimbleTypeFont.setPointSizeF(krimbleTypeFont.pointSizeF() * 1.10);   // "a little too big": 10% (was 15%)
                // else if (krimbleTypeFont.pixelSize() > 0) krimbleTypeFont.setPixelSize(qRound(krimbleTypeFont.pixelSize() * 1.15));
                else if (krimbleTypeFont.pixelSize() > 0) krimbleTypeFont.setPixelSize(qRound(krimbleTypeFont.pixelSize() * 1.10));
                krimbleTypeLabel->setFont(krimbleTypeFont);
                krimbleTypeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
                // Krimble 2026-11-28 (George: "Layers panel needs a reset button for opacity to go back to 100% and
                // mode to go normal on the selected layer(s)." "To the left of Type:")
                {
                    // Krimble 2026-11-28 (George: "Also a select all for layers?" "How about bigger icons with well defined
                    // bevels?" "One tap of all selects all layers, second tap deselects all layers."): ALL, left of reset.
                    // One layer always stays active, so the second tap leaves only the active layer selected.
                    QToolButton *krimbleSelectAll = new QToolButton(mainWidget);
                    krimbleSelectAll->setIcon(KisIconUtils::loadIcon("select-all"));
                    krimbleSelectAll->setToolTip(i18n("Select all layers (tap again to deselect)"));
                    // krimbleSelectAll->setIconSize(QSize(26, 26));
                    krimbleLabelButton(krimbleSelectAll, i18nc("Layers select-all button", "All"));
                    krimbleSelectAll->setAutoRaise(true);   // 2026-11-29 (George: "Those new icon buttons are still ugly. Take off the outlines.")
                    // krimbleSelectAll->setFixedSize(34, 34);
                    connect(krimbleSelectAll, &QToolButton::clicked, this, [this]() {
                        if (!m_canvas || !m_nodeManager || !m_image) return;
                        const KisNodeList all = KisLayerUtils::findNodesWithProps(m_image->root(), KoProperties(), true);
                        if (all.isEmpty()) return;
                        KisNodeSP active = m_nodeManager->activeNode();
                        if (KritaUtils::compareListsUnordered(all, m_nodeManager->selectedNodes())) {
                            if (active) m_nodeManager->slotImageRequestNodeReselection(active, KisNodeList() << active);
                        } else {
                            m_nodeManager->slotImageRequestNodeReselection(active && all.contains(active) ? active : all.last(), all);
                        }
                    });
                    topRow->addWidget(krimbleSelectAll);
                    QToolButton *krimbleResetBlend = new QToolButton(mainWidget);
                    // krimbleResetBlend->setIcon(KisIconUtils::loadIcon("view-refresh"));
                    // 2026-11-29 (George: "Make the reset button better. It's too insubstantial." "Counter-clockwise." "Make it two
                    // pieces like the previous version." "Position it like the other one." "I guess that will work."): drawn in code
                    {
                        const QColor c = palette().color(QPalette::ButtonText);
                        QIcon resetIcon;
                        for (int sz : {26, 52, 78}) {
                            QPixmap pm(sz, sz);
                            pm.fill(Qt::transparent);
                            QPainter pt(&pm);
                            pt.setRenderHint(QPainter::Antialiasing, true);
                            const qreal u = sz / 26.0;
                            const QPointF ctr(13 * u, 13 * u);
                            const qreal R = 8.2 * u;
                            for (int k = 0; k < 2; ++k) {
                                const qreal start = -20 + 180 * k, span = 125;
                                pt.setPen(QPen(c, 3.0 * u, Qt::SolidLine, Qt::FlatCap));
                                pt.setBrush(Qt::NoBrush);
                                pt.drawArc(QRectF(ctr.x() - R, ctr.y() - R, 2 * R, 2 * R), int(start * 16), int(span * 16));
                                const qreal e = qDegreesToRadians(start + span);
                                const QPointF tip(ctr.x() + R * qCos(e), ctr.y() - R * qSin(e));
                                const QPointF t(-qSin(e), -qCos(e)), n(qCos(e), -qSin(e));
                                QPainterPath head;
                                head.moveTo(tip + t * 4.6 * u);
                                head.lineTo(tip + n * 3.6 * u);
                                head.lineTo(tip - n * 3.6 * u);
                                head.closeSubpath();
                                pt.setPen(Qt::NoPen);
                                pt.setBrush(c);
                                pt.drawPath(head);
                            }
                            pt.end();
                            resetIcon.addPixmap(pm);
                        }
                        krimbleResetBlend->setIcon(resetIcon);
                    }
                    krimbleResetBlend->setToolTip(i18n("Reset selected layer(s) to 100% opacity and Normal"));
                    // krimbleResetBlend->setIconSize(QSize(26, 26));
                    krimbleLabelButton(krimbleResetBlend, i18nc("Layers reset button", "Reset"));
                    krimbleResetBlend->setAutoRaise(true);   // 2026-11-29 (George: "Those new icon buttons are still ugly. Take off the outlines.")
                    // krimbleResetBlend->setFixedSize(34, 34);
                    connect(krimbleResetBlend, &QToolButton::clicked, this, [this]() {
                        if (!m_canvas || !m_nodeManager) return;
                        KisNodeList nodes = m_nodeManager->selectedNodes();
                        if (nodes.isEmpty() && m_activeNode) nodes << m_activeNode;
                        for (KisNodeSP node : nodes) {
                            if (!node || !node->isEditable(false)) continue;
                            m_nodeManager->setNodeOpacity(node, OPACITY_OPAQUE_U8);
                            if (node->colorSpace()) {
                                if (const KoCompositeOp *normal = node->colorSpace()->compositeOp(COMPOSITE_OVER)) {
                                    m_nodeManager->setNodeCompositeOp(node, normal);
                                }
                            }
                        }
                    });
                    topRow->addWidget(krimbleResetBlend);
                }
                topRow->addWidget(krimbleTypeLabel);
            }
            topRow->addWidget(blend);
            krimbleLabelButton(m_wdgLayerBox->bnLayerFilters, i18nc("Layers filter button", "Filter"));
            topRow->addWidget(m_wdgLayerBox->bnLayerFilters);
            header->addLayout(topRow, 0, 0, 1, 2);
        }
        header->addWidget(opacityBar, 1, 0, 1, 2);
        m_wdgLayerBox->hbox1->insertWidget(m_wdgLayerBox->hbox1->count() - 1,
                                           m_wdgLayerBox->configureLayerDockerToolbar);
        header->setColumnStretch(0, 1);
        // m_wdgLayerBox->bnLayerFilters->setFixedSize(34, 34);   // 2026-12-18: sized by its label (above)
        m_wdgLayerBox->configureLayerDockerToolbar->setFixedSize(34, 34);
        {
            QWidget *krimbleHeaderHolder = new QWidget(mainWidget);
            krimbleHeaderHolder->setObjectName(QStringLiteral("krimbleLayersHeader"));
            krimbleHeaderHolder->setLayout(header);
            krimbleHeaderHolder->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
            panel->insertWidget(0, krimbleHeaderHolder);
            m_wdgLayerBox->listLayers->setMinimumHeight(0);
            QTimer::singleShot(0, this, [this, krimbleHeaderHolder]() {
                krimbleHeaderHolder->setFixedHeight(krimbleHeaderHolder->sizeHint().height());
                const int minimum = krimbleHeaderHolder->sizeHint().height() + 2 * 34 + 12 + 60 + 40;
                if (widget()) widget()->setMinimumHeight(minimum);
                setMinimumHeight(minimum);
            });
        }
        QFrame *underHeader = new QFrame(mainWidget);
        underHeader->setFrameShape(QFrame::HLine);
        underHeader->setStyleSheet(QStringLiteral("color: #3a4468;"));
        panel->insertWidget(1, underHeader);
        // Krimble 2026-12-06 3:42 AM MST (George, screenshot of the floating Layers panel with the gaps marked: "Gaps"): the line
        // over the bottom buttons and the space around it are gone; the buttons sit one spacing under the layer list.
        // QFrame *aboveButtons = new QFrame(mainWidget);
        // aboveButtons->setFrameShape(QFrame::HLine);
        // aboveButtons->setStyleSheet(QStringLiteral("color: #3a4468;"));
        // panel->insertWidget(panel->indexOf(m_wdgLayerBox->hbox1), aboveButtons);
        // Same message: the resize corner of a floating Layers panel sits beside the bottom buttons instead of in a strip of its
        // own under them (KisMainWindow.cpp), so the button row keeps 20 free on its right for it.
        m_wdgLayerBox->hbox1->setContentsMargins(0, 0, 20, 0);
#ifdef Q_OS_ANDROID
        // The same six-unit inset now belongs to the fixed viewport, not the sliding body.
        panel->setContentsMargins(0, 0, 0, 0);
#else
        panel->setContentsMargins(6, 6, 6, 6);
#endif
        panel->setSpacing(6);
        m_wdgLayerBox->hbox1->setSpacing(6);
    }

    {
        QToolButton *symbolButtons[] = {
            m_wdgLayerBox->bnAdd, m_wdgLayerBox->bnDuplicate, m_wdgLayerBox->bnLower,
            m_wdgLayerBox->bnRaise, m_wdgLayerBox->bnProperties, m_wdgLayerBox->bnDelete
        };
        const QString symbolStyle = QStringLiteral(
            "QToolButton { border: none; background: transparent; padding: 2px; }"
            "QToolButton:hover { background: rgba(120, 160, 255, 35); border-radius: 6px; }"
            "QToolButton:pressed { background: rgba(80, 150, 255, 90); border-radius: 6px; }"
            "QToolButton:disabled { background: transparent; }"
            "QToolButton::menu-indicator { image: none; width: 0px; height: 0px; }"
            "QToolButton::menu-button { border: none; background: transparent; width: 12px; }"
            "QToolButton::menu-button:hover, QToolButton::menu-button:pressed { border: none; background: transparent; }");
        for (QToolButton *button : symbolButtons) {
            button->setAutoRaise(true);
            button->setFocusPolicy(Qt::NoFocus);
            button->setStyleSheet(symbolStyle);
        }
    }

    m_wdgLayerBox->doubleOpacity->setRange(0, 100, 0);
    if (cfg.sliderLabels()) {
        m_wdgLayerBox->opacityLabel->hide();
        KisSpinBoxI18nHelper::setText(m_wdgLayerBox->doubleOpacity,
                                      i18nc("{n} is the number value, % is the percent sign", "Opacity: {n}%"));
    } else {
        KisSpinBoxI18nHelper::setText(m_wdgLayerBox->doubleOpacity,
                                      i18nc("{n} is the number value, % is the percent sign", "Opacity: {n}%"));
    }

    connect(m_wdgLayerBox->doubleOpacity, SIGNAL(valueChanged(qreal)), SLOT(slotOpacitySliderMoved(qreal)));
    connect(&m_nodeOpacityCompressor, SIGNAL(timeout()), SLOT(slotOpacityChanged()));

    connect(m_wdgLayerBox->cmbComposite, SIGNAL(activated(int)), SLOT(slotCompositeOpChanged(int)));

    m_newLayerMenu = new QMenu(this);

    m_opLayerMenu = new QMenu(this);
    m_wdgLayerBox->bnProperties->setMenu(m_opLayerMenu);
    m_wdgLayerBox->bnProperties->setPopupMode(QToolButton::DelayedPopup);

    m_nodeModel = new KisNodeModel(this, 2);
    m_filteringModel = new KisNodeFilterProxyModel(this);
    m_filteringModel->setNodeModel(m_nodeModel);
    connect(krimbleSearch, &QLineEdit::textChanged, m_filteringModel.data(), &KisNodeFilterProxyModel::setTextFilter);

    /**
     * Connect model updateUI() to enable/disable controls.
     * Note: nodeActivated() is connected separately in setImage(), because
     *       it needs particular order of calls: first the connection to the
     *       node manager should be called, then updateUI()
     */
    connect(m_nodeModel, SIGNAL(rowsInserted(QModelIndex,int,int)), SLOT(updateUI()));
    connect(m_nodeModel, SIGNAL(rowsRemoved(QModelIndex,int,int)), SLOT(updateUI()));
    connect(m_nodeModel, SIGNAL(rowsMoved(QModelIndex,int,int,QModelIndex,int)), SLOT(updateUI()));
    connect(m_nodeModel, SIGNAL(dataChanged(QModelIndex,QModelIndex)), SLOT(updateUI()));
    connect(m_nodeModel, SIGNAL(modelReset()), SLOT(slotModelReset()));

    connect(m_nodeModel, SIGNAL(rowsInserted(QModelIndex,int,int)), SLOT(slotForgetAboutSavedNodeBeforeEditSelectionMode()));
    connect(m_nodeModel, SIGNAL(rowsRemoved(QModelIndex,int,int)), SLOT(slotForgetAboutSavedNodeBeforeEditSelectionMode()));
    connect(m_nodeModel, SIGNAL(rowsMoved(QModelIndex,int,int,QModelIndex,int)), SLOT(slotForgetAboutSavedNodeBeforeEditSelectionMode()));
    connect(m_nodeModel, SIGNAL(modelReset()), SLOT(slotForgetAboutSavedNodeBeforeEditSelectionMode()));

    // we should update expanded state of the nodes on adding the nodes
    connect(m_nodeModel, SIGNAL(rowsInserted(QModelIndex,int,int)), SLOT(slotNodeCollapsedChanged()));
    connect(m_nodeModel, SIGNAL(modelReset()), SLOT(slotNodeCollapsedChanged()));

    m_showGlobalSelectionMask = new KisAction(i18n("&Show Global Selection Mask"), this);
    m_showGlobalSelectionMask->setObjectName("show-global-selection-mask");
    m_showGlobalSelectionMask->setActivationFlags(KisAction::ACTIVE_IMAGE);
    m_showGlobalSelectionMask->setToolTip(i18nc("@info:tooltip", "Shows global selection as a usual selection mask in <b>Layers</b> docker"));
    m_showGlobalSelectionMask->setCheckable(true);
    connect(m_showGlobalSelectionMask, SIGNAL(triggered(bool)), SLOT(slotEditGlobalSelection(bool)));

    m_showGlobalSelectionMask->setChecked(cfg.showGlobalSelection());

    m_colorSelector = new KisColorLabelSelectorWidgetMenuWrapper(this);
    MouseClickIgnore* mouseEater = new MouseClickIgnore(this);
    m_colorSelector->installEventFilter(mouseEater);
    connect(m_colorSelector->colorLabelSelector(), SIGNAL(currentIndexChanged(int)), SLOT(slotColorLabelChanged(int)));
    m_colorSelectorAction = new QWidgetAction(this);
    m_colorSelectorAction->setDefaultWidget(m_colorSelector);

    connect(m_nodeModel, SIGNAL(dataChanged(QModelIndex,QModelIndex)),
            &m_colorLabelCompressor, SLOT(start()));

    m_wdgLayerBox->listLayers->setModel(m_filteringModel);
    // this connection should be done *after* the setModel() call to
    // happen later than the internal selection model
    connect(m_filteringModel.data(), &KisNodeFilterProxyModel::sigBeforeBeginRemoveRows,
            this, &LayerBox::slotAdjustCurrentBeforeRemoveRows);


    //LayerFilter Menu
    QMenu *layerFilterMenu = new QMenu(this);
    m_wdgLayerBox->bnLayerFilters->setMenu(layerFilterMenu);
    m_wdgLayerBox->bnLayerFilters->setPopupMode(QToolButton::InstantPopup);

    const QIcon filterIcon = KisIconUtils::loadIcon("view-filter");
    m_wdgLayerBox->bnLayerFilters->setIcon(filterIcon);
    m_wdgLayerBox->bnLayerFilters->setAutoRaise(true);
    QPixmap filterEnabledPixmap = filterIcon.pixmap(64,64);
    const QBitmap filterEnabledBitmask = filterEnabledPixmap.mask();
    filterEnabledPixmap.fill(palette().color(QPalette::Highlight));
    filterEnabledPixmap.setMask(filterEnabledBitmask);
    const QIcon filterEnabledIcon = QIcon(filterEnabledPixmap);

    layerFilterWidget = new KisLayerFilterWidget(this);
    connect(layerFilterWidget, SIGNAL(filteringOptionsChanged()), this, SLOT(updateLayerFiltering()));
    connect(layerFilterWidget, &KisLayerFilterWidget::filteringOptionsChanged, [this, filterIcon, filterEnabledIcon](){
        if (layerFilterWidget->isCurrentlyFiltering()) {
            m_wdgLayerBox->bnLayerFilters->setIcon(filterEnabledIcon);
        } else {
            m_wdgLayerBox->bnLayerFilters->setIcon(filterIcon);
        }

        auto activeColors = layerFilterWidget->getActiveColors();
        m_wdgLayerBox->bnLayerFilters->setSelectedColors(QList(activeColors.begin(), activeColors.end()));
        m_wdgLayerBox->bnLayerFilters->setTextFilter(layerFilterWidget->hasTextFilter());
    });

    QWidgetAction *layerFilterMenuAction = new QWidgetAction(this);
    layerFilterMenuAction->setDefaultWidget(layerFilterWidget);
    layerFilterMenu->addAction(layerFilterMenuAction);


    KisMenuStyleDontCloseOnAlt *menuStyle = new KisMenuStyleDontCloseOnAlt(layerFilterMenu->style());
    menuStyle->setParent(layerFilterMenu);
    layerFilterMenu->setStyle(menuStyle);

    setEnabled(false);

    connect(&m_colorLabelCompressor, SIGNAL(timeout()), SLOT(updateAvailableLabels()));


    // set up the configure menu for changing thumbnail size
    QMenu* configureMenu = new QMenu(this);
    configureMenu->setContentsMargins(6, 6, 6, 6);
    m_wdgLayerBox->configureLayerDockerToolbar->setMenu(configureMenu);
    m_wdgLayerBox->configureLayerDockerToolbar->setPopupMode(QToolButton::InstantPopup);
    m_wdgLayerBox->configureLayerDockerToolbar->setAutoRaise(true);


    // add horizontal slider
    thumbnailSizeSlider = new QSlider(this);
    thumbnailSizeSlider->setOrientation(Qt::Horizontal);
    thumbnailSizeSlider->setRange(20, 80);

    thumbnailSizeSlider->setValue(cfg.layerThumbnailSize(false)); // grab this from the kritarc

    thumbnailSizeSlider->setMinimumHeight(20);
    thumbnailSizeSlider->setMinimumWidth(40);
    thumbnailSizeSlider->setTickInterval(5);
    m_nodeModel->setPreferredThumnalSize(cfg.layerThumbnailSize());



    connect(thumbnailSizeSlider, SIGNAL(valueChanged(int)), &m_thumbnailSizeCompressor, SLOT(start()));
    connect(&m_thumbnailSizeCompressor, SIGNAL(timeout()), SLOT(slotUpdateThumbnailIconSize()));


    // add horizontal slider
    indentationSlider = new QSlider(Qt::Horizontal, this);
    indentationSlider->setRange(20, 100);
    indentationSlider->setMinimumSize(40, 20);
    indentationSlider->setSingleStep(5);
    indentationSlider->setPageStep(20);
    indentationSlider->setValue(cfg.layerTreeIndentation());



    // NOTE: if KisConfig would just compress its file sync events, we wouldn't need
    // this extra compressor that juggles between slow UI and disk thrashing
    connect(indentationSlider, SIGNAL(valueChanged(int)), &m_treeIndentationCompressor, SLOT(start()));
    connect(&m_treeIndentationCompressor, SIGNAL(timeout()), SLOT(slotUpdateTreeIndentation()));


    // Layer info-text settings:
    // blending info-text style combobox
    infoTextCombobox = new QComboBox(this);
    infoTextCombobox->setToolTip(i18nc("@item:tooltip", "None: Show nothing.\n"
                                                        "Simple: Show changed opacities or blending modes.\n"
                                                        "Balanced: Show both opacity and blending mode if either are changed.\n"
                                                        "Detailed: Show both opacity and blending mode even if unchanged."));
    infoTextCombobox->insertItems(0, QStringList ({
        i18nc("@item:inlistbox Layer Panel blending info style", "None"),
        i18nc("@item:inlistbox Layer Panel blending info style", "Simple"),
        i18nc("@item:inlistbox Layer Panel blending info style", "Balanced"),
        i18nc("@item:inlistbox Layer Panel blending info style", "Detailed"),
    }));
    infoTextCombobox->setCurrentIndex((int)cfg.layerInfoTextStyle());

    connect(infoTextCombobox, SIGNAL(currentIndexChanged(int)), SLOT(slotUpdateLayerInfoTextStyle()));

    // info-text opacity slider
    infoTextOpacitySlider = new KisSliderSpinBox(this);
    KisSpinBoxI18nHelper::setText(infoTextOpacitySlider,
                                  i18nc("{n} is the number value, % is the percent sign", "Opacity: {n}%"));
    infoTextOpacitySlider->setToolTip(i18nc("@item:tooltip", "Blending info text opacity"));
    // 55% is the opacity of nonvisible layer text
    infoTextOpacitySlider->setRange(55, 100);
    infoTextOpacitySlider->setMinimumSize(40, 20);
    infoTextOpacitySlider->setSingleStep(5);
    infoTextOpacitySlider->setPageStep(15);
    infoTextOpacitySlider->setValue(cfg.layerInfoTextOpacity());
    if (infoTextCombobox->currentIndex() == 0) {
        infoTextOpacitySlider->setDisabled(true);
    }

    connect(infoTextOpacitySlider, SIGNAL(valueChanged(int)), &m_infoTextOpacityCompressor, SLOT(start()));
    connect(&m_infoTextOpacityCompressor, SIGNAL(timeout()), SLOT(slotUpdateLayerInfoTextOpacity()));

    // info-text inline checkbox
    infoTextInlineChkbox = new QCheckBox(i18nc("@item:inmenu Layers Panel settings, checkbox", "Inline"), this);
    infoTextInlineChkbox->setChecked(cfg.useInlineLayerInfoText());
    infoTextInlineChkbox->setToolTip(i18nc("@item:tooltip", "If enabled, show blending info beside layer names.\n"
                                                            "If disabled, show below layer names (when enough space)."));
    if (infoTextCombobox->currentIndex() == 0) {
        infoTextInlineChkbox->setDisabled(true);
    }

    connect(infoTextInlineChkbox, SIGNAL(stateChanged(int)), SLOT(slotUpdateUseInlineLayerInfoText()));

    layerSelectionCheckBox = new QCheckBox(
        i18nc("@item:inmenu Layers Panel settings, checkbox", "Checkbox for Selecting Layers"), this);
    layerSelectionCheckBox->setToolTip(i18nc("@item:tooltip", "Show checkbox to select/unselect layers."));
    layerSelectionCheckBox->setChecked(cfg.useLayerSelectionCheckbox());

    connect(layerSelectionCheckBox, SIGNAL(stateChanged(int)), SLOT(slotUpdateUseLayerSelectionCheckbox()));

    // the Layers settings live in the menu button, each with a label (George, Nov 28 2026: "Put all that crap back in the side menu")
    auto addMenuWidget = [this, configureMenu](const QString &label, QWidget *widget) {
        if (!label.isEmpty()) configureMenu->addSection(label);
        QWidgetAction *action = new QWidgetAction(this);
        action->setDefaultWidget(widget);
        configureMenu->addAction(action);
    };
    addMenuWidget(i18nc("@item:inmenu Layers Panel settings, slider", "Thumbnail Size"), thumbnailSizeSlider);
    addMenuWidget(i18nc("@item:inmenu Layers Panel settings, slider", "Tree Indentation"), indentationSlider);
    addMenuWidget(i18nc("@item:inmenu Layers Panel settings, combobox", "Blending Info Style"), infoTextCombobox);
    addMenuWidget(QString(), infoTextOpacitySlider);
    addMenuWidget(QString(), infoTextInlineChkbox);
    addMenuWidget(QString(), layerSelectionCheckBox);

    // row colors the user picks for selected and unselected layers (George, Nov 28 2026)
    {
        KConfigGroup rowColors = KSharedConfig::openConfig()->group("KrimbleLayerRows");
        qApp->setProperty("krimbleLayerSelectedColor", rowColors.readEntry("selected", QColor(0xff, 0xf3, 0xb0)));
        qApp->setProperty("krimbleLayerUnselectedColor", rowColors.readEntry("unselected", QColor(0xff, 0xff, 0xff)));
        configureMenu->addSection(i18nc("@item:inmenu Layers Panel settings", "Colors"));
        auto addColorItem = [this, configureMenu](const QString &text, const char *property, const char *key) {
            QAction *action = configureMenu->addAction(text);
            connect(action, &QAction::triggered, this, [this, property, key]() {
                const QColor current = qApp->property(property).value<QColor>();
                const QColor picked = QColorDialog::getColor(current, this);
                if (!picked.isValid()) return;
                qApp->setProperty(property, picked);
                KSharedConfig::openConfig()->group("KrimbleLayerRows").writeEntry(key, picked);
                m_wdgLayerBox->listLayers->viewport()->update();
            });
        };
        addColorItem(i18nc("@item:inmenu Layers Panel settings", "Selected layer(s)..."), "krimbleLayerSelectedColor", "selected");
        addColorItem(i18nc("@item:inmenu Layers Panel settings", "Unselected layer(s)..."), "krimbleLayerUnselectedColor", "unselected");
    }

    // the layer list shows a scrollbar when its layers don't fit (George, Nov 28 2026: "give me scrollbars for the layers")
    m_wdgLayerBox->listLayers->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
}

LayerBox::~LayerBox()
{
    delete m_wdgLayerBox;
}


void expandNodesRecursively(KisNodeSP root, QPointer<KisNodeFilterProxyModel> filteringModel, NodeView *nodeView)
{
    if (!root) return;
    if (filteringModel.isNull()) return;
    if (!nodeView) return;

    nodeView->blockSignals(true);

    KisNodeSP node = root->firstChild();
    while (node) {
        QModelIndex idx = filteringModel->indexFromNode(node);
        if (idx.isValid()) {
            nodeView->setExpanded(idx, !node->collapsed());
        }
        if (!node->collapsed() && node->childCount() > 0) {
            expandNodesRecursively(node, filteringModel, nodeView);
        }
        node = node->nextSibling();
    }
    nodeView->blockSignals(false);
}

void LayerBox::slotAddLayerBnClicked()
{
    if (m_canvas) {
        KisNodeList nodes = m_nodeManager->selectedNodes();

        if (nodes.size() == 1) {
            KisAction *action = m_canvas->viewManager()->actionManager()->actionByName("add_new_paint_layer");
            action->trigger();
        } else {
            KisAction *action = m_canvas->viewManager()->actionManager()->actionByName("create_quick_group");
            action->trigger();
        }
    }
}

void LayerBox::setViewManager(KisViewManager* kisview)
{
    m_nodeManager = kisview->nodeManager();

    if (m_nodeManager) {
        connect(m_nodeManager, SIGNAL(sigNodeActivated(KisNodeSP)), SLOT(slotForgetAboutSavedNodeBeforeEditSelectionMode()));
    }

    kisview->actionManager()->
            addAction(m_showGlobalSelectionMask->objectName(),
                      m_showGlobalSelectionMask);

    connect(m_wdgLayerBox->bnAdd, SIGNAL(clicked()), this, SLOT(slotAddLayerBnClicked()));

    connectActionToButton(kisview, m_wdgLayerBox->bnDuplicate, "duplicatelayer");
    connectActionToButton(kisview, findChild<QToolButton*>("krimbleMaskBn"), "add_new_transparency_mask");
    connectActionToButton(kisview, findChild<QToolButton*>("krimbleAdjustBn"), "add_new_adjustment_layer");
    connectActionToButton(kisview, findChild<QToolButton*>("krimbleStyleBn"), "layer_style");

    KisActionManager *actionManager = kisview->actionManager();

    KisAction *action = actionManager->createAction("RenameCurrentLayer");
    Q_ASSERT(action);
    connect(action, SIGNAL(triggered()), this, SLOT(slotRenameCurrentNode()));

    m_propertiesAction = actionManager->createAction("layer_properties");
    Q_ASSERT(m_propertiesAction);
    new SyncButtonAndAction(m_propertiesAction, m_wdgLayerBox->bnProperties, this);
    connect(m_propertiesAction, SIGNAL(triggered()), this, SLOT(slotPropertiesClicked()));

    connect(m_opLayerMenu, SIGNAL(aboutToShow()), this, SLOT(slotLayerOpMenuOpened()));

    // It's necessary to clear the layer operations menu when it closes, else
    // the color selector can't be shared with the right-click context menu
    connect(m_opLayerMenu, SIGNAL(aboutToHide()), this, SLOT(slotLayerOpMenuClosed()));

    m_removeAction = actionManager->createAction("remove_layer");
    Q_ASSERT(m_removeAction);
    new SyncButtonAndAction(m_removeAction, m_wdgLayerBox->bnDelete, this);
    connect(m_removeAction, SIGNAL(triggered()), this, SLOT(slotRmClicked()));

    action = actionManager->createAction("move_layer_up");
    Q_ASSERT(action);
    new SyncButtonAndAction(action, m_wdgLayerBox->bnRaise, this);
    connect(action, SIGNAL(triggered()), this, SLOT(slotRaiseClicked()));

    action = actionManager->createAction("move_layer_down");
    Q_ASSERT(action);
    new SyncButtonAndAction(action, m_wdgLayerBox->bnLower, this);
    connect(action, SIGNAL(triggered()), this, SLOT(slotLowerClicked()));

    m_changeCloneSourceAction = actionManager->createAction("set-copy-from");
    Q_ASSERT(m_changeCloneSourceAction);
    connect(m_changeCloneSourceAction, &KisAction::triggered,
            this, &LayerBox::slotChangeCloneSourceClicked);

    m_layerToggleSolo = actionManager->createAction("toggle_layer_soloing");
    connect(m_layerToggleSolo, SIGNAL(triggered(bool)), this, SLOT(toggleActiveLayerSolo()));
}

void LayerBox::setCanvas(KoCanvasBase *canvas)
{
    if (m_canvas == canvas)
        return;

    setEnabled(canvas != 0);

    if (m_canvas) {
        m_canvas->disconnectCanvasObserver(this);
        m_nodeModel->setIdleTaskManager(0);
        m_nodeModel->setDummiesFacade(0, 0, 0, 0, 0);
        m_selectionActionsAdapter.reset();

        if (m_image) {
            KisImageAnimationInterface *animation = m_image->animationInterface();
            animation->disconnect(this);
        }

        disconnect(m_image, 0, this, 0);
        disconnect(m_nodeManager, 0, this, 0);
        disconnect(m_nodeModel, 0, m_nodeManager, 0);
        m_nodeManager->slotSetSelectedNodes(KisNodeList());
    }

    m_canvas = dynamic_cast<KisCanvas2*>(canvas);

    if (m_canvas) {
        m_image = m_canvas->image();
        Q_EMIT imageChanged();

        KisDocument* doc = static_cast<KisDocument*>(m_canvas->imageView()->document());
        KisShapeController *kritaShapeController =
                dynamic_cast<KisShapeController*>(doc->shapeController());
        KisDummiesFacadeBase *kritaDummiesFacade =
                static_cast<KisDummiesFacadeBase*>(kritaShapeController);


        m_selectionActionsAdapter.reset(new KisSelectionActionsAdapter(m_canvas->viewManager()->selectionManager()));
        m_nodeModel->setDummiesFacade(kritaDummiesFacade,
                                      m_image,
                                      kritaShapeController,
                                      m_selectionActionsAdapter.data(),
                                      m_nodeManager);

        if (isVisible()) {
            m_nodeModel->setIdleTaskManager(m_canvas->viewManager()->idleTasksManager());
        }

        connect(m_image, SIGNAL(sigAboutToBeDeleted()), SLOT(notifyImageDeleted()));
        connect(m_image, SIGNAL(sigNodeCollapsedChanged()), SLOT(slotNodeCollapsedChanged()));

        // cold start
        if (m_nodeManager) {
            setCurrentNode(m_nodeManager->activeNode());
            // Connection KisNodeManager -> LayerBox
            connect(m_nodeManager, SIGNAL(sigUiNeedChangeActiveNode(KisNodeSP)),
                    this, SLOT(setCurrentNode(KisNodeSP)));

            connect(m_nodeManager,
                    SIGNAL(sigUiNeedChangeSelectedNodes(QList<KisNodeSP>)),
                    SLOT(slotNodeManagerChangedSelection(QList<KisNodeSP>)));
        }
        else {
            setCurrentNode(m_canvas->imageView()->currentNode());
        }

        // Connection LayerBox -> KisNodeManager (isolate layer)
        connect(m_nodeModel, SIGNAL(toggleIsolateActiveNode()),
                m_nodeManager, SLOT(toggleIsolateActiveNode()));

        KisImageAnimationInterface *animation = m_image->animationInterface();
        connect(animation, &KisImageAnimationInterface::sigUiTimeChanged, this, &LayerBox::slotImageTimeChanged);

        expandNodesRecursively(m_image->rootLayer(), m_filteringModel, m_wdgLayerBox->listLayers);
        m_wdgLayerBox->listLayers->scrollTo(m_wdgLayerBox->listLayers->currentIndex());
        updateAvailableLabels();

        addActionToMenu(m_newLayerMenu, "add_new_paint_layer");
        addActionToMenu(m_newLayerMenu, "add_new_group_layer");
        addActionToMenu(m_newLayerMenu, "add_new_clone_layer");
        addActionToMenu(m_newLayerMenu, "add_new_shape_layer");
        addActionToMenu(m_newLayerMenu, "add_new_adjustment_layer");
        addActionToMenu(m_newLayerMenu, "add_new_fill_layer");
        addActionToMenu(m_newLayerMenu, "add_new_file_layer");
        m_newLayerMenu->addSeparator();
        addActionToMenu(m_newLayerMenu, "add_new_transparency_mask");
        addActionToMenu(m_newLayerMenu, "add_new_filter_mask");
        addActionToMenu(m_newLayerMenu, "add_new_fast_color_overlay_mask");
        addActionToMenu(m_newLayerMenu, "add_new_colorize_mask");
        addActionToMenu(m_newLayerMenu, "add_new_transform_mask");
        addActionToMenu(m_newLayerMenu, "add_new_selection_mask");
    }
}


void LayerBox::unsetCanvas()
{
    setEnabled(false);
    if (m_canvas) {
        m_newLayerMenu->clear();
    }

    m_filteringModel->unsetDummiesFacade();
    disconnect(m_image, 0, this, 0);
    disconnect(m_nodeManager, 0, this, 0);
    disconnect(m_nodeModel, 0, m_nodeManager, 0);
    m_nodeManager->slotSetSelectedNodes(KisNodeList());

    m_canvas = 0;
}

void LayerBox::showEvent(QShowEvent *event)
{
    QDockWidget::showEvent(event);

    if (m_canvas) {
        m_nodeModel->setIdleTaskManager(m_canvas->viewManager()->idleTasksManager());
    }
}

void LayerBox::hideEvent(QHideEvent *event)
{
    QDockWidget::hideEvent(event);
    m_nodeModel->setIdleTaskManager(0);
}

void LayerBox::notifyImageDeleted()
{
    setCanvas(0);
}

void LayerBox::updateUI()
{
    if (!m_canvas) return;
    if (!m_nodeManager) return;

    KisNodeSP activeNode = m_nodeManager->activeNode();

    if (activeNode != m_activeNode) {
        m_activeNodeConnections.clear();
        m_activeNode = activeNode;

        if (activeNode) {
            KisPaintDeviceSP parentLayerDevice = activeNode->parent() ? activeNode->parent()->original() : 0;
            if (parentLayerDevice) {
                // update blending modes availability
                m_activeNodeConnections.addConnection(
                     parentLayerDevice, SIGNAL(colorSpaceChanged(const KoColorSpace*)),
                     this, SLOT(updateUI()));
            }

            m_activeNodeConnections.addConnection(
                    activeNode, SIGNAL(opacityChanged(quint8)),
                    this, SLOT(slotUpdateOpacitySlider(quint8)));
        }
    }

    m_wdgLayerBox->bnRaise->setEnabled(activeNode && activeNode->isEditable(false) && (activeNode->nextSibling()
                                                                                       || (activeNode->parent() && activeNode->parent() != m_image->root())));
    m_wdgLayerBox->bnLower->setEnabled(activeNode && activeNode->isEditable(false) && (activeNode->prevSibling()
                                                                                       || (activeNode->parent() && activeNode->parent() != m_image->root())));

    m_wdgLayerBox->doubleOpacity->setEnabled(activeNode && activeNode->isEditable(false));

    m_wdgLayerBox->cmbComposite->setEnabled(activeNode && activeNode->isEditable(false));

    if (activeNode) {
        if (activeNode->inherits("KisColorizeMask") || activeNode->inherits("KisLayer")) {

            m_wdgLayerBox->doubleOpacity->setEnabled(true);

            if (!m_wdgLayerBox->doubleOpacity->isDragging()) {
                slotSetOpacity(activeNode->opacity() * 100.0 / 255);
            }

            const KoCompositeOp* compositeOp = activeNode->compositeOp();
            if (compositeOp) {
                /// the composite op works in the color space of the parent layer,
                /// not the active one.
                m_wdgLayerBox->cmbComposite->validate(compositeOp->colorSpace());
                slotSetCompositeOp(compositeOp);
            } else {
                m_wdgLayerBox->cmbComposite->setEnabled(false);
            }

            const KisGroupLayer *group = qobject_cast<const KisGroupLayer*>(activeNode.data());
            bool compositeSelectionActive = !(group && group->passThroughMode());

            m_wdgLayerBox->cmbComposite->setEnabled(compositeSelectionActive);
        } else if (activeNode->inherits("KisMask")) {
            m_wdgLayerBox->cmbComposite->setEnabled(false);
            m_wdgLayerBox->doubleOpacity->setEnabled(false);
        }
    }
}


/**
 * This method is called *only* when non-GUI code requested the
 * change of the current node
 */
void LayerBox::setCurrentNode(KisNodeSP node)
{
    /**
     * setCanvas() calls to node managed and layer box are coming out-of-sync,
     * so it might happen that setCurrentNode() call will arrive with a node
     * from a different image. We should check that and ignore such calls.
     *
     * TODO: make bootstrapping of layers-related structures a bit more
     * straight-forward. We need to have a single source of truth for the
     * "active layer", and all the initialization should happen in one
     * direction without cycles.
     */
    if (node && m_image && node->graphListener() != m_image.data()) {
        return;
    }

    m_filteringModel->setActiveNode(node);

    QModelIndex index = node ? m_filteringModel->indexFromNode(node) : QModelIndex();
    m_filteringModel->setData(index, true, KisNodeModel::ActiveRole);
    updateUI();
}

void LayerBox::slotModelReset()
{
    if(m_nodeModel->hasDummiesFacade()) {
        QItemSelection selection;
        Q_FOREACH (const KisNodeSP node, m_nodeManager->selectedNodes()) {
            const QModelIndex &idx = m_filteringModel->indexFromNode(node);
            if(idx.isValid()){
                QItemSelectionRange selectionRange(idx);
                selection << selectionRange;
            }
        }

        m_wdgLayerBox->listLayers->selectionModel()->select(selection, QItemSelectionModel::ClearAndSelect);
    }

    updateUI();
}

void LayerBox::slotSetCompositeOp(const KoCompositeOp* compositeOp)
{
    KoID opId = KoCompositeOpRegistry::instance().getKoID(compositeOp->id());

    m_wdgLayerBox->cmbComposite->blockSignals(true);
    m_wdgLayerBox->cmbComposite->selectCompositeOp(opId);
    m_wdgLayerBox->cmbComposite->blockSignals(false);
}

// range: 0-100
void LayerBox::slotSetOpacity(double opacity)
{
    Q_ASSERT(opacity >= 0 && opacity <= 100);
    m_wdgLayerBox->doubleOpacity->blockSignals(true);
    m_wdgLayerBox->doubleOpacity->setValue(opacity);
    m_wdgLayerBox->doubleOpacity->blockSignals(false);
}

void LayerBox::slotUpdateOpacitySlider(quint8 value) {
    double percentage = value * 100.0 / 255.0;

    m_wdgLayerBox->doubleOpacity->blockSignals(true);
    m_wdgLayerBox->doubleOpacity->setValue(percentage);
    m_wdgLayerBox->doubleOpacity->blockSignals(false);
}

void LayerBox::slotContextMenuRequested(const QPoint &pos, const QModelIndex &index)
{
    KisNodeList nodes = m_nodeManager->selectedNodes();
    KisNodeSP activeNode = m_nodeManager->activeNode();
    if (nodes.isEmpty() || !activeNode) return;

    if (m_canvas) {
        QMenu menu;
        updateLayerOpMenu(index, menu);
        menu.exec(pos);
    }
}

void LayerBox::slotRmClicked()
{
    if (!m_canvas) return;
    m_nodeManager->removeNode();
}

void LayerBox::slotRaiseClicked()
{
    if (!m_canvas) return;
    m_nodeManager->raiseNode();
}

void LayerBox::slotLowerClicked()
{
    if (!m_canvas) return;
    m_nodeManager->lowerNode();
}

void LayerBox::slotPropertiesClicked()
{
    if (!m_canvas) return;
    if (KisNodeSP active = m_nodeManager->activeNode()) {
        m_nodeManager->nodeProperties(active);
    }
}

void LayerBox::slotLayerOpMenuOpened()
{
    if (!m_canvas) return;
    updateLayerOpMenu(m_wdgLayerBox->listLayers->currentIndex(), *m_opLayerMenu);
}

void LayerBox::slotLayerOpMenuClosed()
{
    if (!m_canvas) return;
    m_opLayerMenu->clear();
}

void LayerBox::slotChangeCloneSourceClicked()
{
    if (!m_canvas) return;
    m_nodeManager->changeCloneSource();
}

void LayerBox::slotCompositeOpChanged(int index)
{
    Q_UNUSED(index);
    if (!m_canvas) return;

    QString compositeOp = m_wdgLayerBox->cmbComposite->selectedCompositeOp().id();
    m_nodeManager->nodeCompositeOpChanged(m_nodeManager->activeColorSpace()->compositeOp(compositeOp));
}

void LayerBox::slotOpacityChanged()
{
    if (!m_canvas) return;
    m_nodeManager->setNodeOpacity(m_changedOpacityNode, convertOpacityToInt(m_newOpacity));
}

void LayerBox::slotOpacitySliderMoved(qreal opacity)
{
    m_newOpacity = opacity;
    m_changedOpacityNode = m_activeNode;
    m_nodeOpacityCompressor.start();
}

void LayerBox::slotCollapsed(const QModelIndex &index)
{
    KisNodeSP node = m_filteringModel->nodeFromIndex(index);
    if (node) {
        node->setCollapsed(true);
    }
}

void LayerBox::slotExpanded(const QModelIndex &index)
{
    KisNodeSP node = m_filteringModel->nodeFromIndex(index);
    if (node) {
        node->setCollapsed(false);
    }
}

void LayerBox::slotSelectOpaque()
{
    if (!m_canvas) return;
    QAction *action = m_canvas->viewManager()->actionManager()->actionByName("selectopaque");
    if (action) {
        action->trigger();
    }
}

void LayerBox::slotNodeCollapsedChanged()
{
    if (m_nodeModel->hasDummiesFacade()) {
        expandNodesRecursively(m_image->rootLayer(), m_filteringModel, m_wdgLayerBox->listLayers);
    }
}

inline bool isSelectionMask(KisNodeSP node)
{
    return dynamic_cast<KisSelectionMask*>(node.data());
}

KisNodeSP LayerBox::findNonHidableNode(KisNodeSP startNode)
{
    if (KisNodeManager::isNodeHidden(startNode, true) &&
            startNode->parent() &&
            !startNode->parent()->parent()) {


        KisNodeSP node = startNode->prevSibling();
        while (node && KisNodeManager::isNodeHidden(node, true)) {
            node = node->prevSibling();
        }

        if (!node) {
            node = startNode->nextSibling();
            while (node && KisNodeManager::isNodeHidden(node, true)) {
                node = node->nextSibling();
            }
        }

        if (!node) {
            node = m_image->root()->lastChild();
            while (node && KisNodeManager::isNodeHidden(node, true)) {
                node = node->prevSibling();
            }
        }

        KIS_ASSERT_RECOVER_NOOP(node && "cannot activate any node!");
        startNode = node;
    }

    return startNode;
}

void LayerBox::slotEditGlobalSelection(bool showSelections)
{
    KisNodeSP lastActiveNode = m_nodeManager->activeNode();
    KisNodeSP activateNode = lastActiveNode;
    KisSelectionMaskSP globalSelectionMask;

    if (!showSelections) {
        activateNode =
            m_savedNodeBeforeEditSelectionMode ?
                KisNodeSP(m_savedNodeBeforeEditSelectionMode) :
                findNonHidableNode(activateNode);
    }

    m_nodeModel->setShowGlobalSelection(showSelections);

    globalSelectionMask = m_image->rootLayer()->selectionMask();

    // try to find deactivated, but visible masks
    if (!globalSelectionMask) {
        KoProperties properties;
        properties.setProperty("visible", true);
        QList<KisNodeSP> masks = m_image->rootLayer()->childNodes(QStringList("KisSelectionMask"), properties);
        if (!masks.isEmpty()) {
            globalSelectionMask = dynamic_cast<KisSelectionMask*>(masks.first().data());
        }
    }

    // try to find at least any selection mask
    if (!globalSelectionMask) {
        KoProperties properties;
        QList<KisNodeSP> masks = m_image->rootLayer()->childNodes(QStringList("KisSelectionMask"), properties);
        if (!masks.isEmpty()) {
            globalSelectionMask = dynamic_cast<KisSelectionMask*>(masks.first().data());
        }
    }

    if (globalSelectionMask) {
        if (showSelections) {
            activateNode = globalSelectionMask;
        }
    }

    if (activateNode != lastActiveNode) {
        m_nodeManager->slotNonUiActivatedNode(activateNode);
    } else if (lastActiveNode) {
        setCurrentNode(lastActiveNode);
    }

    if (showSelections && !globalSelectionMask) {
        KisProcessingApplicator applicator(m_image, 0,
                                           KisProcessingApplicator::NONE,
                                           KisImageSignalVector(),
                                           kundo2_i18n("Quick Selection Mask"));

        applicator.applyCommand(
            new KisLayerUtils::KeepNodesSelectedCommand(
                m_nodeManager->selectedNodes(), KisNodeList(),
                lastActiveNode, 0, m_image, false),
            KisStrokeJobData::SEQUENTIAL, KisStrokeJobData::EXCLUSIVE);
        applicator.applyCommand(new KisSetEmptyGlobalSelectionCommand(m_image),
                                KisStrokeJobData::SEQUENTIAL,
                                KisStrokeJobData::EXCLUSIVE);
        applicator.applyCommand(new KisLayerUtils::SelectGlobalSelectionMask(m_image),
                                KisStrokeJobData::SEQUENTIAL,
                                KisStrokeJobData::EXCLUSIVE);

        applicator.end();
    } else if (!showSelections &&
               globalSelectionMask &&
               globalSelectionMask->selection()->selectedRect().isEmpty()) {

        KisProcessingApplicator applicator(m_image, 0,
                                           KisProcessingApplicator::NONE,
                                           KisImageSignalVector(),
                                           kundo2_i18n("Cancel Quick Selection Mask"));
        applicator.applyCommand(new KisSetGlobalSelectionCommand(m_image, 0), KisStrokeJobData::SEQUENTIAL, KisStrokeJobData::EXCLUSIVE);
        applicator.end();
    }

    if (showSelections) {
        m_savedNodeBeforeEditSelectionMode = lastActiveNode;
    }
}

void LayerBox::selectionChanged(const QModelIndexList &selection)
{
    if (!m_nodeManager) return;

    /**
     * When the user clears the extended selection by clicking on the
     * empty area of the docker, the selection should be reset on to
     * the active layer, which might be even unselected(!).
     */
    if (selection.isEmpty() && m_nodeManager->activeNode()) {
        QModelIndex selectedIndex =
                m_filteringModel->indexFromNode(m_nodeManager->activeNode());

        m_wdgLayerBox->listLayers->selectionModel()->
                setCurrentIndex(selectedIndex, QItemSelectionModel::ClearAndSelect);
        return;
    }

    QList<KisNodeSP> selectedNodes;
    Q_FOREACH (const QModelIndex &idx, selection) {
        // Precaution because node manager doesn't like duplicates in that list.
        // NodeView Selection behavior is SelectRows, although currently only column 0 allows selections.
        if (idx.column() != 0) {
            continue;
        }
        selectedNodes << m_filteringModel->nodeFromIndex(idx);
    }

    m_nodeManager->slotSetSelectedNodes(selectedNodes);
    updateUI();
}

void LayerBox::slotAdjustCurrentBeforeRemoveRows(const QModelIndex &parent, int start, int end)
{
    /**
     * Qt has changed its behavior when deleting an item. Previously
     * the selection priority was on the next item in the list, and
     * now it has changed to the previous item. Here we just adjust
     * the selected item after the node removal.
     *
     * This method is called right before the Qt's beginRemoveRows()
     * is called, that is we make sure that Qt will never have to
     * adjust the position of the removed cursor.
     *
     * See bug: https://bugs.kde.org/show_bug.cgi?id=345601
     */

    QModelIndex currentIndex = m_wdgLayerBox->listLayers->currentIndex();
    QAbstractItemModel *model = m_filteringModel;

    if (currentIndex.isValid() && parent == currentIndex.parent()
            && currentIndex.row() >= start && currentIndex.row() <= end) {
        QModelIndex old = currentIndex;

        if (model && end < model->rowCount(parent) - 1) // there are rows left below the change
            currentIndex = model->index(end + 1, old.column(), parent);
        else if (model && start > 0) // there are rows left above the change
            currentIndex = model->index(start - 1, old.column(), parent);
        else // there are no rows left in the table
            currentIndex = QModelIndex();

        if (currentIndex.isValid() && currentIndex != old) {
            m_wdgLayerBox->listLayers->setCurrentIndex(currentIndex);
        }
    }
}

void LayerBox::slotNodeManagerChangedSelection(const KisNodeList &nodes)
{
    if (!m_nodeManager) return;

    QModelIndexList newSelection;
    Q_FOREACH(KisNodeSP node, nodes) {
        newSelection << m_filteringModel->indexFromNode(node);
    }

    QItemSelectionModel *model = m_wdgLayerBox->listLayers->selectionModel();

    if (KritaUtils::compareListsUnordered(newSelection, model->selectedRows())) {
        return;
    }

    QItemSelection selection;
    Q_FOREACH(const QModelIndex &idx, newSelection) {
        selection.select(idx, idx);
    }

    model->select(selection, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
}

void LayerBox::slotRenameCurrentNode()
{
    m_wdgLayerBox->listLayers->edit(m_wdgLayerBox->listLayers->currentIndex());
}

void LayerBox::slotColorLabelChanged(int label)
{
    KisNodeList selectedNodes = m_nodeManager->selectedNodes();

    Q_FOREACH(KisNodeSP selectedNode, selectedNodes) {
        //Always apply label to selected nodes..
        selectedNode->setColorLabelIndex(label);

        //Apply label only to unlabelled children..
        KisNodeList children = selectedNode->childNodes(QStringList(), KoProperties());

        auto applyLabelFunc =
                [label](KisNodeSP child) {
            if (child->colorLabelIndex() == 0) {
                child->setColorLabelIndex(label);
            }
        };

        Q_FOREACH(KisNodeSP child, children) {
            KisLayerUtils::recursiveApplyNodes(child, applyLabelFunc);
        }
    }
}

void LayerBox::updateAvailableLabels()
{
    if (!m_image) return;
    layerFilterWidget->updateColorLabels(m_image->root());
}

void LayerBox::updateLayerFiltering()
{
    m_filteringModel->setAcceptedLabels(layerFilterWidget->getActiveColors());
    m_filteringModel->setTextFilter(layerFilterWidget->getTextFilter());
}

void LayerBox::slotImageTimeChanged(int time)
{
    Q_UNUSED(time);
    updateUI();
}

void LayerBox::updateLayerOpMenu(const QModelIndex &index, QMenu &menu) {

    KisNodeList nodes = m_nodeManager->selectedNodes();
    KisNodeSP activeNode = m_nodeManager->activeNode();
    const bool singleNode = nodes.size() == 1;

    if (index.isValid()) {
        menu.addAction(m_propertiesAction);

        KisLayerSP singleLayer = dynamic_cast<KisLayer*>(activeNode.data());

        if (singleLayer) {
            addActionToMenu(&menu, "layer_style");

            if (singleLayer->layerStyle()) {
                addActionToMenu(&menu, "copy_layer_style");
            }

            if (KisClipboard::instance()->hasLayerStyles()) {
                addActionToMenu(&menu, "paste_layer_style");
            }
        }

        Q_FOREACH(KisNodeSP node, nodes) {
            if (node && node->inherits("KisCloneLayer")) {
                menu.addAction(m_changeCloneSourceAction);
                break;
            }
        }

        {
            KisSignalsBlocker b(m_colorSelector->colorLabelSelector());
            m_colorSelector->colorLabelSelector()->setCurrentIndex(singleNode ? activeNode->colorLabelIndex() : -1);
        }

        menu.addAction(m_colorSelectorAction);

        menu.addSeparator();

        addActionToMenu(&menu, "cut_layer_clipboard");
        addActionToMenu(&menu, "copy_layer_clipboard");
        addActionToMenu(&menu, "paste_layer_from_clipboard");
        menu.addAction(m_removeAction);
        addActionToMenu(&menu, "duplicatelayer");
        addActionToMenu(&menu, "merge_layer");
        addActionToMenu(&menu, "new_from_visible");

        if (singleNode) {
            addActionToMenu(&menu, "flatten_image");
            addActionToMenu(&menu, "flatten_layer");
        }

        menu.addSeparator();
        QMenu *selectMenu = menu.addMenu(i18n("&Select"));
        addActionToMenu(selectMenu, "select_all_layers");
        addActionToMenu(selectMenu, "select_visible_layers");
        addActionToMenu(selectMenu, "select_invisible_layers");
        addActionToMenu(selectMenu, "select_locked_layers");
        addActionToMenu(selectMenu, "select_unlocked_layers");
        QMenu *groupMenu = menu.addMenu(i18nc("A group of layers", "&Group"));
        addActionToMenu(groupMenu, "create_quick_group");
        addActionToMenu(groupMenu, "create_quick_clipping_group");
        addActionToMenu(groupMenu, "quick_ungroup");
        QMenu *locksMenu = menu.addMenu(i18n("&Toggle Locks && Visibility"));
        addActionToMenu(locksMenu, "toggle_layer_visibility");
        addActionToMenu(locksMenu, "toggle_layer_lock");
        addActionToMenu(locksMenu, "toggle_layer_inherit_alpha");
        addActionToMenu(locksMenu, "toggle_layer_alpha_lock");

        if (singleNode) {
            QMenu *addLayerMenu = menu.addMenu(i18n("&Add"));
            addActionToMenu(addLayerMenu, "add_new_transparency_mask");
            addActionToMenu(addLayerMenu, "add_new_filter_mask");
            addActionToMenu(addLayerMenu, "add_new_fast_color_overlay_mask");
            addActionToMenu(addLayerMenu, "add_new_colorize_mask");
            addActionToMenu(addLayerMenu, "add_new_transform_mask");
            addActionToMenu(addLayerMenu, "add_new_selection_mask");
            addLayerMenu->addSeparator();
            addActionToMenu(addLayerMenu, "add_new_clone_layer");

            QMenu *convertToMenu = menu.addMenu(i18n("&Convert"));
            addActionToMenu(convertToMenu, "convert_to_paint_layer");
            addActionToMenu(convertToMenu, "convert_to_transparency_mask");
            addActionToMenu(convertToMenu, "convert_to_filter_mask");
            addActionToMenu(convertToMenu, "convert_to_selection_mask");
            addActionToMenu(convertToMenu, "convert_to_file_layer");
            addActionToMenu(convertToMenu, "convert_group_to_animated");
            addActionToMenu(convertToMenu, "layercolorspaceconversion");

            QMenu *splitAlphaMenu = menu.addMenu(i18n("S&plit Alpha"));
            addActionToMenu(splitAlphaMenu, "split_alpha_into_mask");
            addActionToMenu(splitAlphaMenu, "split_alpha_write");
            addActionToMenu(splitAlphaMenu, "split_alpha_save_merged");
        } else {
            QMenu *addLayerMenu = menu.addMenu(i18n("&Add"));
            addActionToMenu(addLayerMenu, "add_new_clone_layer");
        }

        menu.addSeparator();

        addActionToMenu(&menu, "pin_to_timeline");


        if (singleNode) {
            KisNodeSP node = m_filteringModel->nodeFromIndex(index);
            if (node && !node->inherits("KisTransformMask")) {
                addActionToMenu(&menu, "isolate_active_layer");
                addActionToMenu(&menu, "isolate_active_group");
            }

            addActionToMenu(&menu, "selectopaque");

        }
    }
}

void LayerBox::slotForgetAboutSavedNodeBeforeEditSelectionMode()
{
    m_savedNodeBeforeEditSelectionMode = 0;
}

void LayerBox::slotUpdateIcons() {
    m_wdgLayerBox->bnAdd->setIcon(KisIconUtils::loadIcon("addlayer"));
    if (QToolButton *b = findChild<QToolButton*>("krimbleMaskBn")) b->setIcon(KisIconUtils::loadIcon("transparencyMask"));
    if (QToolButton *b = findChild<QToolButton*>("krimbleAdjustBn")) b->setIcon(KisIconUtils::loadIcon("filterLayer"));
    m_wdgLayerBox->bnRaise->setIcon(KisIconUtils::loadIcon("arrowup"));
    m_wdgLayerBox->bnDelete->setIcon(KisIconUtils::loadIcon("deletelayer"));
    m_wdgLayerBox->bnLower->setIcon(KisIconUtils::loadIcon("arrowdown"));
    m_wdgLayerBox->bnProperties->setIcon(KisIconUtils::loadIcon("properties"));
    m_wdgLayerBox->bnDuplicate->setIcon(KisIconUtils::loadIcon("duplicatelayer"));
    m_wdgLayerBox->configureLayerDockerToolbar->setIcon(KisIconUtils::loadIcon("view-choose"));

    // call child function about needing to update icons
    m_wdgLayerBox->listLayers->slotUpdateIcons();
}

void LayerBox::toggleActiveLayerSolo() {
    NodeView* view = m_wdgLayerBox->listLayers;
    if (!view)
        return;

    KisNodeSP node = m_nodeManager->activeNode();
    if (!node)
        return;

    QModelIndex index = m_filteringModel->indexFromNode(node);
    if (!index.isValid())
        return;

    view->toggleSolo(index);
}

void LayerBox::slotUpdateThumbnailIconSize()
{
    KisConfig cfg(false);
    cfg.setLayerThumbnailSize(thumbnailSizeSlider->value());

    m_nodeModel->setPreferredThumnalSize(thumbnailSizeSlider->value());
    m_wdgLayerBox->listLayers->slotConfigurationChanged();
}

void LayerBox::slotUpdateTreeIndentation()
{
    KisConfig cfg(false);
    if (indentationSlider->value() == cfg.layerTreeIndentation()) {
        return;
    }
    cfg.setLayerTreeIndentation(indentationSlider->value());
    m_wdgLayerBox->listLayers->slotConfigurationChanged();
}

void LayerBox::slotUpdateLayerInfoTextStyle()
{
    KisConfig cfg(false);
    if (infoTextCombobox->currentIndex() == cfg.layerInfoTextStyle()) {
        return;
    }
    cfg.setLayerInfoTextStyle((KisConfig::LayerInfoTextStyle)infoTextCombobox->currentIndex());
    m_wdgLayerBox->listLayers->slotConfigurationChanged();
    m_wdgLayerBox->listLayers->viewport()->update();
    if (infoTextCombobox->currentIndex() == 0) {
        infoTextOpacitySlider->setDisabled(true);
        infoTextInlineChkbox->setDisabled(true);
    }
    else {
        infoTextOpacitySlider->setDisabled(false);
        infoTextInlineChkbox->setDisabled(false);
    }
}

void LayerBox::slotUpdateLayerInfoTextOpacity()
{
    KisConfig cfg(false);
    if (infoTextOpacitySlider->value() == cfg.layerInfoTextOpacity()) {
        return;
    }
    cfg.setLayerInfoTextOpacity(infoTextOpacitySlider->value());
    m_wdgLayerBox->listLayers->slotConfigurationChanged();
    m_wdgLayerBox->listLayers->viewport()->update();
}

void LayerBox::slotUpdateUseInlineLayerInfoText()
{
    KisConfig cfg(false);
    if (infoTextInlineChkbox->isChecked() == cfg.useInlineLayerInfoText()) {
        return;
    }
    cfg.setUseInlineLayerInfoText(infoTextInlineChkbox->isChecked());
    m_wdgLayerBox->listLayers->slotConfigurationChanged();
    m_wdgLayerBox->listLayers->viewport()->update();
}


void LayerBox::slotUpdateUseLayerSelectionCheckbox()
{
    KisConfig cfg(false);
    if (layerSelectionCheckBox->isChecked() == cfg.useLayerSelectionCheckbox()) {
        return;
    }
    cfg.setUseLayerSelectionCheckbox(layerSelectionCheckBox->isChecked());
    m_wdgLayerBox->listLayers->slotConfigurationChanged();
    m_wdgLayerBox->listLayers->viewport()->update();
}

#include "moc_LayerBox.cpp"
