/*
 *  kis_tool_line.h - part of Krayon
 *
 *  SPDX-FileCopyrightText: 2000 John Califf <jcaliff@comuzone.net>
 *  SPDX-FileCopyrightText: 2002 Patrick Julien <freak@codepimps.org>
 *  SPDX-FileCopyrightText: 2004 Boudewijn Rempt <boud@valdyas.org>
 *  SPDX-FileCopyrightText: 2004 Adrian Page <adrian@pagenet.plus.com>
 *  SPDX-FileCopyrightText: 2021 L. E. Segovia <amy@amyspark.me>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef KIS_TOOL_GRADIENT_H_
#define KIS_TOOL_GRADIENT_H_

#include <QKeySequence>
#include <QPointer>

#include <KisToolPaintFactoryBase.h>

#include <kis_tool_paint.h>
#include <kis_global.h>
#include <kis_types.h>
#include <kis_gradient_painter.h>
#include <flake/kis_node_shape.h>
#include <kis_icon.h>
#include <kconfig.h>
#include <kconfiggroup.h>
#include <QColor>    // 2026-12-06: multi-point gradient (Krimble)
#include <QVector>
#include <QImage>


class QLabel;
class QPoint;
class QWidget;
class QCheckBox;
class KComboBox;
class KisDoubleSliderSpinBox;
class QPushButton;

class KisToolGradient : public KisToolPaint
{

    Q_OBJECT

public:
    KisToolGradient(KoCanvasBase * canvas);
    ~KisToolGradient() override;

    void beginPrimaryAction(KoPointerEvent *event) override;
    void continuePrimaryAction(KoPointerEvent *event) override;
    void endPrimaryAction(KoPointerEvent *event) override;

    void paint(QPainter &painter, const KoViewConverter &converter) override;

    QWidget* createOptionWidget() override;

    // 2026-12-06 10:45 PM MST (George: "Do shape extras, then multi point gradient tool, ..."; Nov 21: "tap to place control
    // points; the tool fills between them with a gradient from chosen colors, linear or in many directions; each is a vector
    // object whose points can be moved"): Enter applies the points, Escape clears them
    void requestStrokeEnd() override;
    void requestStrokeCancellation() override;

    // one control point: where it is (image pixels) and its color
    struct KrimbleGradientPoint {
        QPointF pos;
        QColor color;
    };

public Q_SLOTS:
    void activate(const QSet<KoShape*> &shapes) override;
private Q_SLOTS:
    void slotSetShape(int);
    void slotSetRepeat(int);
    void slotSetReverse(bool);
    void slotSetDither(bool);
    void slotSetAntiAliasThreshold(qreal);
protected Q_SLOTS:
    void resetCursorStyle() override;

private Q_SLOTS:

    void areaDone(const QRect & rc) {
        currentNode()->setDirty(rc); // Starts computing the projection for the area we've done.

    }

private:

    void paintLine(QPainter& gc);
    void updateGuideline();

    QPointF straightLine(QPointF point);

    // 2026-12-06: the multi-point gradient. Two new Shape entries: "Multi-point Path" (the colors run from point to point
    // in the order they were placed, along the line through them) and "Multi-point Spread" (every point's color spreads
    // out in all directions and blends with the others). Each tap adds a point in the foreground color; a point can be
    // dragged; picking a color while a point is selected recolors it. Nothing is painted until Apply (or Enter).
    int krimbleMultiMode() const;   // 0: off, 1: path, 2: spread
    int krimblePointAt(const QPointF &imagePos) const;
    void krimbleUpdatePoints();
    void krimbleApply();
    void krimbleClear();
    void krimbleRemoveSelected();
    void krimbleUpdateButtons();
    QVector<KrimbleGradientPoint> m_krimblePoints;
    int m_krimbleSelected {-1};
    bool m_krimbleDragging {false};
    int m_krimbleShapeIndex {0};
    QRectF m_krimbleLastArea;
    QPointer<QWidget> m_krimblePresetChooser;
    QPointer<QWidget> m_krimbleActionRow;
    QPointer<QPushButton> m_krimbleApplyButton;
    QPointer<QPushButton> m_krimbleRemoveButton;
    QPointer<QPushButton> m_krimbleClearButton;

    QPointF m_startPos;
    QPointF m_endPos;

    KisGradientPainter::enumGradientShape m_shape;
    KisGradientPainter::enumGradientRepeat m_repeat;

    bool m_dither {false};
    bool m_reverse {false};
    double m_antiAliasThreshold {0.0};

    QPointer<QLabel> m_lbShape;
    QPointer<QLabel> m_lbRepeat;
    QPointer<QCheckBox> m_ckDither;
    QPointer<QCheckBox> m_ckReverse;
    QPointer<KComboBox> m_cmbShape;
    QPointer<KComboBox> m_cmbRepeat;
    QPointer<QLabel> m_lbAntiAliasThreshold;
    QPointer<KisDoubleSliderSpinBox> m_slAntiAliasThreshold;
    KConfigGroup m_configGroup;
};

class KisToolGradientFactory : public KisToolPaintFactoryBase
{

public:
    KisToolGradientFactory()
            : KisToolPaintFactoryBase("KritaFill/KisToolGradient") {
        setToolTip(i18n("Gradient Tool"));
        setSection(ToolBoxSection::PSOrder);
        setIconName(koIconNameCStr("krita_tool_gradient"));
        setShortcut(QKeySequence(Qt::Key_G));
        setPriority(1);
        setToolBoxPriority(130);
        setActivationShapeId(KRITA_TOOL_ACTIVATION_ID);
    }

    ~KisToolGradientFactory() override {}

    KoToolBase * createTool(KoCanvasBase *canvas) override {
        return  new KisToolGradient(canvas);
    }

};

#endif //KIS_TOOL_GRADIENT_H_

