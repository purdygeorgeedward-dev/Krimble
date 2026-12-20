/*
 * Krimble 2026-10-25: see KrimbleBatchDialog.h.
 */
#include "KrimbleBatchDialog.h"

#include <klocalizedstring.h>

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QScrollArea>
#include <QSizePolicy>
#include <QSlider>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace
{
class BatchStartButton final : public QPushButton
{
public:
    using QPushButton::QPushButton;

    QSize sizeHint() const override
    {
        QSize result = QPushButton::sizeHint();
        const int labelWidth = fontMetrics().size(Qt::TextShowMnemonic, text()).width();
        result.setWidth(qMax(44, labelWidth + 24));
        return result;
    }

    QSize minimumSizeHint() const override { return sizeHint(); }
};

class BatchResizeChoice final : public QRadioButton
{
public:
    BatchResizeChoice(const QString &label, KrimbleBatch::ResizeMode mode, QWidget *parent)
        : QRadioButton(label, parent), m_mode(mode)
    {
        setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
        setToolTip(label);
    }

    QSize sizeHint() const override
    {
        return QSize(qMax(76, fontMetrics().horizontalAdvance(text()) + 12), fontMetrics().height() + 50);
    }

    QSize minimumSizeHint() const override { return QSize(70, sizeHint().height()); }

protected:
    bool hitButton(const QPoint &position) const override { return rect().contains(position); }

    void paintEvent(QPaintEvent *) override
    {
        using namespace KrimbleBatch;
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF bounds = QRectF(rect()).adjusted(1, 1, -1, -1);
        const QColor ink = palette().color(QPalette::WindowText);
        const QColor accent = palette().color(QPalette::Window).lightness() < 128
            ? QColor(157, 225, 255) : QColor(0, 92, 146);

        if (isChecked() || hasFocus()) {
            const QColor edge = isEnabled() ? accent : ink;
            QColor fill = edge;
            fill.setAlpha(isChecked() ? 34 : 0);
            p.setPen(QPen(edge, 1, hasFocus() && !isChecked() ? Qt::DashLine : Qt::SolidLine));
            p.setBrush(fill);
            p.drawRoundedRect(bounds, 4, 4);
        }

        p.setPen(ink);
        p.setBrush(Qt::NoBrush);
        const QRect labelRect(4, 3, width() - 8, fontMetrics().height());
        p.drawText(labelRect, Qt::AlignCenter, fontMetrics().elidedText(text(), Qt::ElideRight, labelRect.width()));

        const qreal x = width() / 2.0;
        const qreal y = labelRect.bottom() + 4.0;
        auto arrow = [&](const QPointF &a, const QPointF &b, bool vertical) {
            p.setPen(QPen(isEnabled() ? accent : ink, 1.3, Qt::SolidLine, Qt::RoundCap));
            const QPointF along = vertical ? QPointF(3, 0) : QPointF(0, 3);
            const QPointF inset = vertical ? QPointF(0, 4) : QPointF(4, 0);
            p.drawLine(a, b);
            p.drawLine(a, a + inset + along);
            p.drawLine(a, a + inset - along);
            p.drawLine(b, b - inset + along);
            p.drawLine(b, b - inset - along);
        };
        auto picture = [&](const QRectF &r) {
            p.setPen(QPen(ink, 1));
            p.drawRoundedRect(r, 2, 2);
            p.drawEllipse(QPointF(r.left() + r.width() * .23, r.top() + r.height() * .25), 1.3, 1.3);
            QPainterPath hills;
            hills.moveTo(r.left() + r.width() * .13, r.top() + r.height() * .81);
            hills.lineTo(r.left() + r.width() * .37, r.top() + r.height() * .50);
            hills.lineTo(r.left() + r.width() * .56, r.top() + r.height() * .68);
            hills.lineTo(r.left() + r.width() * .72, r.top() + r.height() * .43);
            hills.lineTo(r.left() + r.width() * .88, r.top() + r.height() * .81);
            p.drawPath(hills);
        };

        if (m_mode == ResizeLongestSide) {
            picture(QRectF(x - 30, y + 4, 28, 20));
            picture(QRectF(x + 5, y, 17, 28));
            arrow(QPointF(x - 29, y + 30), QPointF(x - 3, y + 30), false);
            arrow(QPointF(x + 28, y + 1), QPointF(x + 28, y + 27), true);
        } else {
            picture(QRectF(x - 23, y, 46, 28));
            if (m_mode == ResizeWidth) {
                arrow(QPointF(x - 22, y + 35), QPointF(x + 22, y + 35), false);
            } else if (m_mode == ResizeHeight) {
                arrow(QPointF(x + 29, y + 1), QPointF(x + 29, y + 27), true);
            }
        }
    }

private:
    KrimbleBatch::ResizeMode m_mode;
};
}

KrimbleBatchDialog::KrimbleBatchDialog(QWidget *parent, PickFunction pick, SaveFunction save, const QString &whereText)
    : QDialog(parent)
    , m_pick(pick)
    , m_save(save)
    , m_where(whereText)
    , m_cancelRequested(new bool(false))
{
    using namespace KrimbleBatch;
    setWindowTitle(i18n("Batch Process"));
    setAttribute(Qt::WA_DeleteOnClose, parent != nullptr);
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    // Keep the recipe and settings scrollable in landscape.
    QWidget *form = new QWidget();
    QVBoxLayout *formLayout = new QVBoxLayout(form);
    formLayout->setContentsMargins(0, 0, 0, 0);
    formLayout->setSpacing(6);

    m_recipeCombo = new QComboBox(form);
    m_recipeCombo->setSizeAdjustPolicy(QComboBox::AdjustToContentsOnFirstShow);
    m_recipeCombo->setSizePolicy(QSizePolicy::Maximum, m_recipeCombo->sizePolicy().verticalPolicy());
    m_recipeCombo->setMinimumContentsLength(8);
    QHBoxLayout *recipeRow = new QHBoxLayout();
    m_saveRecipeButton = new QPushButton(i18n("Save recipe..."), form);
    m_deleteRecipeButton = new QPushButton(i18n("Delete"), form);
    recipeRow->setSpacing(6);
    recipeRow->addStretch(1);
    recipeRow->addWidget(m_saveRecipeButton);
    recipeRow->addWidget(m_deleteRecipeButton);
    QHBoxLayout *recipeSelectorRow = new QHBoxLayout();
    QLabel *recipeLabel = new QLabel(i18n("Recipe:"), form);
    recipeLabel->setBuddy(m_recipeCombo);
    recipeSelectorRow->addWidget(recipeLabel);
    recipeSelectorRow->addWidget(m_recipeCombo);
    recipeSelectorRow->addStretch(1);
    formLayout->addLayout(recipeSelectorRow);
    formLayout->addLayout(recipeRow);

    QFrame *line1 = new QFrame(form);
    line1->setFrameShape(QFrame::HLine);
    line1->setFrameShadow(QFrame::Sunken);
    formLayout->addWidget(line1);

    // resize
    m_resizeModes = new QButtonGroup(this);
    m_resizeModes->setExclusive(true);
    QGridLayout *resizeDiagrams = new QGridLayout();
    resizeDiagrams->setSpacing(4);
    auto addResizeMode = [&](KrimbleBatch::ResizeMode mode, const QString &label, int row, int column) {
        auto *choice = new BatchResizeChoice(label, mode, form);
        m_resizeModes->addButton(choice, mode);
        resizeDiagrams->addWidget(choice, row, column, Qt::AlignHCenter);
    };
    addResizeMode(ResizeNone, i18n("Keep the size"), 0, 0);
    addResizeMode(ResizeLongestSide, i18n("Longest side"), 0, 1);
    addResizeMode(ResizeWidth, i18n("Width"), 1, 0);
    addResizeMode(ResizeHeight, i18n("Height"), 1, 1);
    m_resizeModes->button(ResizeNone)->setChecked(true);
    m_sizeBox = new QSpinBox(form);
    m_sizeBox->setRange(16, 16000);
    m_sizeBox->setSingleStep(10);
    m_sizeBox->setSuffix(i18n(" px"));
    m_noEnlarge = new QCheckBox(i18n("Don't enlarge small pictures"), form);
    formLayout->addWidget(new QLabel(i18n("Size"), form));
    QHBoxLayout *sizeRow = new QHBoxLayout();
    sizeRow->addLayout(resizeDiagrams);
    sizeRow->addWidget(m_sizeBox, 1, Qt::AlignTop);
    formLayout->addLayout(sizeRow);
    formLayout->addWidget(m_noEnlarge);

    // format and quality
    m_formatCombo = new QComboBox(form);
    m_formatCombo->addItems(QStringList() << i18n("JPG") << i18n("PNG") << i18n("WebP, lossless") << i18n("WebP, lossy"));
    m_formatCombo->setSizeAdjustPolicy(QComboBox::AdjustToContentsOnFirstShow);
    m_formatCombo->setSizePolicy(QSizePolicy::Maximum, m_formatCombo->sizePolicy().verticalPolicy());
    m_formatCombo->setMinimumContentsLength(8);
    m_qualitySlider = new QSlider(Qt::Horizontal, form);
    m_qualitySlider->setRange(1, 100);
    m_qualityValue = new QLabel(form);
    m_qualityValue->setMinimumWidth(m_qualityValue->fontMetrics().horizontalAdvance(QStringLiteral("100 %")) + 4);
    m_qualityLabel = new QLabel(i18n("Quality"), form);
    QHBoxLayout *formatRow = new QHBoxLayout();
    QLabel *formatLabel = new QLabel(i18n("Format:"), form);
    formatLabel->setBuddy(m_formatCombo);
    formatRow->addWidget(formatLabel);
    formatRow->addWidget(m_formatCombo);
    formatRow->addStretch(1);
    formLayout->addLayout(formatRow);
    formLayout->addWidget(m_qualityLabel);
    QHBoxLayout *qualityRow = new QHBoxLayout();
    qualityRow->addWidget(m_qualitySlider, 1);
    qualityRow->addWidget(m_qualityValue);
    formLayout->addLayout(qualityRow);

    // the name
    m_suffixEdit = new QLineEdit(form);
    m_suffixEdit->setPlaceholderText(i18n("nothing added"));
    formLayout->addWidget(new QLabel(i18n("Add to the end of the name"), form));
    formLayout->addWidget(m_suffixEdit);

    m_hint = new QLabel(form);
    m_hint->setWordWrap(true);
    formLayout->addWidget(m_hint);

    QFrame *line2 = new QFrame(form);
    line2->setFrameShape(QFrame::HLine);
    line2->setFrameShadow(QFrame::Sunken);
    formLayout->addWidget(line2);
    m_useScript = new QCheckBox(i18n("Use a script instead"), form);
    m_scriptEdit = new QPlainTextEdit(form);
    m_scriptEdit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_scriptEdit->setPlaceholderText(i18n("resize longest 1920\nformat webp 85\nname add web"));
    m_scriptEdit->setMinimumHeight(m_scriptEdit->fontMetrics().height() * 7);
    m_scriptError = new QLabel(form);
    m_scriptError->setWordWrap(true);
    m_scriptError->setStyleSheet(QStringLiteral("color: #ff9a9a;"));
    m_scriptFromSettings = new QPushButton(i18n("Generate Script"), form);
    m_scriptFromSettings->setToolTip(i18n("Replace the script with one generated from the current recipe settings."));
    m_scriptHelpButton = new QPushButton(i18n("Help"), form);
    QHBoxLayout *scriptButtons = new QHBoxLayout();
    scriptButtons->addWidget(m_scriptFromSettings);
    scriptButtons->addWidget(m_scriptHelpButton);
    scriptButtons->addStretch(1);
    formLayout->addWidget(m_useScript);
    formLayout->addWidget(m_scriptEdit);
    formLayout->addWidget(m_scriptError);
    formLayout->addLayout(scriptButtons);
    formLayout->addStretch(1);

    QScrollArea *area = new QScrollArea(this);
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setWidget(form);
    root->addWidget(area, 1);

    // the run
    m_startButton = new BatchStartButton(i18n("Start..."), this);
    m_startButton->setToolTip(i18n("Choose pictures to process. The batch starts after you confirm the selection."));
    m_bar = new QProgressBar(this);
    m_bar->setRange(0, 100);
    m_bar->setValue(0);
    m_bar->setVisible(false);   // shown while a run goes on
    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    m_cancelButton = new QPushButton(i18n("Cancel"), this);
    m_cancelButton->setEnabled(false);
    m_closeButton = new QPushButton(i18n("Close"), this);
    QHBoxLayout *buttonRow = new QHBoxLayout();
    buttonRow->setSpacing(6);
    buttonRow->addStretch(1);
    buttonRow->addWidget(m_startButton);
    buttonRow->addWidget(m_cancelButton);
    buttonRow->addWidget(m_closeButton);
    root->addWidget(m_bar);
    root->addWidget(m_status);
    root->addLayout(buttonRow);

    // WebP cannot be written on this build: the two WebP formats are shown, but cannot be chosen
    if (!webpAvailable()) {
        if (QStandardItemModel *model = qobject_cast<QStandardItemModel*>(m_formatCombo->model())) {
            for (int i = FormatWebPLossless; i <= FormatWebPLossy; ++i) {
                if (QStandardItem *item = model->item(i)) item->setEnabled(false);
            }
        }
    }

    m_recipes = builtInRecipes() + userRecipes();
    fillRecipeCombo();

    connect(m_recipeCombo, QOverload<int>::of(&QComboBox::activated), this, [this](int index) {
        if (index >= 0 && index < m_recipes.size()) loadRecipeIntoFields(m_recipes.at(index));
    });
    connect(m_resizeModes, QOverload<QAbstractButton *, bool>::of(&QButtonGroup::buttonToggled),
            this, [this](QAbstractButton *, bool checked) { if (checked) updateFieldStates(); });
    connect(m_formatCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { updateFieldStates(); });
    connect(m_qualitySlider, &QSlider::valueChanged, this, [this](int v) { m_qualityValue->setText(QStringLiteral("%1 %").arg(v)); });
    connect(m_useScript, &QCheckBox::toggled, this, [this]() { updateFieldStates(); checkScript(); });
    connect(m_scriptEdit, &QPlainTextEdit::textChanged, this, [this]() { checkScript(); });
    connect(m_scriptFromSettings, &QPushButton::clicked, this, [this]() {
        KrimbleBatch::Recipe r = currentRecipe();
        r.script.clear();
        m_scriptEdit->setPlainText(KrimbleBatch::scriptFromRecipe(r));
    });
    connect(m_scriptHelpButton, &QPushButton::clicked, this, [this]() { QMessageBox::information(this, i18n("Krimble Script"), KrimbleBatch::scriptHelp()); });
    connect(m_saveRecipeButton, &QPushButton::clicked, this, [this]() { saveRecipeAs(); });
    connect(m_deleteRecipeButton, &QPushButton::clicked, this, [this]() { deleteRecipe(); });
    connect(m_closeButton, &QPushButton::clicked, this, [this]() { close(); });
    connect(m_cancelButton, &QPushButton::clicked, this, [this]() {
        *m_cancelRequested = true;
        m_cancelButton->setEnabled(false);
    });
    connect(m_startButton, &QPushButton::clicked, this, [this]() {
        const QStringList files = m_pick ? m_pick() : QStringList();
        if (!files.isEmpty()) runOn(files);
    });

    if (QScreen *screen = QGuiApplication::primaryScreen()) {
        resize(int(screen->availableGeometry().width() * 0.92), qMin(sizeHint().height() + 30, int(screen->availableGeometry().height() * 0.94)));
    }
}

void KrimbleBatchDialog::fillRecipeCombo(const QString &select)
{
    m_recipeCombo->clear();
    for (const KrimbleBatch::Recipe &r : m_recipes) {
        m_recipeCombo->addItem(r.builtIn ? i18n(r.name.toUtf8().constData()) : QStringLiteral("\u2605 ") + r.name);   // a star marks the user's own
    }
    int index = 0;
    if (!select.isEmpty()) {
        for (int i = 0; i < m_recipes.size(); ++i) if (m_recipes.at(i).name == select) index = i;
    }
    m_recipeCombo->setCurrentIndex(index);
    if (!m_recipes.isEmpty()) loadRecipeIntoFields(m_recipes.at(index));
}

void KrimbleBatchDialog::loadRecipeIntoFields(const KrimbleBatch::Recipe &recipe)
{
    QAbstractButton *resizeChoice = m_resizeModes->button(recipe.resize);
    (resizeChoice ? resizeChoice : m_resizeModes->button(KrimbleBatch::ResizeNone))->setChecked(true);
    m_sizeBox->setValue(recipe.size > 0 ? recipe.size : 1920);
    m_noEnlarge->setChecked(recipe.noEnlarge);
    m_formatCombo->setCurrentIndex(recipe.format);
    m_qualitySlider->setValue(recipe.quality);
    m_qualityValue->setText(QStringLiteral("%1 %").arg(recipe.quality));
    m_suffixEdit->setText(recipe.suffix);
    m_scriptEdit->setPlainText(recipe.script.isEmpty() ? KrimbleBatch::scriptFromRecipe(recipe) : recipe.script);
    m_useScript->setChecked(!recipe.script.isEmpty());
    updateFieldStates();
    checkScript();
}

void KrimbleBatchDialog::setScript(const QString &text)
{
    m_scriptEdit->setPlainText(text);
    m_useScript->setChecked(true);
    updateFieldStates();
    checkScript();
}

// the script is checked as it is typed: the first mistake is shown under it
void KrimbleBatchDialog::checkScript()
{
    QString error;
    KrimbleBatch::Program program;
    if (!m_useScript->isChecked() || KrimbleBatch::parseScript(m_scriptEdit->toPlainText(), &program, &error)) m_scriptError->clear();
    else m_scriptError->setText(error);
}

bool KrimbleBatchDialog::buildProgram(KrimbleBatch::Program *program, QString *error) const
{
    if (m_useScript->isChecked()) {
        if (m_scriptEdit->toPlainText().trimmed().isEmpty()) {
            if (error) *error = i18n("The script is empty.");
            return false;
        }
        return KrimbleBatch::parseScript(m_scriptEdit->toPlainText(), program, error);
    }
    if (program) *program = KrimbleBatch::programFromRecipe(currentRecipe());
    return true;
}

void KrimbleBatchDialog::updateFieldStates()
{
    using namespace KrimbleBatch;
    const bool scripted = m_useScript->isChecked();
    const bool resizes = m_resizeModes->checkedId() != ResizeNone;
    for (QAbstractButton *choice : m_resizeModes->buttons()) choice->setEnabled(!scripted);
    m_formatCombo->setEnabled(!scripted);
    m_suffixEdit->setEnabled(!scripted);
    m_sizeBox->setEnabled(resizes && !scripted);
    m_noEnlarge->setEnabled(resizes && !scripted);
    m_scriptEdit->setEnabled(scripted);
    m_scriptFromSettings->setEnabled(scripted);
    const Recipe r = currentRecipe();
    m_qualitySlider->setEnabled(r.usesQuality() && !scripted);
    m_qualityLabel->setEnabled(r.usesQuality() && !scripted);
    m_qualityValue->setEnabled(r.usesQuality() && !scripted);
    QString hint;
    if (r.format == FormatJpg) hint = i18n("JPG has no transparency: transparent parts become white.");
    else if (r.format == FormatPng) hint = i18n("PNG keeps transparency. The file is not made smaller by quality.");
    else if (r.format == FormatWebPLossless) hint = i18n("WebP, lossless: keeps transparency and every pixel; the file is usually smaller than a PNG.");
    else hint = i18n("WebP, lossy: keeps transparency; a smaller file than lossless, with a little loss of detail.");
    if (!webpAvailable() && (r.format == FormatWebPLossless || r.format == FormatWebPLossy)) hint += QLatin1Char(' ') + i18n("This version of Krimble cannot write WebP: choose another format.");
    hint += QLatin1Char('\n') + i18n("Example: photo.png becomes %1", outputName(QStringLiteral("photo.png"), r));
    hint += QLatin1Char('\n') + i18n("An animated GIF or WebP stays animated when it is saved as WebP; as JPG or PNG only its first frame is saved. To save every frame as its own picture, use a script with the line: frames");
    m_hint->setText(hint);
    m_deleteRecipeButton->setEnabled(m_recipeCombo->currentIndex() >= 0 && m_recipeCombo->currentIndex() < m_recipes.size() && !m_recipes.at(m_recipeCombo->currentIndex()).builtIn);
}

KrimbleBatch::Recipe KrimbleBatchDialog::currentRecipe() const
{
    KrimbleBatch::Recipe r;
    r.resize = m_resizeModes->checkedId();
    r.size = m_sizeBox->value();
    r.noEnlarge = m_noEnlarge->isChecked();
    r.format = m_formatCombo->currentIndex();
    r.quality = m_qualitySlider->value();
    r.suffix = m_suffixEdit->text().trimmed();
    if (m_useScript->isChecked()) r.script = m_scriptEdit->toPlainText();
    const int index = m_recipeCombo->currentIndex();
    if (index >= 0 && index < m_recipes.size()) r.name = m_recipes.at(index).name;
    return r;
}

void KrimbleBatchDialog::saveRecipeAs()
{
    bool ok = false;
    const int index = m_recipeCombo->currentIndex();
    const QString suggestion = (index >= 0 && index < m_recipes.size() && !m_recipes.at(index).builtIn) ? m_recipes.at(index).name : QString();
    const QString name = QInputDialog::getText(this, i18n("Save recipe"), i18n("A name for this recipe:"), QLineEdit::Normal, suggestion, &ok).trimmed();
    if (!ok || name.isEmpty()) return;
    for (const KrimbleBatch::Recipe &r : m_recipes) {
        if (r.builtIn && r.name.compare(name, Qt::CaseInsensitive) == 0) {
            QMessageBox::information(this, i18n("Save recipe"), i18n("A built-in recipe has that name. Please choose another."));
            return;
        }
    }
    KrimbleBatch::Recipe r = currentRecipe();
    r.name = name;
    r.builtIn = false;
    bool replaced = false;
    for (int i = 0; i < m_recipes.size(); ++i) {
        if (!m_recipes.at(i).builtIn && m_recipes.at(i).name.compare(name, Qt::CaseInsensitive) == 0) { m_recipes[i] = r; replaced = true; }
    }
    if (!replaced) m_recipes.append(r);
    KrimbleBatch::saveUserRecipes(m_recipes);
    fillRecipeCombo(name);
}

void KrimbleBatchDialog::deleteRecipe()
{
    const int index = m_recipeCombo->currentIndex();
    if (index < 0 || index >= m_recipes.size() || m_recipes.at(index).builtIn) return;
    if (QMessageBox::question(this, i18n("Delete recipe"), i18n("Delete the recipe \"%1\"?", m_recipes.at(index).name)) != QMessageBox::Yes) return;
    m_recipes.removeAt(index);
    KrimbleBatch::saveUserRecipes(m_recipes);
    fillRecipeCombo();
}

// one animated picture: every frame gets the steps of the program; then it is written as an animated WebP, or as separate numbered pictures ("frames"),
// or, for JPG and PNG (which cannot move), as its first frame only
bool KrimbleBatchDialog::processAnimation(const QString &path, KrimbleBatch::Animation animation, const KrimbleBatch::Program &program, int format, const QString &dirPath)
{
    using namespace KrimbleBatch;
    if (program.fps > 0) {
        for (Frame &f : animation.frames) f.delayMs = qMax(1, qRound(1000.0 / program.fps));
    }
    if (program.loop >= 0) animation.loopCount = program.loop;
    for (Frame &f : animation.frames) f.image = runProgram(f.image, program, format);
    const auto store = [&](const QByteArray &bytes, const QString &name) {
        const QString temp = dirPath + QLatin1Char('/') + name;
        QFile file(temp);
        bool stored = false;
        if (file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size()) {
            file.close();
            stored = m_save ? m_save(temp, mimeOf(format), name, program.folder) : false;
        }
        QFile::remove(temp);
        return stored;
    };
    QByteArray bytes;
    if (program.framesOut) {
        for (int i = 0; i < animation.frames.size(); ++i) {
            if (!encodeAs(animation.frames.at(i).image, format, program.quality, &bytes)) return false;
            if (!store(bytes, outputNameFor(path, program, i + 1))) return false;
        }
        return true;
    }
    if (format == FormatWebPLossless || format == FormatWebPLossy) {
        if (!encodeAnimation(animation, format, program.quality, &bytes)) return false;
    } else if (!encodeAs(animation.frames.first().image, format, program.quality, &bytes)) {
        return false;
    }
    return store(bytes, outputNameFor(path, program));
}

void KrimbleBatchDialog::runOn(const QStringList &files)
{
    using namespace KrimbleBatch;
    if (files.isEmpty()) return;
    Program program;
    QString error;
    if (!buildProgram(&program, &error)) {
        m_status->setText(i18n("Script: %1", error));
        return;
    }
    m_startButton->setEnabled(false);
    m_closeButton->setEnabled(false);
    m_cancelButton->setEnabled(true);
    m_bar->setVisible(true);
    *m_cancelRequested = false;
    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/batch");
    QDir().mkpath(dirPath);
    const QString where = m_where + QLatin1Char('/') + program.folder;
    QPointer<KrimbleBatchDialog> guard(this);
    int done = 0, failed = 0;
    for (int i = 0; i < files.size(); ++i) {
        m_status->setText(i18n("Picture %1 of %2...", i + 1, files.size()));
        m_bar->setValue(100 * i / files.size());
        QCoreApplication::processEvents();
        if (!guard) return;                     // the window was closed (Android's back button) while a picture was processed
        if (*m_cancelRequested) break;
        const int format = resolveFormat(program, files.at(i));
        if ((format == FormatWebPLossless || format == FormatWebPLossy) && !webpAvailable()) { ++failed; continue; }   // this build cannot write WebP
        // an animated GIF or WebP: kept as an animated WebP, or written frame by frame, or (JPG, PNG) its first frame
        const QString ext = QFileInfo(files.at(i)).suffix().toLower();
        if (ext == QLatin1String("gif") || ext == QLatin1String("webp")) {
            Animation animation;
            if (loadAnimation(files.at(i), &animation) && animation.frames.size() > 1) {
                if (processAnimation(files.at(i), animation, program, format, dirPath)) ++done; else ++failed;
                continue;
            }
            if (ext == QLatin1String("gif") && !gifReadable()) { ++failed; continue; }   // this build has no GIF reader
        }
        QImage image = loadPicture(files.at(i));
        if (image.isNull()) { ++failed; continue; }
        image = runProgram(image, program, format);
        QByteArray bytes;
        if (!encodeAs(image, format, program.quality, &bytes)) { ++failed; continue; }
        const QString name = outputNameFor(files.at(i), program);
        const QString temp = dirPath + QLatin1Char('/') + name;
        QFile file(temp);
        bool stored = false;
        if (file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size()) {
            file.close();
            stored = m_save ? m_save(temp, mimeOf(format), name, program.folder) : false;
        }
        QFile::remove(temp);
        if (stored) ++done; else ++failed;
    }
    if (!guard) return;
    const bool wasCancelled = *m_cancelRequested;
    m_bar->setValue(wasCancelled ? m_bar->value() : 100);
    m_status->setText(wasCancelled ? i18n("Cancelled: %1 saved in %2, %3 skipped, the rest not processed.", done, where, failed)
                                   : i18n("Done: %1 saved in %2, %3 skipped.", done, where, failed));
    m_cancelButton->setEnabled(false);
    m_closeButton->setEnabled(true);
    m_startButton->setEnabled(true);
}
