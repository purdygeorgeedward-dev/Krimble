/*
 *  SPDX-FileCopyrightText: 2009 Cyrille Berger <cberger@cberger.net>
 *
 *  SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "presetdocker_dock.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSlider>
#include <QLineEdit>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QShowEvent>
#include <QSignalBlocker>
#include <kis_canvas_resource_provider.h>
#include <brushengine/kis_paintop_settings.h>
#include <kis_image_config.h>

#include <klocalizedstring.h>

#include <KoCanvasResourceProvider.h>
#include <KoCanvasBase.h>

#include "kis_canvas2.h"
#include "KisViewManager.h"
#include "kis_paintop_box.h"
#include "kis_paintop_presets_chooser_popup.h"
#include <brushengine/kis_paintop_preset.h>
#include "KisMainWindow.h"


PresetDockerDock::PresetDockerDock( )
    : QDockWidget(i18nc("@title:window Brush presets chooser panel", "Brushes"))
    , m_canvas(0)
{
    m_presetChooser = new KisPaintOpPresetsChooserPopup(this);
    m_presetChooser->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
#ifndef Q_OS_ANDROID
    m_presetChooser->setResponsiveness(true);
#endif
    QWidget *panel = new QWidget(this);
#ifdef Q_OS_ANDROID
    // Let the preview tiles use the panel width instead of competing with
    // the filter controls in the narrow, horizontal-strip layout.
    m_presetChooser->setResponsiveness(false);
    m_presetChooser->setStyleSheet(QStringLiteral(
        "QToolButton#krimbleResourcePrevious, QToolButton#krimbleResourceNext,"
        "QToolButton#krimbleResourceDisplay, QToolButton#krimbleResourceTag {"
        " min-height: 22px; min-width: 20px; padding: 1px 3px; border: none; background: transparent; }"
        "QToolButton#krimbleResourcePrevious:pressed, QToolButton#krimbleResourceNext:pressed,"
        "QToolButton#krimbleResourceDisplay:pressed, QToolButton#krimbleResourceTag:pressed {"
        " background: palette(highlight); }"));
#endif
    QVBoxLayout *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(6, 6, 6, 6);
    panelLayout->setSpacing(4);

    {
        QHBoxLayout *nameRow = new QHBoxLayout();
        QLabel *nameLabel = new QLabel(i18n("Brush"), panel);
        nameLabel->setMinimumWidth(56);
        m_nameField = new QLineEdit(panel);
        m_nameField->setReadOnly(true);
        m_nameField->setFocusPolicy(Qt::NoFocus);
        m_nameField->setMinimumHeight(28);
        auto *reset = new QPushButton(i18n("Reset Brush"), panel);
        reset->setObjectName(QStringLiteral("krimbleResetBrushButton"));
        reset->setToolTip(i18n("Restore the default brush preset without clearing app settings"));
#ifdef Q_OS_ANDROID
        reset->setMinimumHeight(44);
#endif
        connect(reset, &QPushButton::clicked, this, [this]() {
            if (m_canvas && m_canvas->viewManager() && m_canvas->viewManager()->paintOpBox()) {
                m_canvas->viewManager()->paintOpBox()->resetBrushToDefault();
            }
        });
        nameRow->addWidget(nameLabel);
        nameRow->addWidget(m_nameField, 1);
        panelLayout->addLayout(nameRow);
        // Use the label's natural width, not the entire docker width.
        panelLayout->addWidget(reset, 0, Qt::AlignLeft);
    }

    auto addRow = [&](const QString &label, QSlider *&slider, QSpinBox *&spin, int maximum, const QString &suffix) {
        QHBoxLayout *row = new QHBoxLayout();
        QLabel *name = new QLabel(label, panel);
        name->setMinimumWidth(70);
        slider = new QSlider(Qt::Horizontal, panel);
        slider->setMinimumHeight(38);
        slider->setRange(suffix == QLatin1String(" px") ? 1 : 0, maximum);
        spin = new QSpinBox(panel);
        spin->setRange(slider->minimum(), suffix == QLatin1String(" px") ? qMax(1, int(KisImageConfig(true).maxBrushSize())) : maximum);
        spin->setSuffix(suffix);
        row->addWidget(name);
        row->addWidget(slider, 1);
#ifdef Q_OS_ANDROID
        spin->setMinimumSize(76, 36);
        spin->setStyleSheet(QStringLiteral(
            "QSpinBox { padding-right: 22px; }"
            "QSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right;"
            " width: 20px; height: 18px; border: none; }"
            "QSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right;"
            " width: 20px; height: 18px; border: none; }"));
#endif
        row->addWidget(spin);
        panelLayout->addLayout(row);
    };
    addRow(i18n("Size"), m_sizeSlider, m_sizeSpin, 500, QStringLiteral(" px"));
#ifdef Q_OS_ANDROID
    // Size changes rebuild brush settings. Keep the handle and readout live,
    // but apply the selected size only when the drag or numeric edit ends.
    m_sizeSlider->setTracking(false);
    m_sizeSpin->setKeyboardTracking(false);
    connect(m_sizeSlider, &QSlider::sliderMoved, this, [this](int v) {
        const QSignalBlocker blocker(m_sizeSpin);
        m_sizeSpin->setValue(v);
    });
#endif
    addRow(i18n("Opacity"), m_opacitySlider, m_opacitySpin, 100, QStringLiteral(" %"));
    addRow(i18n("Flow"), m_flowSlider, m_flowSpin, 100, QStringLiteral(" %"));
    panelLayout->addWidget(m_presetChooser, 1);
    setWidget(panel);

    connect(m_sizeSlider, &QSlider::valueChanged, this, [this](int v) { QSignalBlocker b(m_sizeSpin); m_sizeSpin->setValue(v); slotKrimbleSizeChanged(v); });
    connect(m_sizeSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int v) { QSignalBlocker b(m_sizeSlider); m_sizeSlider->setValue(v); slotKrimbleSizeChanged(v); });
    connect(m_opacitySlider, &QSlider::valueChanged, this, [this](int v) { QSignalBlocker b(m_opacitySpin); m_opacitySpin->setValue(v); slotKrimbleOpacityChanged(v); });
    connect(m_opacitySpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int v) { QSignalBlocker b(m_opacitySlider); m_opacitySlider->setValue(v); slotKrimbleOpacityChanged(v); });
    connect(m_flowSlider, &QSlider::valueChanged, this, [this](int v) { QSignalBlocker b(m_flowSpin); m_flowSpin->setValue(v); slotKrimbleFlowChanged(v); });
    connect(m_flowSpin, qOverload<int>(&QSpinBox::valueChanged), this, [this](int v) { QSignalBlocker b(m_flowSlider); m_flowSlider->setValue(v); slotKrimbleFlowChanged(v); });

}

void PresetDockerDock::slotKrimbleSizeChanged(int value)
{
    if (!m_canvas || !m_canvas->viewManager()) return;
    m_canvas->viewManager()->canvasResourceProvider()->setSize(value);
}

void PresetDockerDock::slotKrimbleOpacityChanged(int value)
{
    if (!m_canvas || !m_canvas->viewManager()) return;
    m_canvas->viewManager()->canvasResourceProvider()->setOpacity(value / 100.0);
}

void PresetDockerDock::slotKrimbleFlowChanged(int value)
{
    if (!m_canvas || !m_canvas->viewManager()) return;
    m_canvas->viewManager()->canvasResourceProvider()->setFlow(value / 100.0);
}

void PresetDockerDock::slotKrimbleSync()
{
    if (!m_canvas || !m_canvas->viewManager() || !isVisible()) return;
    KisCanvasResourceProvider *provider = m_canvas->viewManager()->canvasResourceProvider();
    if (!provider) return;

    KisPaintOpPresetSP preset = provider->currentPreset();
    const QString brushName = preset ? preset->name() : QString();
    if (m_nameField->text() != brushName) {
        m_nameField->setText(brushName);
        m_nameField->setCursorPosition(0);
    }
    auto syncValue = [](QSpinBox *spin, QSlider *slider, int value) {
        value = qBound(spin->minimum(), value, spin->maximum());
        if (spin->value() != value) {
            const QSignalBlocker blocker(spin);
            spin->setValue(value);
        }
        const QSignalBlocker blocker(slider);
        slider->setValue(value);
    };
    if (preset && preset->settings()
#ifdef Q_OS_ANDROID
        && !m_sizeSlider->isSliderDown()
#endif
    ) {
        syncValue(m_sizeSpin, m_sizeSlider, qRound(provider->size()));
    }
    syncValue(m_opacitySpin, m_opacitySlider, qRound(provider->opacity() * 100.0));
    syncValue(m_flowSpin, m_flowSlider, qRound(provider->flow() * 100.0));
}

void PresetDockerDock::setCanvas(KoCanvasBase *canvas)
{
    unsetCanvas();
    m_canvas = dynamic_cast<KisCanvas2*>(canvas);

    if (!m_canvas || !m_canvas->viewManager() || !m_canvas->resourceManager()) return;

    setEnabled(true);
    connect(m_presetChooser, SIGNAL(resourceSelected(KoResourceSP )),
            m_canvas->viewManager()->paintOpBox(), SLOT(resourceSelected(KoResourceSP )));
    connect(m_presetChooser, SIGNAL(resourceClicked(KoResourceSP )),
            m_canvas->viewManager()->paintOpBox(), SLOT(resourceSelected(KoResourceSP )));
    connect(canvas->resourceManager(), SIGNAL(canvasResourceChanged(int,QVariant)),
            this, SLOT(canvasResourceChanged(int,QVariant)));


    connect(m_canvas->viewManager()->mainWindow(), SIGNAL(themeChanged()), m_presetChooser, SLOT(slotThemeChanged()), Qt::UniqueConnection);
    m_presetChooser->slotThemeChanged();

    canvasResourceChanged(KoCanvasResource::CurrentPaintOpPreset);
}

void PresetDockerDock::unsetCanvas()
{
    if (m_canvas) {
        m_canvas->disconnectCanvasObserver(this);
        if (m_canvas->viewManager()) {
            m_presetChooser->disconnect(m_canvas->viewManager()->paintOpBox());
        }
    }
    m_canvas = nullptr;
    setEnabled(false);
}

void PresetDockerDock::showEvent(QShowEvent *event)
{
    QDockWidget::showEvent(event);
    slotKrimbleSync();
}

void PresetDockerDock::canvasResourceChanged(int key, const QVariant &)
{
    if (!m_canvas || !m_canvas->resourceManager()) return;

    if (key == KoCanvasResource::CurrentPaintOpPreset) {
        auto *resources = m_canvas->resourceManager();
        const KisPaintOpPresetSP preset = resources->resource(KoCanvasResource::CurrentPaintOpPreset).value<KisPaintOpPresetSP>();
        if (preset) m_presetChooser->canvasResourceChanged(preset);
    }

    if (key == KoCanvasResource::CurrentPaintOpPreset || key == KoCanvasResource::Size
        || key == KoCanvasResource::Opacity || key == KoCanvasResource::Flow) {
        slotKrimbleSync();
    }
}
