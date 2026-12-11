// Draws the Krimble Help window offscreen, as a phone would show it, and writes pictures of it.
// Usage: help_dialog OUTDIR WIDTH HEIGHT [part to go to] [word to find]
#include "KrimbleHelpDialog.h"
#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QDir>
#include <QImage>
#include <QPushButton>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTextImageFormat>
#include <QUrl>
#include <QPalette>
#include <QStyleFactory>
#include <QTextStream>

int main(int argc, char **argv)
{
    if (argc < 4) return 1;
    QApplication app(argc, argv);
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QPalette pal;
    pal.setColor(QPalette::Window, QColor("#363954")); pal.setColor(QPalette::WindowText, QColor("#e6e6ee"));
    pal.setColor(QPalette::Base, QColor("#2a2c44")); pal.setColor(QPalette::Text, QColor("#e6e6ee"));
    pal.setColor(QPalette::Button, QColor("#434766")); pal.setColor(QPalette::ButtonText, QColor("#e6e6ee"));
    pal.setColor(QPalette::Highlight, QColor("#4f7396")); pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::Link, QColor("#8fb8ff"));
    app.setPalette(pal);
    app.setStyleSheet(QStringLiteral(
        "QTextBrowser { background-color: #2a2c44; color: #e6e6ee; } "
        "QPushButton { background-color: #434766; color: #e6e6ee; padding: 4px 16px; }"));
    QFont f = app.font(); f.setPointSizeF(13); app.setFont(f);
    QTextStream out(stdout);
    const QString outDir = QString::fromUtf8(argv[1]);
    QDir().mkpath(outDir);
    const QString handbook = KrimbleHelpDialog::handbookText();
    if (handbook.isEmpty()) return 2;
    KrimbleHelpDialog dialog(nullptr, handbook);
    dialog.resize(atoi(argv[2]), atoi(argv[3]));
    dialog.show();
    for (int i = 0; i < 5; ++i) app.processEvents();
    auto *paper = dialog.findChild<QTextBrowser*>(QStringLiteral("krimbleHelpPaper"));
    auto *close = dialog.findChild<QPushButton*>(QStringLiteral("krimbleHelpClose"));
    if (!paper || !close || close->height() < 44 || close->width() >= dialog.width() / 2) return 3;
    if (paper->palette().color(QPalette::Base) != Qt::white || paper->palette().color(QPalette::Text) != Qt::black) return 4;
    if (dialog.width() != atoi(argv[2])) return 5;

    int images = 0;
    for (QTextBlock b = paper->document()->begin(); b.isValid(); b = b.next()) {
        for (auto i = b.begin(); !i.atEnd(); ++i) {
            const QTextCharFormat format = i.fragment().charFormat();
            if (!format.isImageFormat()) continue;
            const QUrl url(format.toImageFormat().name());
            const QVariant resource = paper->document()->resource(QTextDocument::ImageResource, url);
            const QImage img = qvariant_cast<QImage>(resource);
            if (!url.toString().startsWith(QLatin1String("qrc:/")) || img.isNull() ||
                img.width() + 2 * paper->document()->documentMargin() > paper->viewport()->width()) {
                out << "Invalid or too-wide image: " << url.toString() << "\n";
                return 6;
            }
            ++images;
        }
    }
    if (images < 10) return 7;
    out << "Loaded " << images << " embedded illustrations; black on white; compact Close.\n";
    dialog.grab().save(outDir + "/help_top.png");
    if (argc > 4) {
        QComboBox *parts = dialog.findChild<QComboBox*>();
        const int index = parts->findText(QString::fromUtf8(argv[4]));
        out << "part '" << argv[4] << "' at list index " << index << "\n";
        if (index <= 0) return 8;
        parts->setCurrentIndex(index); emit parts->activated(index);
        if (paper->textCursor().block().text() != QString::fromUtf8(argv[4])) return 9;
        for (int i = 0; i < 5; ++i) app.processEvents();
        dialog.grab().save(outDir + "/help_part.png");
    }
    if (argc > 5) {
        QLineEdit *find = dialog.findChild<QLineEdit*>();
        find->setText(QString::fromUtf8(argv[5]));
        for (int i = 0; i < 5; ++i) app.processEvents();
        if (!paper->textCursor().hasSelection() ||
            paper->textCursor().selectedText().compare(QString::fromUtf8(argv[5]), Qt::CaseInsensitive)) return 10;
        dialog.grab().save(outDir + "/help_find.png");
    }
    close->click();
    if (dialog.isVisible()) return 11;
    return 0;
}
