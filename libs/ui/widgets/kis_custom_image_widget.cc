/*
 * SPDX-FileCopyrightText: 2005 Thomas Zander <zander@kde.org>
 * SPDX-FileCopyrightText: 2005 C. Boemann <cbo@boemann.dk>
 * SPDX-FileCopyrightText: 2007 Boudewijn Rempt <boud@valdyas.org>
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "widgets/kis_custom_image_widget.h"

#include <QMimeData>
#include <QFormLayout>
#include <QSlider>
#include <QApplication>
#include <QScreen>
#include <QGuiApplication>
#include <QDialogButtonBox>
#include <QFile>
#include <QSpacerItem>

#include <QMessageBox>
#include <QInputDialog>
#include <QResizeEvent>
#include <QShowEvent>
#include <KoResourcePaths.h>

#include <KFormat>
#include <kstandardguiitem.h>

#include <kis_debug.h>

#include <kis_icon.h>
#include <KoCompositeOp.h>
#include <KoColorProfile.h>
#include <KoColorSpace.h>
#include <KoID.h>
#include <KoColor.h>
#include <KoUnit.h>
#include <KoColorModelStandardIds.h>

#include <kis_fill_painter.h>
#include <kis_image.h>
#include <kis_layer.h>
#include <kis_group_layer.h>
#include <kis_paint_layer.h>
#include <kis_paint_device.h>
#include <kis_painter.h>

#include "kis_config.h"
#include "KisPart.h"
#include "KisDocument.h"
#include "widgets/kis_cmb_idlist.h"
#include <KisSpinBoxI18nHelper.h>
#include <KisSqueezedComboBox.h>
#include "kis_signals_blocker.h"

#ifdef Q_OS_ANDROID
#include <QPainter>
#include <QVBoxLayout>
#include <QMouseEvent>
#include <functional>
// Krimble 2026-12-06 4:39 AM MST (.90; on the New dialog: "What if we made collapsible sections?" then "Let's do the collapsing
// sections. It makes sense."): a section title with a triangle; a tap folds or opens the part under it.
class KrimbleSectionHeader : public QWidget
{
public:
    KrimbleSectionHeader(const QString &title, bool open, QWidget *parent) : QWidget(parent), m_title(title), m_open(open)
    {
        QFont f = font(); f.setBold(true); setFont(f);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setCursor(Qt::PointingHandCursor);
    }
    std::function<void(bool)> onToggle;
    QSize sizeHint() const override { return QSize(fontMetrics().horizontalAdvance(m_title) + fontMetrics().height() + 16, fontMetrics().height() + 14); }
    QSize minimumSizeHint() const override { return sizeHint(); }
protected:
    void mouseReleaseEvent(QMouseEvent *e) override
    {
        if (!rect().contains(e->pos())) return;
        m_open = !m_open;
        update();
        if (onToggle) onToggle(m_open);
    }
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const qreal h = fontMetrics().height() * 0.45;
        const QPointF c(4 + h * 0.6, height() / 2.0);
        QPolygonF tri;
        if (m_open) tri << QPointF(c.x() - h * 0.6, c.y() - h * 0.35) << QPointF(c.x() + h * 0.6, c.y() - h * 0.35) << QPointF(c.x(), c.y() + h * 0.45);
        else tri << QPointF(c.x() - h * 0.35, c.y() - h * 0.6) << QPointF(c.x() - h * 0.35, c.y() + h * 0.6) << QPointF(c.x() + h * 0.45, c.y());
        p.setPen(Qt::NoPen);
        p.setBrush(palette().color(QPalette::WindowText));
        p.drawPolygon(tri);
        p.setPen(palette().color(QPalette::WindowText));
        p.drawText(QRect(int(c.x() + h + 6), 0, width(), height()), Qt::AlignVCenter | Qt::AlignLeft, m_title);
    }
private:
    QString m_title;
    bool m_open;
};
#endif

static QString pixelsInchStr()
{
    static QString str = i18n("Pixels/Inch");
    return str;
}

static const QString pixelsCentimeterStr()
{
    static QString str = i18n("Pixels/Centimeter");
    return str;
}

KisCustomImageWidget::KisCustomImageWidget(QWidget* parent, qint32 defWidth, qint32 defHeight, double resolution, const QString& defColorModel, const QString& defColorDepth, const QString& defColorProfile, const QString& imageName)
    : WdgNewImage(parent)
{
    setObjectName("KisCustomImageWidget");
    m_openPane = qobject_cast<KisOpenPane*>(parent);
    Q_ASSERT(m_openPane);

#ifdef Q_OS_ANDROID
    doubleWidth->setMaximumWidth(72);
    doubleHeight->setMaximumWidth(72);
    doubleResolution->setMaximumWidth(72);
    cmbWidthUnit->setMaximumWidth(76);
    cmbHeightUnit->setMaximumWidth(76);
    cmbResolutionUnit->setMaximumWidth(76);
    {
        QScreen *screenForWidth = QGuiApplication::primaryScreen();
        const bool narrowScreen = screenForWidth && screenForWidth->availableGeometry().width() < 450;
        cmbPredefined->setMaximumWidth(narrowScreen ? 104 : 170);
        for (QComboBox *colorCombo : colorSpaceSelector->findChildren<QComboBox *>()) {
            colorCombo->setMaximumWidth(130);
        }
    }
    grpImage->setProperty("krimbleKeepRows", true);
    colorSpaceSelector->setProperty("krimbleKeepRows", true);
    newDialogConfirmationButtonBox->setProperty("krimbleKeepRows", true);
    if (QFormLayout *imageForm = qobject_cast<QFormLayout*>(grpImage->layout())) imageForm->setRowWrapPolicy(QFormLayout::DontWrapRows);
    if (QFormLayout *colorForm = qobject_cast<QFormLayout*>(colorSpaceSelector->layout())) colorForm->setRowWrapPolicy(QFormLayout::DontWrapRows);
    // Krimble 2026-12-06 4:39 AM MST (.90; "Let's do the collapsing sections. It makes sense."): the two tabs (Dimensions: Image Size
    // and Color; Content) become one column of sections that fold: Image Size open, Color and Content folded. The tabs are hidden.
    {
        QWidget *krimbleSections = new QWidget(this);
        krimbleSections->setObjectName(QStringLiteral("krimbleNewSections"));
        QVBoxLayout *krimbleColumn = new QVBoxLayout(krimbleSections);
        krimbleColumn->setContentsMargins(0, 0, 0, 0);
        krimbleColumn->setSpacing(2);
        tabWidget->removeTab(tabWidget->indexOf(tab_2));
        auto krimbleAddSection = [krimbleSections, krimbleColumn](const QString &title, QWidget *body, bool open) {
            KrimbleSectionHeader *head = new KrimbleSectionHeader(title, open, krimbleSections);
            body->setParent(krimbleSections);
            body->setVisible(open);
            head->onToggle = [body](bool on) { body->setVisible(on); };
            krimbleColumn->addWidget(head);
            krimbleColumn->addWidget(body);
        };
        grpImage->setTitle(QString());
        grpMode->setTitle(QString());
        krimbleAddSection(i18n("Image Size"), grpImage, true);
        krimbleAddSection(i18nc("Label of Color as color space in Create New Image dialogue", "Color"), grpMode, false);
        krimbleAddSection(i18n("Content"), tab_2, false);
        krimbleColumn->addStretch(1);
        if (QLayoutItem *krimbleOld = layout()->replaceWidget(tabWidget, krimbleSections)) delete krimbleOld;
        tabWidget->hide();
    }
#endif

    txtName->setText(imageName);
    m_widthUnit = KoUnit(KoUnit::Pixel, resolution);
    doubleWidth->setValue(defWidth);
    doubleWidth->setDecimals(0);
    m_width = m_widthUnit.fromUserValue(defWidth);
    cmbWidthUnit->addItems(KoUnit::listOfUnitNameForUi(KoUnit::ListAll));
    cmbWidthUnit->setCurrentIndex(m_widthUnit.indexInListForUi(KoUnit::ListAll));

    m_heightUnit = KoUnit(KoUnit::Pixel, resolution);
    doubleHeight->setValue(defHeight);
    doubleHeight->setDecimals(0);
    m_height = m_heightUnit.fromUserValue(defHeight);
    cmbHeightUnit->addItems(KoUnit::listOfUnitNameForUi(KoUnit::ListAll));
    cmbHeightUnit->setCurrentIndex(m_heightUnit.indexInListForUi(KoUnit::ListAll));

    cmbResolutionUnit->addItem(pixelsInchStr());
    cmbResolutionUnit->addItem(pixelsCentimeterStr());

    doubleResolution->setValue(72.0 * resolution);
    doubleResolution->setDecimals(2);

    grpClipboard->hide();

    sliderOpacity->setRange(0, 100, 0);
    sliderOpacity->setValue(100);
    KisSpinBoxI18nHelper::setText(sliderOpacity, i18nc("{n} is the number value, % is the percent sign", "{n}%"));

    connect(cmbPredefined, SIGNAL(activated(int)), SLOT(predefinedClicked(int)));
    connect(doubleResolution, SIGNAL(valueChanged(double)),
            this, SLOT(resolutionChanged(double)));
    connect(cmbWidthUnit, SIGNAL(activated(int)),
            this, SLOT(widthUnitChanged(int)));
    connect(doubleWidth, SIGNAL(valueChanged(double)),
            this, SLOT(widthChanged(double)));
    connect(cmbHeightUnit, SIGNAL(activated(int)),
            this, SLOT(heightUnitChanged(int)));
    connect(doubleHeight, SIGNAL(valueChanged(double)),
            this, SLOT(heightChanged(double)));
    connect(cmbResolutionUnit, SIGNAL(currentIndexChanged(int)),
            this, SLOT(resolutionUnitChanged()));


    // Create image
    newDialogConfirmationButtonBox->button(QDialogButtonBox::Ok)->setText(i18n("&Create"));
    newDialogConfirmationButtonBox->setStyleSheet(QStringLiteral("QDialogButtonBox { button-layout: 1; }"));
    setStyleSheet(QStringLiteral("QLineEdit, QAbstractSpinBox, QComboBox { border: 1px solid palette(mid); border-radius: 6px; }\n"
                                 "QGroupBox { border: 1px solid palette(mid); border-radius: 8px; }"));
    KGuiItem::assign(newDialogConfirmationButtonBox->button(QDialogButtonBox::Cancel), KStandardGuiItem::cancel());
    connect(newDialogConfirmationButtonBox, SIGNAL(accepted()), this, SLOT(createImage()));


    // Cancel Create image button
    connect(newDialogConfirmationButtonBox, SIGNAL(rejected()), m_openPane, SLOT(reject()));

    connect(bnOrientation, SIGNAL(clicked()), SLOT(switchWidthHeight()));

    connect(doubleWidth, SIGNAL(valueChanged(double)), this, SLOT(switchPortraitLandscape()));
    connect(doubleHeight, SIGNAL(valueChanged(double)), this, SLOT(switchPortraitLandscape()));
    bnSavePreset->setIcon(KisIconUtils::loadIcon("document-save"));
    connect(bnSavePreset, SIGNAL(clicked()), this, SLOT(saveAsPredefined()));
    // Krimble 2026-11-30 11:40 MST (.86, George: "The names should be farther from the icons. Let me see what it looks like as a
    // button with icon and name together." Then, on the preview: "The buttons are good."): Save and Orientation are buttons holding
    // their icon and their name, a wide gap between the two, outlined like Cancel and Create (KrimbleButtonStyle draws the outline).
    for (QToolButton *bn : {bnSavePreset, bnOrientation}) {
        bn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        bn->setAutoRaise(false);
        // 2026-12-05 4:25 PM MST (George: "If a button is very small, keep them small square beveled buttons. Don't convert to big
        // buttons."): Save and Orientation keep their names but go back to the old small square beveled button, not the big pill
        bn->setProperty("krimbleSmallButton", true);
    }
    bnSavePreset->setText(QStringLiteral("   ") + i18n("Save"));
    bnOrientation->setText(QStringLiteral("   ") + i18n("Orientation"));
    // 2026-12-01 (George: "Shrink buttons to fit content so we can shrink panels and windows to fit content so more content fits on
    // the tiny mobile screen. This is our basic design premise generally."): Save and Orientation were stretched to fill their grid
    // column, with empty room after the name; they now stay the size of their icon and name
    for (QToolButton *bn : {bnSavePreset, bnOrientation}) bn->setSizePolicy(QSizePolicy::Maximum, bn->sizePolicy().verticalPolicy());
    // 2026-12-01 (George: "Can we make the dialog leaner now?"): the preset list, Save and Orientation shared one row, the widest in
    // the dialog, so the dialog could not be narrower than the three side by side. Save and Orientation now sit on their own row under
    // the preset list
    gridLayout_5->removeWidget(widget_5);
    gridLayout_5->addWidget(widget_5, 1, 0, 1, 2);

    colorSpaceSelector->setCurrentColorModel(KoID(defColorModel));
    colorSpaceSelector->setCurrentColorDepth(KoID(defColorDepth));
    colorSpaceSelector->setCurrentProfile(defColorProfile);
    connect(colorSpaceSelector, SIGNAL(colorSpaceChanged(const KoColorSpace*)), this, SLOT(changeDocumentInfoLabel()));

    connect(colorSpaceSelector, SIGNAL(selectionChanged(bool)), newDialogConfirmationButtonBox->button(QDialogButtonBox::Ok), SLOT(setEnabled(bool)));


    KisConfig cfg(true);
    m_numLayers = cfg.numDefaultLayers();
    KoColor bcol(KoColorSpaceRegistry::instance()->rgb8());
    bcol.fromQColor(cfg.defaultBackgroundColor());
    cmbColor->setColor(bcol);
    setBackgroundOpacity(cfg.defaultBackgroundOpacity());

    KisConfig::BackgroundStyle bgStyle = cfg.defaultBackgroundStyle();

    if (bgStyle == KisConfig::RASTER_LAYER) {
      radioBackgroundAsRaster->setChecked(true);
    } else if (bgStyle == KisConfig::FILL_LAYER) {
      radioBackgroundAsFill->setChecked(true);
    } else {
      radioBackgroundAsProjection->setChecked(true);
    }

    fillPredefined();
    switchPortraitLandscape();

    changeDocumentInfoLabel();
}

void KisCustomImageWidget::resizeEvent(QResizeEvent *event)
{
    WdgNewImage::resizeEvent(event);
    krimbleUpdateStacking();
}

bool KisCustomImageWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize) krimbleUpdateStacking();
    return WdgNewImage::eventFilter(watched, event);
}

void KisCustomImageWidget::krimbleUpdateStacking()
{
    QWidget *visibleArea = parentWidget() ? parentWidget() : this;
    const QBoxLayout::Direction direction = visibleArea->width() < grpImage->sizeHint().width() + grpMode->sizeHint().width() + 24
            ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
    if (horizontalLayout_3->direction() != direction) horizontalLayout_3->setDirection(direction);
}

void KisCustomImageWidget::showEvent(QShowEvent *)
{
    if (parentWidget()) parentWidget()->installEventFilter(this);
    krimbleUpdateStacking();
    fillPredefined();
    newDialogConfirmationButtonBox->button(QDialogButtonBox::Ok)->setFocus();
    newDialogConfirmationButtonBox->button(QDialogButtonBox::Ok)->setEnabled(true);
}

KisCustomImageWidget::~KisCustomImageWidget()
{
    m_predefined.clear();
}

void KisCustomImageWidget::resolutionChanged(double res)
{  
    if (m_widthUnit.type() == KoUnit::Pixel) {
        m_widthUnit.setFactor(res / 72.0);
        m_width = m_widthUnit.fromUserValue(doubleWidth->value());
    }

    if (m_heightUnit.type() == KoUnit::Pixel) {
        m_heightUnit.setFactor(res / 72.0);
        m_height = m_heightUnit.fromUserValue(doubleHeight->value());
    }
    changeDocumentInfoLabel();
}

void KisCustomImageWidget::resolutionUnitChanged()
{
    qreal resolution = doubleResolution->value();

    if (cmbResolutionUnit->currentText() == pixelsInchStr()) {
        resolution = KoUnit::convertFromUnitToUnit(resolution, KoUnit(KoUnit::Inch), KoUnit(KoUnit::Centimeter));
    } else {
        resolution = KoUnit::convertFromUnitToUnit(resolution, KoUnit(KoUnit::Centimeter), KoUnit(KoUnit::Inch));
    }

    {
        KisSignalsBlocker b(doubleResolution);
        doubleResolution->setValue(resolution);
    }
}

void KisCustomImageWidget::widthUnitChanged(int index)
{
    doubleWidth->blockSignals(true);

    m_widthUnit = KoUnit::fromListForUi(index, KoUnit::ListAll);
    if (m_widthUnit.type() == KoUnit::Pixel) {
        doubleWidth->setDecimals(0);
        m_widthUnit.setFactor(doubleResolution->value() / 72.0);
    } else {
        doubleWidth->setDecimals(2);
    }

    doubleWidth->setValue(m_widthUnit.toUserValuePrecise(m_width));

    doubleWidth->blockSignals(false);
    changeDocumentInfoLabel();
}

void KisCustomImageWidget::widthChanged(double value)
{
    m_width = m_widthUnit.fromUserValue(value);
    changeDocumentInfoLabel();
}

void KisCustomImageWidget::heightUnitChanged(int index)
{
    doubleHeight->blockSignals(true);

    m_heightUnit = KoUnit::fromListForUi(index, KoUnit::ListAll);
    if (m_heightUnit.type() == KoUnit::Pixel) {
        doubleHeight->setDecimals(0);
        m_heightUnit.setFactor(doubleResolution->value() / 72.0);
    } else {
        doubleHeight->setDecimals(2);
    }

    doubleHeight->setValue(m_heightUnit.toUserValuePrecise(m_height));

    doubleHeight->blockSignals(false);
    changeDocumentInfoLabel();
}

void KisCustomImageWidget::heightChanged(double value)
{
    m_height = m_heightUnit.fromUserValue(value);
    changeDocumentInfoLabel();
}

void KisCustomImageWidget::createImage()
{
    newDialogConfirmationButtonBox->button(QDialogButtonBox::Ok)->setEnabled(false);
    KisDocument *doc = createNewImage();
    if (doc) {
        doc->setModified(false);
        Q_EMIT m_openPane->documentSelected(doc);
        m_openPane->accept();
    } else {
        newDialogConfirmationButtonBox->button(QDialogButtonBox::Ok)->setEnabled(true);
    }
}

KisDocument* KisCustomImageWidget::createNewImage()
{
    const KoColorSpace * cs = colorSpaceSelector->currentColorSpace();

    if (cs->colorModelId() == RGBAColorModelID &&
        cs->colorDepthId() == Integer8BitsColorDepthID) {

        const KoColorProfile *profile = cs->profile();

        if (profile->name().contains("linear") ||
            profile->name().contains("scRGB") ||
            profile->info().contains("linear") ||
            profile->info().contains("scRGB")) {

            int result =
                QMessageBox::warning(this,
                                     i18nc("@title:window", "Krita"),
                                     i18n("Linear gamma RGB color spaces are not supposed to be used "
                                          "in 8-bit integer modes. It is suggested to use 16-bit integer "
                                          "or any floating point colorspace for linear profiles.\n\n"
                                          "Press \"Ok\" to create a 8-bit integer linear RGB color space "
                                          "or \"Cancel\" to return to the settings dialog."),
                                     QMessageBox::Ok | QMessageBox::Cancel, QMessageBox::Cancel);

            if (result == QMessageBox::Cancel) {
                dbgKrita << "Model RGB8" << "NOT SUPPORTED";
                dbgKrita << ppVar(cs->name());
                dbgKrita << ppVar(cs->profile()->name());
                dbgKrita << ppVar(cs->profile()->info());
                return 0;
            }
        }
    }
    KisDocument *doc = static_cast<KisDocument*>(KisPart::instance()->createDocument());

    qint32 width, height;
    double resolution ;
    KIS_SAFE_ASSERT_RECOVER(cmbResolutionUnit->currentText() == pixelsInchStr() || cmbResolutionUnit->currentText() == pixelsCentimeterStr()) { resolution = 1.0; }
    if (cmbResolutionUnit->currentText() == pixelsInchStr()) {
        resolution = doubleResolution->value() / 72.0;  // internal resolution is in pixels per pt
    } else if (cmbResolutionUnit->currentText() == pixelsCentimeterStr()) {
        resolution = doubleResolution->value() / 28.34;
    } else {
        resolution = 1.0;
    }
    width = static_cast<qint32>(0.5  + KoUnit(KoUnit::Pixel, resolution).toUserValuePrecise(m_width));
    height = static_cast<qint32>(0.5 + KoUnit(KoUnit::Pixel, resolution).toUserValuePrecise(m_height));

    QColor qc = cmbColor->color().toQColor();
    qc.setAlpha(backgroundOpacity());
    KoColor bgColor(qc, cs);

    KisConfig::BackgroundStyle bgStyle = KisConfig::CANVAS_COLOR;
    if( radioBackgroundAsRaster->isChecked() ){
        bgStyle = KisConfig::RASTER_LAYER;
    } else if( radioBackgroundAsFill->isChecked() ){
        bgStyle = KisConfig::FILL_LAYER;
    }

    doc->newImage(txtName->text(), width, height, cs, bgColor, bgStyle, m_numLayers, QString(), resolution);

    KisConfig cfg(true);
    cfg.setDefaultBackgroundOpacity(backgroundOpacity());
    cfg.setDefaultBackgroundColor(cmbColor->color().toQColor());
    cfg.setDefaultBackgroundStyle(bgStyle);

    return doc;
}

void KisCustomImageWidget::setNumberOfLayers(int layers)
{
    m_numLayers = layers;
}

quint8 KisCustomImageWidget::backgroundOpacity() const
{
    qint32 opacity = sliderOpacity->value();

    if (!opacity)
        return 0;

    return (opacity * 255) / 100;
}

void KisCustomImageWidget::setBackgroundOpacity(quint8 value) {
  sliderOpacity->setValue((value * 100) / 255);
}

void KisCustomImageWidget::fillPredefined()
{
    cmbPredefined->clear();
    m_predefined.clear();

    cmbPredefined->addItem("");

    QStringList definitions = KoResourcePaths::findAllAssets("data", "predefined_image_sizes/*.predefinedimage", KoResourcePaths::Recursive);
    definitions.sort();

    if (!definitions.empty()) {

        Q_FOREACH (const QString &definition, definitions) {
            QFile f(definition);
            if (f.open(QIODevice::ReadOnly)) {
                QString xml = QString::fromUtf8(f.readAll());
                KisPropertiesConfigurationSP predefined = new KisPropertiesConfiguration;
                predefined->fromXML(xml);
                if (predefined->hasProperty("name")
                        && predefined->hasProperty("width")
                        && predefined->hasProperty("height")
                        && predefined->hasProperty("resolution")
                        && predefined->hasProperty("x-unit")
                        && predefined->hasProperty("y-unit")) {
                    m_predefined << predefined;
                    cmbPredefined->addItem(predefined->getString("name"));
                }
            }
        }
    }

    cmbPredefined->setCurrentIndex(0);

}


void KisCustomImageWidget::predefinedClicked(int index)
{
    if (index < 1 || index > m_predefined.size()) return;

    KisPropertiesConfigurationSP predefined = m_predefined[index - 1];
    if (cmbResolutionUnit->currentText() == pixelsInchStr()) {
        doubleResolution->setValue(predefined->getDouble("resolution"));
    } else {
        doubleResolution->setValue(KoUnit::convertFromUnitToUnit(predefined->getDouble("resolution"), KoUnit(KoUnit::Centimeter), KoUnit(KoUnit::Inch)));
    }
    cmbWidthUnit->setCurrentIndex(predefined->getInt("x-unit"));
    cmbHeightUnit->setCurrentIndex(predefined->getInt("y-unit"));

    widthUnitChanged(cmbWidthUnit->currentIndex());
    heightUnitChanged(cmbHeightUnit->currentIndex());

    doubleWidth->setValue(predefined->getDouble("width"));
    doubleHeight->setValue(predefined->getDouble("height"));
    changeDocumentInfoLabel();

}

void KisCustomImageWidget::saveAsPredefined()
{
    bool ok = false;
    const QString presetName = QInputDialog::getText(this, i18n("Save Preset"), i18n("Preset name:"), QLineEdit::Normal,
                                                     cmbPredefined->currentIndex() > 0 ? cmbPredefined->currentText() : QString(), &ok).trimmed();
    if (!ok || presetName.isEmpty()) {
        return;
    }
    QString fileName = presetName;
    QString saveLocation = KoResourcePaths::saveLocation("data", "predefined_image_sizes/", true);
    QFile f(saveLocation + '/' + fileName.replace(' ', '_').replace('(', '_').replace(')', '_').replace(':', '_') + ".predefinedimage");

    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, i18nc("@title:window", "Krita"),
            i18n("Could not save %1.\nReason: %2.", f.fileName(), f.errorString()));
        return;
    }
    KisPropertiesConfigurationSP predefined = new KisPropertiesConfiguration();
    predefined->setProperty("name", presetName);
    predefined->setProperty("width", doubleWidth->value());
    predefined->setProperty("height", doubleHeight->value());
    predefined->setProperty("resolution", doubleResolution->value());
    predefined->setProperty("x-unit", cmbWidthUnit->currentIndex());
    predefined->setProperty("y-unit", cmbHeightUnit->currentIndex());

    QString xml = predefined->toXML();

    f.write(xml.toUtf8());
    f.flush();
    f.close();

    int i = 0;
    bool found = false;
    Q_FOREACH (KisPropertiesConfigurationSP pr, m_predefined) {
        if (pr->getString("name") == presetName) {
            found = true;
            break;
        }
        ++i;
    }
    if (found) {
        m_predefined[i] = predefined;
    }
    else {
        m_predefined.append(predefined);
        cmbPredefined->addItem(presetName);
        cmbPredefined->setCurrentIndex(cmbPredefined->count() - 1);
    }

}

void KisCustomImageWidget::switchWidthHeight()
{
    double width = doubleWidth->value();
    double height = doubleHeight->value();

    doubleHeight->clearFocus();
    doubleWidth->clearFocus();

    doubleHeight->blockSignals(true);
    doubleWidth->blockSignals(true);
    cmbWidthUnit->blockSignals(true);
    cmbHeightUnit->blockSignals(true);

    doubleWidth->setValue(height);
    doubleHeight->setValue(width);
    cmbWidthUnit->setCurrentIndex(m_heightUnit.indexInListForUi(KoUnit::ListAll));
    cmbHeightUnit->setCurrentIndex(m_widthUnit.indexInListForUi(KoUnit::ListAll));

    doubleHeight->blockSignals(false);
    doubleWidth->blockSignals(false);
    cmbWidthUnit->blockSignals(false);
    cmbHeightUnit->blockSignals(false);
    switchPortraitLandscape();

    widthChanged(doubleWidth->value());
    heightChanged(doubleHeight->value());
    changeDocumentInfoLabel();
}

void KisCustomImageWidget::switchPortraitLandscape()
{
    bnOrientation->setIcon(KisIconUtils::loadIcon(doubleWidth->value() > doubleHeight->value() ? "landscape" : "portrait"));
}

void KisCustomImageWidget::changeDocumentInfoLabel()
{

    qint64 width, height;
    double resolution;
    resolution = doubleResolution->value() / 72.0;  // internal resolution is in pixels per pt

    width = static_cast<qint64>(0.5  + KoUnit(KoUnit::Pixel, resolution).toUserValuePrecise(m_width));
    height = static_cast<qint64>(0.5 + KoUnit(KoUnit::Pixel, resolution).toUserValuePrecise(m_height));

    qint64 layerSize = width * height;
    const KoColorSpace *cs = colorSpaceSelector->currentColorSpace();
    int bitSize = 8 * cs->pixelSize(); //pixelsize is in bytes.
    layerSize = layerSize * cs->pixelSize();
    QString text = i18nc("arg1: width. arg2: height. arg3: colorspace name. arg4: size of a channel in bits. arg5: image size",
                         "This document will be %1 pixels by %2 pixels in %3. The pixel size is %4 bit. A single paint layer will use %5 of RAM.",
                         width,
                         height,
                         cs->name(),
                         bitSize,
                         KFormat().formatByteSize(layerSize));
    lblDocumentInfo->setText(text);
    lblDocumentInfo->setWordWrap(true);
}

