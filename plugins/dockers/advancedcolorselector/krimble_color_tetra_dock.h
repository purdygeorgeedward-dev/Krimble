// SPDX-License-Identifier: GPL-2.0-or-later
// KRIMBLE 2026-12-07: the 3D color triangle panel. His words (Dec 6): "Do shape extras, then multi point gradient tool, then virtual screens
// (up to 4 depending on resources), then 3d color triangle." Back burner spec (Nov 21): "d4 (tetrahedron) color picker with 3D rotation:
// four corners hue, white, black and a chosen fourth color (mid-gray by default)."
//
// A four-cornered solid (a tetrahedron) whose corners are the chosen hue, white, black and a fourth color. Every spot on its faces is a
// blend of the three corners of that face. Tap or drag on a face to pick; drag outside the shape (or with Rotate on) to turn it.
// The picked spot is kept as a blend of the four corners, so it stays put when the shape turns, and changing the hue or the fourth
// corner changes the picked color with it.
#pragma once

#include <QDockWidget>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QQuaternion>
#include <QSignalBlocker>
#include <QSlider>
#include <QVBoxLayout>
#include <QVector3D>
#include <QtMath>
#include <array>
#include <functional>

#include "krimble_color_tetra.h"
#include <KoCanvasObserverBase.h>
#include <KoCanvasBase.h>
#include <KoCanvasResourceProvider.h>
#include <KoColor.h>
#include <KoColorSpaceRegistry.h>
#include <kis_canvas2.h>

class KrimbleColorTetraDock : public QDockWidget, public KoCanvasObserverBase
{
public:
    KrimbleColorTetraDock() : QDockWidget(QObject::tr("3D Color Triangle"))
    {
        auto *panel = new QWidget(this);
        auto *layout = new QVBoxLayout(panel);
        layout->setContentsMargins(3, 3, 3, 3);
        layout->setSpacing(3);

        m_tetra = new KrimbleColorTetra(panel);
        layout->addWidget(m_tetra, 1);

        auto *hueRow = new QHBoxLayout;
        hueRow->setSpacing(4);
        hueRow->addWidget(new QLabel(tr("Hue"), panel));
        auto *hue = new QSlider(Qt::Horizontal, panel);
        hue->setRange(0, 359);
        hue->setMinimumHeight(16);
        hueRow->addWidget(hue, 1);
        layout->addLayout(hueRow);

        auto *buttons = new QHBoxLayout;
        auto *rotate = new QPushButton(tr("Rotate"), panel);
        rotate->setCheckable(true);
        rotate->setToolTip(tr("Drag anywhere to turn the shape. Off: drag on a face to pick, outside it to turn."));
        auto *fourth = new QPushButton(tr("4th Corner"), panel);
        fourth->setToolTip(tr("The fourth corner becomes the foreground color"));
        auto *gray = new QPushButton(tr("Gray"), panel);
        gray->setToolTip(tr("The fourth corner goes back to mid-gray"));
        // for (QPushButton *b : {rotate, fourth, gray}) {
        //     b->setMinimumHeight(30);
        //     b->setMinimumWidth(0);
        //     buttons->addWidget(b);
        // }
        // 2026-12-07 9:35 PM MST ("Also, the 3d triangles buttons are getting squished." / "You can't let the buttons do that anywhere.
        // Buttons don't resize."): the buttons were allowed down to 30 tall and no width, so a small panel cut their words to a strip.
        // They now keep their own size; the triangle above gives up the room instead, and the panel can't get narrower than the row.
        buttons->addStretch(1);
        for (QPushButton *b : {rotate, fourth, gray}) {
            b->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
            buttons->addWidget(b);
        }
        buttons->addStretch(1);
        layout->addLayout(buttons);
        setWidget(panel);

        connect(hue, &QSlider::valueChanged, this, [this](int v) { m_tetra->setHue(v / 360.0); });
        // 2026-12-07 3:38 PM MST (1.0.91 list 3: "put on a black background with a color wheel circle behind it."): a touch on the ring moves the Hue slider too
        m_tetra->onHue = [hue](qreal h) { QSignalBlocker block(hue); hue->setValue(qBound(0, qRound(h * 360.0), 359)); };
        connect(rotate, &QPushButton::toggled, this, [this](bool on) { m_tetra->setRotateOnly(on); });
        connect(fourth, &QPushButton::clicked, this, [this]() {
            if (!m_canvas || !m_canvas->resourceManager()) return;
            m_settingFourth = true;
            m_tetra->setFourth(m_canvas->resourceManager()->foregroundColor().toQColor());
            m_settingFourth = false;
        });
        connect(gray, &QPushButton::clicked, this, [this]() { m_tetra->setFourth(QColor(128, 128, 128)); });
        m_tetra->onPick = [this](const QColor &c) {
            if (m_settingFourth) return;   // taking the foreground as the fourth corner does not change the foreground
            if (m_canvas && m_canvas->resourceManager() && c.isValid())
                m_canvas->resourceManager()->setForegroundColor(KoColor(c, KoColorSpaceRegistry::instance()->rgb8()));
        };
    }

    QString observerName() override { return QStringLiteral("KrimbleColorTetraDock"); }
    void setCanvas(KoCanvasBase *canvas) override
    {
        setEnabled(canvas != nullptr);
        m_canvas = dynamic_cast<KisCanvas2 *>(canvas);
    }
    void unsetCanvas() override { m_canvas = nullptr; setEnabled(false); }

private:
    QPointer<KisCanvas2> m_canvas;
    KrimbleColorTetra *m_tetra {nullptr};
    bool m_settingFourth {false};
};
