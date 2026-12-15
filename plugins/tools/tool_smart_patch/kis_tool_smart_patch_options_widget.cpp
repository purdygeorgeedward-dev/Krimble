/*
 *  SPDX-FileCopyrightText: 2017 Eugene Ingerman
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "kis_tool_smart_patch_options_widget.h"

#include "ui_kis_tool_smart_patch_options_widget.h"

#include <KoColorSpaceRegistry.h>
#include "KisPaletteModel.h"

#include "kis_config.h"
#include <resources/KoColorSet.h>
#include "kis_canvas_resource_provider.h"

#include <QBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <klocalizedstring.h>
#include "krimble_fill.h"


struct KisToolSmartPatchOptionsWidget::Private {
    Private()
    {
    }

    Ui_KisToolSmartPatchOptionsWidget *ui {nullptr};

    int getPatchRadius(void)
    {
        return ui->patchRadius->value();
    }
    int getAccuracy(void)
    {
        return ui->accuracySlider->value();
    }
};

KisToolSmartPatchOptionsWidget::KisToolSmartPatchOptionsWidget(KisCanvasResourceProvider */*provider*/, QWidget *parent)
    : QWidget(parent),
      m_d(new Private)
{
    m_d->ui = new Ui_KisToolSmartPatchOptionsWidget();
    m_d->ui->setupUi(this);

    QLabel *methodLabel = new QLabel(i18n("Fill method:"), this);
    QComboBox *methodBox = new QComboBox(this);
    methodBox->addItem(i18n("Sharp: copies real pixels"), int(KrimbleFill::Sharp));
    methodBox->addItem(i18n("Smooth: blends (skin, sky)"), int(KrimbleFill::Smooth));
    methodBox->addItem(i18n("Classic: Krita's fill"), int(KrimbleFill::Classic));
    methodBox->setCurrentIndex(qMax(0, methodBox->findData(KrimbleFill::savedMethod())));
    m_d->ui->patchRadius->setMaximum(methodBox->currentData().toInt() == KrimbleFill::Sharp ? 5 : 8);
    m_d->ui->accuracySlider->setRange(0, 100);
    connect(methodBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, methodBox](int) {
        const int method = methodBox->currentData().toInt();
        m_d->ui->patchRadius->setMaximum(method == KrimbleFill::Sharp ? 5 : 8);
        KrimbleFill::saveMethod(method);
    });
    if (QBoxLayout *box = qobject_cast<QBoxLayout*>(layout())) {
        box->insertWidget(0, methodBox);
        box->insertWidget(0, methodLabel);
    }
}

KisToolSmartPatchOptionsWidget::~KisToolSmartPatchOptionsWidget()
{
    delete m_d->ui;
    m_d->ui = nullptr;
}

int KisToolSmartPatchOptionsWidget::getPatchRadius()
{
    return m_d->getPatchRadius();
}

int KisToolSmartPatchOptionsWidget::getAccuracy()
{
    return m_d->getAccuracy();
}

