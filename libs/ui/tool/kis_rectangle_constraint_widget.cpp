/*
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "kis_rectangle_constraint_widget.h"
#include "kis_tool_rectangle_base.h"
#ifdef Q_OS_ANDROID
#include "../krimble/KrimbleNumericInput.h"
#endif

#include <kis_icon.h>
#include "kis_aspect_ratio_locker.h"
#include "kis_signals_blocker.h"
#include <KConfigGroup>
#include <KSharedConfig>
#include <QPainter>
#include <QPainterPath>

class KisRectangleCornerPreview : public QWidget
{
public:
    explicit KisRectangleCornerPreview(QWidget *parent) : QWidget(parent)
    {
        setFixedHeight(42);
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

    void setRadii(qreal rx, qreal ry)
    {
        m_rx = rx;
        m_ry = ry;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QRectF sample = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        painter.setPen(palette().mid().color());
        painter.setBrush(palette().base());
        painter.drawRoundedRect(sample, 4, 4);

        const QRectF area = sample.adjusted(8, 5, -8, -5);
        if (area.isEmpty()) return;
        const qreal scale = qMin(area.width() / qMax<qreal>(42, m_rx + 10),
                                 area.height() / qMax<qreal>(42, m_ry + 10));
        const qreal x = area.left();
        const qreal y = area.top();
        QPainterPath corner;
        corner.moveTo(area.right(), y);
        if (m_rx > 0 && m_ry > 0) {
            corner.arcTo(QRectF(x, y, 2 * m_rx * scale, 2 * m_ry * scale), 90, 90);
        } else {
            corner.lineTo(x, y);
        }
        corner.lineTo(x, area.bottom());
        painter.setPen(QPen(palette().text().color(), 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(corner);
    }

private:
    qreal m_rx {0};
    qreal m_ry {0};
};

KisRectangleConstraintWidget::KisRectangleConstraintWidget(QWidget *parent, KisToolRectangleBase *tool, bool showRoundCornersGUI)
    : QWidget(parent)
{
    m_tool = tool;

    setupUi(this);

#ifdef Q_OS_ANDROID
    // Apply numeric keyboard and menu/handle suppression before the first tap.
    KrimbleNumericInput::configure(intWidth);
    KrimbleNumericInput::configure(intHeight);
    KrimbleNumericInput::configure(doubleRatio);
    KrimbleNumericInput::configure(intRoundCornersX);
    KrimbleNumericInput::configure(intRoundCornersY);
#endif

    if (showRoundCornersGUI) {
        m_cornerPreview = new KisRectangleCornerPreview(this);
        m_cornerPreview->setAccessibleName(tr("Corner curve preview"));
        verticalLayout_2->addWidget(m_cornerPreview);
    }

    connect(lockWidthButton, SIGNAL(toggled(bool)), this, SLOT(inputsChanged()));
    connect(lockHeightButton, SIGNAL(toggled(bool)), this, SLOT(inputsChanged()));
    connect(lockRatioButton, SIGNAL(toggled(bool)), this, SLOT(inputsChanged()));

    QIcon lockedIcon = KisIconUtils::loadIcon("locked");
    QIcon unlockedIcon = KisIconUtils::loadIcon("unlocked");
    lockWidthButton->setIcon(lockWidthButton->isChecked() ? lockedIcon : unlockedIcon);
    lockHeightButton->setIcon(lockHeightButton->isChecked() ? lockedIcon : unlockedIcon);
    lockRatioButton->setIcon(lockRatioButton->isChecked() ? lockedIcon : unlockedIcon);

    connect(intWidth,  SIGNAL(valueChanged(int)), this, SLOT(inputWidthChanged()));
    connect(intHeight, SIGNAL(valueChanged(int)), this, SLOT(inputHeightChanged()));
    connect(doubleRatio, SIGNAL(valueChanged(double)), this, SLOT(inputRatioChanged()));

    connect(this, SIGNAL(constraintsChanged(bool,bool,bool,float,float,float)), m_tool, SLOT(constraintsChanged(bool,bool,bool,float,float,float)));
    connect(m_tool, SIGNAL(rectangleChanged(QRectF)), this, SLOT(rectangleChanged(QRectF)));

    m_cornersAspectLocker = new KisAspectRatioLocker(this);
    m_cornersAspectLocker->connectSpinBoxes(intRoundCornersX, intRoundCornersY, cornersAspectButton);

    connect(m_cornersAspectLocker, SIGNAL(sliderValueChanged()), SLOT(slotRoundCornersChanged()));
    connect(m_cornersAspectLocker, SIGNAL(aspectButtonChanged()), SLOT(slotRoundCornersAspectLockChanged()));

    connect(m_tool, SIGNAL(sigRequestReloadConfig()), SLOT(slotReloadConfig()));
    slotReloadConfig();

    if (!showRoundCornersGUI) {
        intRoundCornersX->setVisible(false);
        intRoundCornersY->setVisible(false);
        cornersAspectButton->setVisible(false);
    }
}

// On Android the lock buttons are explicit: a step in a numeric readout does not lock the shape.
void KisRectangleConstraintWidget::inputWidthChanged()
{
#ifndef Q_OS_ANDROID
    lockWidthButton->setChecked(true);
#endif
    inputsChanged();
}

void KisRectangleConstraintWidget::inputHeightChanged()
{
#ifndef Q_OS_ANDROID
    lockHeightButton->setChecked(true);
#endif
    inputsChanged();
}

void KisRectangleConstraintWidget::inputRatioChanged()
{
#ifndef Q_OS_ANDROID
    lockRatioButton->setChecked(true);
#endif
    inputsChanged();
}

void KisRectangleConstraintWidget::inputsChanged()
{
    Q_EMIT constraintsChanged(
        lockRatioButton->isChecked(),
        lockWidthButton->isChecked(),
        lockHeightButton->isChecked(),
        doubleRatio->value(),
        intWidth->value(),
        intHeight->value()
                );
    QIcon lockedIcon = KisIconUtils::loadIcon("locked");
    QIcon unlockedIcon = KisIconUtils::loadIcon("unlocked");
    lockWidthButton->setIcon(lockWidthButton->isChecked() ? lockedIcon : unlockedIcon);
    lockHeightButton->setIcon(lockHeightButton->isChecked() ? lockedIcon : unlockedIcon);
    lockRatioButton->setIcon(lockRatioButton->isChecked() ? lockedIcon : unlockedIcon);
    updateCornerPreview();
}

void KisRectangleConstraintWidget::updateCornerPreview()
{
    if (!m_cornerPreview) return;
    qreal rx = intRoundCornersX->value();
    qreal ry = intRoundCornersY->value();
    if (intWidth->value() > 0) rx = qMin(rx, intWidth->value() / 2.0);
    if (intHeight->value() > 0) ry = qMin(ry, intHeight->value() / 2.0);
    m_cornerPreview->setRadii(rx, ry);
}

void KisRectangleConstraintWidget::slotRoundCornersChanged()
{
    m_tool->roundCornersChanged(intRoundCornersX->value(), intRoundCornersY->value());
    updateCornerPreview();

    KConfigGroup cfg = KSharedConfig::openConfig()->group(m_tool->toolId());
    cfg.writeEntry("roundCornersX", intRoundCornersX->value());
    cfg.writeEntry("roundCornersY", intRoundCornersY->value());
}

void KisRectangleConstraintWidget::slotRoundCornersAspectLockChanged()
{
    KConfigGroup cfg = KSharedConfig::openConfig()->group(m_tool->toolId());
    cfg.writeEntry("roundCornersAspectLocked", cornersAspectButton->keepAspectRatio());
}

void KisRectangleConstraintWidget::slotReloadConfig()
{
    KConfigGroup cfg = KSharedConfig::openConfig()->group(m_tool->toolId());

    {
        KisSignalsBlocker b(intRoundCornersX, intRoundCornersY, cornersAspectButton);
        intRoundCornersX->setValue(cfg.readEntry("roundCornersX", 0));
        intRoundCornersY->setValue(cfg.readEntry("roundCornersY", 0));
        cornersAspectButton->setKeepAspectRatio(cfg.readEntry("roundCornersAspectLocked", true));
        m_cornersAspectLocker->updateAspect();
    }

    slotRoundCornersChanged();
}

void KisRectangleConstraintWidget::rectangleChanged(const QRectF &rect) 
{
    intWidth->blockSignals(true);
    intHeight->blockSignals(true);
    doubleRatio->blockSignals(true);

    if (!lockWidthButton->isChecked()) intWidth->setValue(rect.width());
    if (!lockHeightButton->isChecked()) intHeight->setValue(rect.height());

    if (!lockRatioButton->isChecked() && !(rect.width() == 0 && rect.height() == 0)) {
        doubleRatio->setValue(fabs(rect.width()) / fabs(rect.height()));
    }

    intWidth->blockSignals(false);
    intHeight->blockSignals(false);
    doubleRatio->blockSignals(false);
    updateCornerPreview();
}
