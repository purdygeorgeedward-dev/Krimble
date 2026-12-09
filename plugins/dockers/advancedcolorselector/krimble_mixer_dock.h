// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "krimble_color_palettes.h"
#include "krimble_mixer_pad.h"

#include <QButtonGroup>
#include <QDockWidget>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

#include <KoCanvasBase.h>
#include <KoCanvasObserverBase.h>
#include <KoCanvasResourceProvider.h>
#include <KoColor.h>
#include <KoColorSpaceRegistry.h>

class KrimbleMixerDock : public QDockWidget, public KoCanvasObserverBase
{
public:
    KrimbleMixerDock() : QDockWidget(tr("Mixer"))
    {
        auto *panel = new QWidget(this);
        panel->setStyleSheet(QStringLiteral(
            "QPushButton { padding: 3px 5px; }"
            "QPushButton:checked { color: palette(highlighted-text); background: palette(highlight); }"));
        auto *layout = new QVBoxLayout(panel);
        layout->setContentsMargins(5, 5, 5, 5);
        layout->setSpacing(4);
        m_pad = new KrimbleMixerPad(panel);

        using Mode = KrimbleMixerPad::Mode;
        auto *tools = new QHBoxLayout;
        tools->setSpacing(3);
        auto *modeButtons = new QButtonGroup(panel);
        auto addMode = [&](Mode mode, const QString &name, const QString &tooltip) {
            auto *button = new QPushButton(name, panel);
            button->setCheckable(true);
            button->setChecked(mode == Mode::Paint);
            button->setMinimumHeight(32);
            button->setToolTip(tooltip);
            modeButtons->addButton(button);
            tools->addWidget(button);
            connect(button, &QPushButton::clicked, m_pad, [this, mode] { m_pad->setMode(mode); });
        };
        addMode(Mode::Paint, tr("Paint"), tr("Paint with the foreground color"));
        addMode(Mode::Blend, tr("Blend"), tr("Start on painted color and drag to blend it with nearby paint"));
        addMode(Mode::Sample, tr("Sample"), tr("Pick a foreground color from the pad"));
        addMode(Mode::Move, tr("Move"), tr("Pan around the pad"));
        layout->addLayout(tools);
        layout->addWidget(m_pad, 1);

        auto *controls = new QGridLayout;
        auto addControl = [&](int row, const QString &label, const QString &unit, int start,
                              void (KrimbleMixerPad::*setValue)(int)) {
            auto *slider = new QSlider(Qt::Horizontal, panel);
            slider->setAccessibleName(label);
            slider->setRange(1, 100);
            slider->setValue(start);
            auto *number = new QSpinBox(panel);
            number->setAccessibleName(label);
            number->setRange(1, 100);
            number->setSuffix(unit);
            number->setValue(start);
            controls->addWidget(new QLabel(label, panel), row, 0);
            controls->addWidget(slider, row, 1);
            controls->addWidget(number, row, 2);
            connect(slider, &QSlider::valueChanged, number, &QSpinBox::setValue);
            connect(number, qOverload<int>(&QSpinBox::valueChanged), slider, &QSlider::setValue);
            connect(number, qOverload<int>(&QSpinBox::valueChanged), m_pad, setValue);
        };
        addControl(0, tr("Size"), tr(" px"), 24, &KrimbleMixerPad::setBrushSize);
        addControl(1, tr("Opacity"), QStringLiteral("%"), 100, &KrimbleMixerPad::setOpacity);
        controls->setColumnStretch(1, 1);
        layout->addLayout(controls);

        auto *actions = new QHBoxLayout;
        actions->setSpacing(3);
        auto *undo = new QPushButton(tr("Undo"), panel);
        auto *redo = new QPushButton(tr("Redo"), panel);
        auto *clear = new QPushButton(tr("Clear"), panel);
        auto *addColor = new QPushButton(tr("+ Color"), panel);
        addColor->setToolTip(tr("Save the foreground color to the palette"));
        for (auto *button : {undo, redo, clear, addColor}) {
            button->setMinimumHeight(32);
            actions->addWidget(button);
        }
        layout->addLayout(actions);

        auto *scroll = new QScrollArea(this);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidget(panel);
        setWidget(scroll);

        undo->setEnabled(false);
        redo->setEnabled(false);
        connect(undo, &QPushButton::clicked, m_pad, &KrimbleMixerPad::undo);
        connect(redo, &QPushButton::clicked, m_pad, &KrimbleMixerPad::redo);
        connect(clear, &QPushButton::clicked, m_pad, &KrimbleMixerPad::clearPad);
        connect(addColor, &QPushButton::clicked, this, [this] {
            KrimblePaletteStore::addColor(m_pad->color());
        });
        m_pad->onHistoryChanged = [undo, redo](bool canUndo, bool canRedo) {
            undo->setEnabled(canUndo);
            redo->setEnabled(canRedo);
        };
        m_pad->onSample = [this](const QColor &color) {
            m_pad->setColor(color);
            if (m_resources) {
                m_resources->setForegroundColor(KoColor(color, KoColorSpaceRegistry::instance()->rgb8()));
            }
        };
    }

    QString observerName() override { return QStringLiteral("KrimbleMixerDock"); }

    void setCanvas(KoCanvasBase *canvas) override
    {
        unsetCanvas();
        m_resources = canvas ? canvas->resourceManager() : nullptr;
        if (!m_resources) return;
        m_pad->setColor(m_resources->foregroundColor().toQColor());
        m_foregroundConnection = connect(m_resources.data(), &KoCanvasResourceProvider::canvasResourceChanged, this,
                                        [this](int key, const QVariant &value) {
            if (key == KoCanvasResource::ForegroundColor) m_pad->setColor(value.value<KoColor>().toQColor());
        });
    }

    void unsetCanvas() override
    {
        disconnect(m_foregroundConnection);
        m_resources = nullptr;
    }

private:
    QPointer<KoCanvasResourceProvider> m_resources;
    QMetaObject::Connection m_foregroundConnection;
    KrimbleMixerPad *m_pad;
};
