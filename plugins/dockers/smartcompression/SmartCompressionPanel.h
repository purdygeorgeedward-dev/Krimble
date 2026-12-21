/*
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  Krimble 2026-11-13 (task 55): George (Chatty's ideas, the first one: "The first one is pretty."): the SmartCompression panel follows that mockup.
 *
 *  The look of the SmartCompression panel, with nothing of the program in it (only Qt), so that it can be run and looked at on its own: the header, Whole Picture and Regions, JPEG Quality
 *  and Smart Compression (a slider and a number box each), Protection (Smart, Selection, None) with its sensitivity, the region tools, Extra Color / Grayscale / Progressive, the preview
 *  (Original, Compressed, how much smaller) and Save JPEG. The dock connects its signals to Krita.
 */

#ifndef _SMARTCOMPRESSION_PANEL_H_
#define _SMARTCOMPRESSION_PANEL_H_

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QScrollArea>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QRadioButton>
#include <QResizeEvent>
#include <QSlider>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

// Wrap only when a row genuinely cannot fit, without enlarging the phone dock.
class SmartCompressionRow : public QWidget
{
public:
    explicit SmartCompressionRow(QWidget *parent) : QWidget(parent), m_grid(new QGridLayout(this))
    {
        m_grid->setContentsMargins(0, 0, 0, 0);
        m_grid->setHorizontalSpacing(4);
        m_grid->setVerticalSpacing(3);
        m_grid->setAlignment(Qt::AlignLeading | Qt::AlignTop);
    }

    void addControl(QWidget *control)
    {
        m_controls.append(control);
        m_grid->addWidget(control, 0, m_controls.size() - 1, Qt::AlignLeading);
    }

    QSize minimumSizeHint() const override
    {
        int width = 0, height = 0;
        for (QWidget *control : m_controls) {
            width = qMax(width, control->minimumSizeHint().width());
            height = qMax(height, control->minimumSizeHint().height());
        }
        return QSize(width, height);
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        if (event->size().width() == m_width) return;
        m_width = event->size().width();
        if (m_controls.isEmpty()) return;
        // Choose the fullest uniform grid that fits the viewport. Measure per column
        // so translated labels and larger fonts do not overlap the next control.
        int columns = m_controls.size();
        for (; columns > 1; --columns) {
            QList<int> widths;
            for (int col = 0; col < columns; ++col) widths.append(0);
            for (int i = 0; i < m_controls.size(); ++i) {
                widths[i % columns] = qMax(widths.at(i % columns), m_controls.at(i)->sizeHint().width());
            }
            int required = (columns - 1) * m_grid->horizontalSpacing();
            for (int width : widths) required += width;
            if (required <= m_width) break;
        }
        if (m_columns == columns) return;
        m_columns = columns;
        for (QWidget *control : m_controls) m_grid->removeWidget(control);
        for (int i = 0; i < m_controls.size(); ++i) {
            m_grid->addWidget(m_controls.at(i), i / columns, i % columns, Qt::AlignLeading);
        }
        // Wrapping changes the height needed by the surrounding scroller.
        setMinimumHeight(m_grid->minimumSize().height());
        updateGeometry();
    }

private:
    QGridLayout *m_grid;
    QList<QWidget *> m_controls;
    int m_width {-1};
    int m_columns {0};
};

class SmartCompressionPanel : public QWidget
{
    Q_OBJECT
public:
    enum Protect { ProtectSmart = 0, ProtectSelection = 1, ProtectNone = 2 };

    // the pictures for the header and the buttons are handed in (the dock loads them from the program's icon set, a test loads files)
    struct Icons {
        QIcon wand, picture, regions, rectangle, freehand, invert, all, save;
        QPixmap logo;   // the SmartCompression logo
    };

#ifdef Q_OS_ANDROID
    static constexpr bool compactByDefault = true;
#else
    static constexpr bool compactByDefault = false;
#endif

    explicit SmartCompressionPanel(const Icons &icons, QWidget *parent = nullptr, bool compact = compactByDefault)
        : QWidget(parent)
        , m_compact(compact)
    {
        // the chosen Protection row is marked with a soft blue field (as in the mockup)
        setStyleSheet(QStringLiteral("QRadioButton:checked { background: rgba(11, 135, 221, 70); border: 1px solid #0b87dd; border-radius: 6px; }"));
        QVBoxLayout *root = new QVBoxLayout(this);
        root->setContentsMargins(0, 0, 0, compact ? 4 : 6);
        root->setSpacing(compact ? 3 : 8);
        if (compact) root->setAlignment(Qt::AlignTop);

        // the header: the wand and the logo on a black band
        QWidget *band = new QWidget(this);
        band->setStyleSheet(QStringLiteral("background: #000000;"));
        QHBoxLayout *bandLayout = new QHBoxLayout(band);
        bandLayout->setContentsMargins(10, 4, 10, 4);
        QLabel *wand = new QLabel(band);
        const int wandSize = compact ? 22 : 30;
        wand->setPixmap(icons.wand.pixmap(wandSize, wandSize));
        QLabel *logo = new QLabel(band);
        if (compact && !icons.logo.isNull()) {
            const qreal ratio = icons.logo.devicePixelRatio();
            QPixmap small = icons.logo.scaled(qRound(190 * ratio), qRound(24 * ratio),
                                              Qt::KeepAspectRatio, Qt::SmoothTransformation);
            small.setDevicePixelRatio(ratio);
            logo->setPixmap(small);
        } else {
            logo->setPixmap(icons.logo);
        }
        bandLayout->addWidget(wand);
        bandLayout->addWidget(logo);
        bandLayout->addStretch(1);
        band->setMinimumHeight(compact ? 32 : 48);
        if (compact) m_compactHeader = band;
        root->addWidget(band);

        QWidget *body = new QWidget(this);
        QVBoxLayout *bodyLayout = new QVBoxLayout(body);
        bodyLayout->setContentsMargins(compact ? 6 : 8, 0, compact ? 6 : 8, 0);
        bodyLayout->setSpacing(compact ? 3 : 8);
        if (compact) bodyLayout->setAlignment(Qt::AlignTop);
        if (compact) {
            auto *scroller = new QScrollArea(this);
            scroller->setFrameShape(QFrame::NoFrame);
            scroller->setWidgetResizable(true);
            scroller->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            scroller->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
            scroller->setMinimumSize(0, 0);
            scroller->setWidget(body);
            m_compactBody = body;
            m_compactScroller = scroller;
            body->installEventFilter(this);
            root->addWidget(scroller);
        } else {
            root->addWidget(body);
        }

        // Whole Picture / Regions
        QHBoxLayout *modeRow = new QHBoxLayout();
        modeRow->setSpacing(6);
        m_whole = new QPushButton(icons.picture, compact ? tr("Whole") : tr("Whole Picture"), body);
        m_regions = new QPushButton(icons.regions, tr("Regions"), body);
        m_whole->setAccessibleName(tr("Whole Picture"));
        for (QPushButton *button : {m_whole, m_regions}) {
            button->setCheckable(true);
            button->setAutoExclusive(true);
            button->setMinimumHeight(compact ? 32 : 40);
            button->setIconSize(compact ? QSize(16, 16) : QSize(22, 22));
            button->setSizePolicy(compact ? QSizePolicy::Maximum : QSizePolicy::Expanding, QSizePolicy::Fixed);
            modeRow->addWidget(button);
        }
        m_whole->setChecked(true);
        if (compact) modeRow->addStretch();
        bodyLayout->addLayout(modeRow);
        connect(m_regions, &QPushButton::toggled, this, &SmartCompressionPanel::regionsToggled);

        // JPEG Quality and Smart Compression
        addSliderRow(bodyLayout, body, compact ? tr("Quality") : tr("JPEG Quality"), 85, &m_quality, &m_qualitySpin);
        addSliderRow(bodyLayout, body, compact ? tr("Compression") : tr("Smart Compression"), 35, &m_level, &m_levelSpin);
        m_levelSpin->setSuffix(QStringLiteral("%"));
        if (!compact) bodyLayout->addWidget(divider(body));

        // Protection
        QLabel *protection = new QLabel(tr("Protection"), body);
        QFont f = protection->font();
        f.setPointSizeF(f.pointSizeF() * 1.15);
        protection->setFont(f);
        if (!compact) bodyLayout->addWidget(protection);
        m_protectGroup = new QButtonGroup(this);
        const QStringList protectTexts = {tr("Smart \u2013 automatically protect image details"), tr("Selection \u2013 protect manually selected regions"), tr("None \u2013 uniform compression")};
        for (int i = 0; i < 3; ++i) {
            QRadioButton *radio = new QRadioButton(protectTexts.at(i), body);
            radio->setMinimumHeight(30);
            m_protectGroup->addButton(radio, i);
            if (compact) radio->hide();
            else bodyLayout->addWidget(radio);
        }
        if (compact) {
            auto *protectRow = new QHBoxLayout();
            protectRow->setSpacing(4);
            m_protectChoice = new QComboBox(body);
            m_protectChoice->setAccessibleName(tr("Protection"));
            m_protectChoice->addItems({tr("Smart"), tr("Selection"), tr("None")});
            protection->setBuddy(m_protectChoice);
            protectRow->addWidget(protection);
            protectRow->addWidget(m_protectChoice);
            protectRow->addStretch();
            bodyLayout->addLayout(protectRow);
            connect(m_protectChoice, QOverload<int>::of(&QComboBox::activated), this, [this](int id) {
                if (QAbstractButton *button = m_protectGroup->button(id)) button->click();
            });
        }
        m_protectGroup->button(ProtectSmart)->setChecked(true);
        connect(m_protectGroup, QOverload<int>::of(&QButtonGroup::buttonClicked), this, [this](int id) { Q_EMIT protectionChanged(id); Q_EMIT settingsChanged(); });
        addSliderRow(bodyLayout, body, compact ? tr("Sensitivity") : tr("Protection Sensitivity"), 35, &m_sensitivity, &m_sensitivitySpin);
        if (!compact) bodyLayout->addWidget(divider(body));

        // the region tools: Rectangle, Freehand, Invert, All (enabled in Regions mode)
        auto *compactTools = compact ? new SmartCompressionRow(body) : nullptr;
        m_tools = compact ? static_cast<QWidget *>(compactTools) : new QWidget(body);
        auto *toolsRow = compact ? nullptr : new QHBoxLayout(m_tools);
        if (toolsRow) {
            toolsRow->setContentsMargins(0, 0, 0, 0);
            toolsRow->setSpacing(6);
        }
        struct Tool { QString text; QIcon icon; QString toolId; QString actionName; };
        const QList<Tool> tools = {{compact ? tr("Rect") : tr("Rectangle"), icons.rectangle, QStringLiteral("KisToolSelectRectangular"), QString()},
                                   {tr("Freehand"), icons.freehand, QStringLiteral("KisToolSelectOutline"), QString()},
                                   {tr("Invert"), icons.invert, QString(), QStringLiteral("invert_selection")},
                                   {tr("All"), icons.all, QString(), QStringLiteral("select_all")}};
        for (const Tool &tool : tools) {
            QPushButton *button = new QPushButton(tool.icon, tool.text, m_tools);
            button->setIconSize(compact ? QSize(14, 14) : QSize(18, 18));
            button->setMinimumHeight(compact ? 30 : 34);
            button->setSizePolicy(compact ? QSizePolicy::Maximum : QSizePolicy::Expanding, QSizePolicy::Fixed);
            if (compactTools) compactTools->addControl(button);
            else toolsRow->addWidget(button);
            connect(button, &QPushButton::clicked, this, [this, tool]() {
                if (!tool.toolId.isEmpty()) Q_EMIT toolRequested(tool.toolId); else Q_EMIT actionRequested(tool.actionName);
            });
        }
        m_tools->setEnabled(false);
        if (compact) {
            m_tools->hide();
            connect(m_regions, &QPushButton::toggled, m_tools, &QWidget::setVisible);
        }
        bodyLayout->addWidget(m_tools);
        if (!compact) bodyLayout->addWidget(divider(body));

        if (compact) {
            auto *options = new SmartCompressionRow(body);
            m_extraColor = new QCheckBox(tr("Extra Color"), options);
            m_grayscale = new QCheckBox(tr("Gray"), options);
            m_grayscale->setAccessibleName(tr("Grayscale"));
            m_progressive = new QCheckBox(tr("Progressive"), options);
            m_progressive->setChecked(true);
            for (QCheckBox *box : {m_extraColor, m_grayscale, m_progressive}) options->addControl(box);
            bodyLayout->addWidget(options);
        } else {
            m_extraColor = addCheck(bodyLayout, body, tr("Extra Color"), tr("preserve subtle color"), false);
            m_grayscale = addCheck(bodyLayout, body, tr("Grayscale"), tr("convert to monochrome"), false);
            m_progressive = addCheck(bodyLayout, body, tr("Progressive"), tr("faster web loading"), true);
        }

        // the preview: Original, how much smaller, Compressed
        m_previewFrame = new QFrame(body);
        m_previewFrame->setObjectName(QStringLiteral("smartPreview"));
        m_previewFrame->setStyleSheet(QStringLiteral("QFrame#smartPreview { background: #0f1428; border: 1px solid #2d3866; border-radius: 10px; }"
                                                     "QLabel { background: transparent; border: none; }"));
        QGridLayout *previewGrid = new QGridLayout(m_previewFrame);
        previewGrid->setContentsMargins(compact ? 4 : 8, compact ? 4 : 8, compact ? 4 : 8, compact ? 4 : 8);
        previewGrid->setHorizontalSpacing(compact ? 4 : 8);
        if (compact) previewGrid->setVerticalSpacing(2);
        m_originalPicture = new QLabel(m_previewFrame);
        m_compressedPicture = new QLabel(m_previewFrame);
        for (QLabel *label : {m_originalPicture, m_compressedPicture}) {
            label->setAlignment(Qt::AlignCenter);
            if (compact) {
                label->setFixedHeight(72);
                label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            } else {
                label->setMinimumSize(96, 96);
                label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            }
            label->setStyleSheet(QStringLiteral("background: #060914; border: 1px solid #36457a;"));
        }
        m_originalCaption = new QLabel(tr("Original"), m_previewFrame);
        m_compressedCaption = new QLabel(tr("Compressed"), m_previewFrame);
        if (compact) {
            m_originalCaption->setWordWrap(true);
            m_compressedCaption->setWordWrap(true);
            m_originalCaption->setAlignment(Qt::AlignCenter);
            m_compressedCaption->setAlignment(Qt::AlignCenter);
        }
        m_percent = new QLabel(QString(), m_previewFrame);
        m_percent->setAlignment(Qt::AlignCenter);
        m_percent->setStyleSheet(QStringLiteral("color: #6be28a; font-weight: bold;"));
        previewGrid->addWidget(m_originalPicture, 0, 0);
        if (compact) {
            previewGrid->addWidget(m_percent, 2, 0, 1, 3);
            m_percent->hide();
        } else previewGrid->addWidget(m_percent, 0, 1);
        previewGrid->addWidget(m_compressedPicture, 0, 2);
        previewGrid->addWidget(m_originalCaption, 1, 0, compact ? Qt::Alignment() : Qt::AlignHCenter);
        previewGrid->addWidget(m_compressedCaption, 1, 2, compact ? Qt::Alignment() : Qt::AlignHCenter);
        previewGrid->setColumnStretch(0, 3);
        previewGrid->setColumnStretch(1, compact ? 0 : 2);
        previewGrid->setColumnStretch(2, 3);
        bodyLayout->addWidget(m_previewFrame);

        // Save JPEG...
        QPushButton *save = new QPushButton(icons.save, tr("Save JPEG..."), compact ? this : body);
        save->setDefault(true);
        save->setMinimumHeight(compact ? 36 : 44);
        save->setIconSize(compact ? QSize(16, 16) : QSize(22, 22));
        if (compact) {
            auto *footer = new QHBoxLayout();
            footer->setContentsMargins(8, 0, 8, 0);
            footer->addStretch();
            footer->addWidget(save);
            root->addLayout(footer);
            m_compactFooter = footer;
            syncCompactHeight();
        } else {
            bodyLayout->addWidget(save);
        }
        // If a docked window allocates excess height, leave it below the footer
        // rather than spreading it between the controls and the action.
        root->addStretch(1);
        connect(save, &QPushButton::clicked, this, &SmartCompressionPanel::saveRequested);

        for (QSlider *slider : {m_quality, m_level, m_sensitivity}) connect(slider, &QSlider::valueChanged, this, &SmartCompressionPanel::settingsChanged);
        connect(m_sensitivity, &QSlider::valueChanged, this, &SmartCompressionPanel::sensitivityChanged);
        for (QCheckBox *box : {m_extraColor, m_grayscale, m_progressive}) connect(box, &QCheckBox::toggled, this, &SmartCompressionPanel::settingsChanged);
    }

    QSize sizeHint() const override
    {
        if (!m_compact || !m_compactBody || !m_compactFooter || !m_compactHeader)
            return QWidget::sizeHint();
        const QMargins margins = layout()->contentsMargins();
        const int chrome = qMax(m_compactHeader->minimumHeight(), m_compactHeader->sizeHint().height())
            + m_compactFooter->sizeHint().height() + 2 * layout()->spacing() + margins.top() + margins.bottom();
        return QSize(320, qMax(0, m_compactBody->sizeHint().height()) + chrome);
    }

    int quality() const { return m_quality->value(); }
    int level() const { return m_level->value(); }
    int protect() const { return m_protectGroup->checkedId(); }
    int sensitivity() const { return m_sensitivity->value(); }
    bool extraColor() const { return m_extraColor->isChecked(); }
    bool grayscale() const { return m_grayscale->isChecked(); }
    bool progressive() const { return m_progressive->isChecked(); }
    void setQuality(int v) { m_quality->setValue(v); }
    void setLevel(int v) { m_level->setValue(v); }
    void setSensitivity(int v) { m_sensitivity->setValue(v); }
    void setProtect(int p)
    {
        if (QAbstractButton *button = m_protectGroup->button(p)) {
            button->setChecked(true);
            if (m_protectChoice) m_protectChoice->setCurrentIndex(p);
        }
    }
    void setRegions(bool on) { (on ? m_regions : m_whole)->setChecked(true); }
    void setToolsEnabled(bool on) { m_tools->setEnabled(on); }
    bool isRegions() const { return m_regions->isChecked(); }

    // the preview: the pictures (already scaled by the caller) and the sizes in bytes
    void setPreview(const QPixmap &original, const QPixmap &compressed, qint64 originalBytes, qint64 compressedBytes)
    {
        m_originalPicture->setPixmap(original);
        m_compressedPicture->setPixmap(compressed);
        m_originalCaption->setText(tr("Original") + QStringLiteral("  ") + sizeText(originalBytes));
        m_compressedCaption->setText(tr("Compressed") + QStringLiteral("  ") + sizeText(compressedBytes));
        const bool showDelta = originalBytes > 0 && compressedBytes >= 0;
        if (m_compact) m_percent->setVisible(showDelta);
        if (showDelta) {
            const int percent = qRound(100.0 * (1.0 - double(compressedBytes) / double(originalBytes)));
            m_percent->setText(QStringLiteral("\u2013") + QString::number(qAbs(percent)) + (m_compact ? QStringLiteral("% ") : QStringLiteral("%\n")) + (percent >= 0 ? tr("Smaller") : tr("Larger")));
        } else {
            m_percent->clear();
        }
    }
    QSize previewPictureSize() const { return m_originalPicture->size(); }

    static QString sizeText(qint64 bytes)
    {
        if (bytes >= 1024 * 1024) return QString::number(bytes / 1048576.0, 'f', 2) + QStringLiteral(" MB");
        return QString::number(qRound(bytes / 1024.0)) + QStringLiteral(" KB");
    }

Q_SIGNALS:
    void regionsToggled(bool regions);
    void protectionChanged(int protect);
    void sensitivityChanged(int value);
    void settingsChanged();
    void toolRequested(const QString &toolId);
    void actionRequested(const QString &actionName);
    void saveRequested();
    void compactPreferredHeightChanged();

protected:
    bool eventFilter(QObject *target, QEvent *event) override
    {
        if (target == m_compactBody && (event->type() == QEvent::LayoutRequest || event->type() == QEvent::StyleChange))
            QTimer::singleShot(0, this, [this]() { syncCompactHeight(); });
        return QWidget::eventFilter(target, event);
    }

private:
    void syncCompactHeight()
    {
        if (!m_compactBody || !m_compactScroller) return;
        const int desired = qMax(0, m_compactBody->sizeHint().height());
        if (m_compactScroller->maximumHeight() == desired) return;
        m_compactScroller->setMaximumHeight(desired);
        updateGeometry();
        Q_EMIT compactPreferredHeightChanged();
    }

    static QFrame *divider(QWidget *parent)
    {
        QFrame *line = new QFrame(parent);
        line->setFrameShape(QFrame::HLine);
        line->setStyleSheet(QStringLiteral("color: #3a4468;"));
        return line;
    }
    void addSliderRow(QVBoxLayout *layout, QWidget *parent, const QString &text, int value, QSlider **sliderOut, QSpinBox **spinOut)
    {
        QHBoxLayout *row = new QHBoxLayout();
        row->setSpacing(m_compact ? 4 : 8);
        QLabel *label = new QLabel(text, parent);
        QSlider *slider = new QSlider(Qt::Horizontal, parent);
        slider->setRange(0, 100);
        slider->setValue(value);
        QSpinBox *spin = new QSpinBox(parent);
        spin->setRange(0, 100);
        spin->setValue(value);
        if (!m_compact) spin->setMinimumWidth(70);
        label->setBuddy(spin);
        row->addWidget(label);
        row->addWidget(slider, 1);
        row->addWidget(spin);
        layout->addLayout(row);
        connect(slider, &QSlider::valueChanged, spin, &QSpinBox::setValue);
        connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), slider, &QSlider::setValue);
        *sliderOut = slider;
        *spinOut = spin;
    }
    QCheckBox *addCheck(QVBoxLayout *layout, QWidget *parent, const QString &title, const QString &sub, bool checked)
    {
        QCheckBox *box = new QCheckBox(title, parent);
        box->setChecked(checked);
        box->setMinimumHeight(28);
        QLabel *subtitle = new QLabel(sub, parent);
        subtitle->setStyleSheet(QStringLiteral("color: #9aa6d0; font-size: 11px; margin-left: 30px;"));
        QVBoxLayout *column = new QVBoxLayout();
        column->setSpacing(0);
        column->addWidget(box);
        column->addWidget(subtitle);
        layout->addLayout(column);
        return box;
    }

    const bool m_compact;
    QWidget *m_compactHeader {nullptr};
    QWidget *m_compactBody {nullptr};
    QScrollArea *m_compactScroller {nullptr};
    QHBoxLayout *m_compactFooter {nullptr};
    QComboBox *m_protectChoice {nullptr};
    QPushButton *m_whole {nullptr};
    QPushButton *m_regions {nullptr};
    QSlider *m_quality {nullptr};
    QSpinBox *m_qualitySpin {nullptr};
    QSlider *m_level {nullptr};
    QSpinBox *m_levelSpin {nullptr};
    QButtonGroup *m_protectGroup {nullptr};
    QSlider *m_sensitivity {nullptr};
    QSpinBox *m_sensitivitySpin {nullptr};
    QWidget *m_tools {nullptr};
    QCheckBox *m_extraColor {nullptr};
    QCheckBox *m_grayscale {nullptr};
    QCheckBox *m_progressive {nullptr};
    QFrame *m_previewFrame {nullptr};
    QLabel *m_originalPicture {nullptr};
    QLabel *m_compressedPicture {nullptr};
    QLabel *m_originalCaption {nullptr};
    QLabel *m_compressedCaption {nullptr};
    QLabel *m_percent {nullptr};
};

#endif
