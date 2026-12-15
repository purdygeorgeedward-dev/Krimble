/*
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "content_aware_fill_plugin.h"

#include <kpluginfactory.h>

#include <klocalizedstring.h>
#include <kundo2magicstring.h>
#include <KisViewManager.h>
#include <kis_image.h>
#include <kis_node.h>
#include <kis_selection.h>
#include <kis_pixel_selection.h>
#include <kis_action.h>
#include <kis_processing_applicator.h>
#include <QDialog>
#include <QDialogButtonBox>
#include <QComboBox>
#include <QSpinBox>
#include <QFormLayout>
#include <KSharedConfig>
#include <KConfigGroup>
#include <QIcon>
#include <commands_new/kis_transaction_based_command.h>
#include <kis_transaction.h>
#include <KisCursorOverrideLock.h>

#include <kis_paint_device.h>
#include <kis_image.h>
#include <KoColorSpace.h>
#include <KoColorSpaceRegistry.h>
#include <kis_iterator_ng.h>
#include <QImage>
#include <QRect>
#include <vector>
#include <cstring>

#include "krimble_inpaint.h"
#include "krimble_fill.h"

// Declared in kis_inpaint.cpp -- compiled into this plugin module
// separately from kritatoolSmartPatch's own copy (see CMakeLists.txt);
// each is an independent shared library, so this is a normal, safe
// duplication, not an ODR violation.
QRect patchImage(KisPaintDeviceSP imageDev, KisPaintDeviceSP maskDev, int radius, int accuracy, KisSelectionSP selection);

namespace {


class ContentAwareFillCommand : public KisTransactionBasedCommand
{
public:
    ContentAwareFillCommand(KisPaintDeviceSP maskDev, KisPaintDeviceSP imageDev, int accuracy, int patchRadius, int method, KisSelectionSP selection, KisImageSP image)
        : m_maskDev(maskDev), m_imageDev(imageDev), m_accuracy(accuracy), m_patchRadius(patchRadius), m_method(method), m_selection(selection), m_image(image)
    {
    }

    KUndo2Command *paint() override
    {
        KisTransaction transaction(m_imageDev);
        if (m_method == KrimbleFill::Classic) {
            patchImage(m_imageDev, m_maskDev, m_patchRadius, m_accuracy, m_selection);
        } else {
            KrimbleFill::fill(m_imageDev, m_maskDev, m_image->bounds(), m_method, m_patchRadius, m_accuracy);
        }
        return transaction.endAndTake();
    }

private:
    KisPaintDeviceSP m_maskDev, m_imageDev;
    int m_accuracy, m_patchRadius, m_method;
    KisSelectionSP m_selection;
    KisImageSP m_image;
};

}

K_PLUGIN_FACTORY_WITH_JSON(ContentAwareFillPluginFactory, "contentawarefill.json", registerPlugin<ContentAwareFillPlugin>();)

ContentAwareFillPlugin::ContentAwareFillPlugin(QObject *parent, const QVariantList &)
    : KisActionPlugin(parent)
{
    KisAction *action = createAction("content_aware_fill");
    connect(action, SIGNAL(triggered()), this, SLOT(slotContentAwareFill()));
}

ContentAwareFillPlugin::~ContentAwareFillPlugin()
{
}

void ContentAwareFillPlugin::slotContentAwareFill()
{
    KisImageSP image = viewManager()->image();
    if (!image) return;

    KisNodeSP node = viewManager()->activeNode();
    if (!node || !node->paintDevice()) return;

    KisSelectionSP selection = viewManager()->selection();
    if (!selection) {
        viewManager()->showFloatingMessage(i18n("Content-Aware Fill: select the area to fill first"), QIcon());
        return;
    }

    KConfigGroup settings = KSharedConfig::openConfig()->group("KrimbleContentAwareFillDialog");
    QDialog dialog(viewManager()->mainWindowAsQWidget());
    dialog.setWindowTitle(i18n("Content-Aware Fill"));
    QFormLayout *form = new QFormLayout(&dialog);
    QComboBox *methodBox = new QComboBox(&dialog);
    methodBox->addItem(i18n("Sharp: copies real pixels"), int(KrimbleFill::Sharp));
    methodBox->addItem(i18n("Smooth: blends (skin, sky)"), int(KrimbleFill::Smooth));
    methodBox->addItem(i18n("Classic: Krita's fill"), int(KrimbleFill::Classic));
    methodBox->setCurrentIndex(qMax(0, methodBox->findData(settings.readEntry("method", int(KrimbleFill::Sharp)))));
    QSpinBox *radiusBox = new QSpinBox(&dialog);
    radiusBox->setRange(2, methodBox->currentData().toInt() == KrimbleFill::Sharp ? 5 : 8);
    radiusBox->setValue(settings.readEntry("radius", 4));
    radiusBox->setSuffix(i18n(" px"));
    connect(methodBox, QOverload<int>::of(&QComboBox::currentIndexChanged), &dialog, [methodBox, radiusBox](int) {
        radiusBox->setMaximum(methodBox->currentData().toInt() == KrimbleFill::Sharp ? 5 : 8);
    });
    QSpinBox *accuracyBox = new QSpinBox(&dialog);
    accuracyBox->setRange(0, 100);
    accuracyBox->setValue(settings.readEntry("accuracy", 50));
    accuracyBox->setSuffix(i18n("%"));
    accuracyBox->setToolTip(i18n("Higher accuracy searches a larger surrounding area when memory permits."));
    form->addRow(i18n("Method:"), methodBox);
    form->addRow(i18n("Patch radius:"), radiusBox);
    form->addRow(i18n("Accuracy:"), accuracyBox);
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    const int method = methodBox->currentData().toInt();
    const int patchRadius = radiusBox->value();
    const int accuracy = accuracyBox->value();
    settings.writeEntry("method", method);
    settings.writeEntry("radius", patchRadius);
    settings.writeEntry("accuracy", accuracy);
    settings.sync();

    if (viewManager()->image() != image || viewManager()->activeNode() != node) return;
    selection = viewManager()->selection();
    if (!selection) return;
    KisCursorOverrideLock cursorLock(Qt::WaitCursor);
    if (!viewManager()->blockUntilOperationsFinished(image)) {
        viewManager()->showFloatingMessage(i18n("Content-Aware Fill: the picture is busy, try again"), QIcon());
        return;
    }
    viewManager()->showFloatingMessage(i18n("Content-Aware Fill: working..."), QIcon());
    KisPaintDeviceSP maskDev = selection->projection();

    KisProcessingApplicator applicator(image, node, KisProcessingApplicator::NONE,
                                        KisImageSignalVector(), kundo2_i18n("Content-Aware Fill"));

    applicator.applyCommand(new ContentAwareFillCommand(maskDev, node->paintDevice(), accuracy, patchRadius, method, selection, image),
                             KisStrokeJobData::BARRIER, KisStrokeJobData::EXCLUSIVE);

    applicator.end();
    image->waitForDone();
    if (method != KrimbleFill::Classic) {
        const QString status = KrimbleFill::lastStatus();
        if (!status.endsWith(QLatin1String("engine"))) {
            viewManager()->showFloatingMessage(i18n("Content-Aware Fill: %1", status.isEmpty() ? i18n("could not fill") : status), QIcon());
        }
    }
}

#include "content_aware_fill_plugin.moc"
