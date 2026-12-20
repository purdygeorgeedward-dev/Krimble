#include "KrimbleTextDialog.h"
#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyleFactory>
#include <QToolButton>
#include <QLayout>
#include <QLabel>
#include <cassert>
#include <cstdio>
int main(int argc, char **argv) {
    if (argc != 4) return 2; // orientation, width, height
    QApplication app(argc, argv);
    app.setStyle(QStyleFactory::create("Fusion"));
    auto f=app.font(); f.setPointSizeF(13); app.setFont(f);
    auto pal = app.palette(); pal.setColor(QPalette::Window,QColor("#282828"));
    pal.setColor(QPalette::Base,QColor("#1d1d1d")); pal.setColor(QPalette::Text,QColor("#eeeeee"));
    pal.setColor(QPalette::WindowText,QColor("#eeeeee")); pal.setColor(QPalette::Button,QColor("#3b3b3b"));
    pal.setColor(QPalette::ButtonText,QColor("#eeeeee")); pal.setColor(QPalette::Highlight,QColor("#376ba2"));
    pal.setColor(QPalette::HighlightedText,Qt::white); app.setPalette(pal);
    qputenv("KRIMBLE_TEXTDLG_COMPACT","1");
    const char *rotation = argv[1]; qputenv("KRIMBLE_TEXTDLG_ORIENTATION",rotation);
    KrimbleTextStyle defaults;
    defaults.family = "DejaVu Sans";
    auto dlg = KrimbleTextDialog(nullptr, "Text sample", defaults, false, Qt::yellow);
    dlg.resize(atoi(argv[2]),atoi(argv[3])); dlg.show(); app.processEvents();
    auto edit=dlg.findChild<QPlainTextEdit*>("krimbleTextEditor");
    auto sc=dlg.findChild<QScrollArea*>("krimbleTextControls");
    auto font=dlg.findChild<QComboBox*>("krimbleTextFont");
    auto size=dlg.findChild<QDoubleSpinBox*>("krimbleTextSize");
    auto color=dlg.findChild<QToolButton*>("krimbleTextColor");
    assert(edit && sc && font && size && color);
    printf("%s %d×%d editor=%dx%d controls=%d viewport=%d min=%d scrollbar=%d\n",rotation,dlg.width(),dlg.height(),edit->width(),edit->height(),sc->widget()->width(),sc->viewport()->width(),sc->widget()->minimumSizeHint().width(),sc->verticalScrollBar()->width());
    fflush(stdout);
    assert(dlg.width()==atoi(argv[2]) && dlg.height()==atoi(argv[3]));
    assert(edit->height() >= edit->fontMetrics().height()*3);
    assert(font->y()==size->y() && size->y()==color->y());
    assert(font->geometry().right()<size->x() && size->geometry().right()<color->x());
    assert(sc->widget()->width()<=sc->viewport()->width());
    assert(sc->verticalScrollBar()->width()==11);
    QToolButton *bold = nullptr; int formats = 0, formatY = -1;
    for (auto *button : dlg.findChildren<QToolButton*>()) {
        if (!QStringList{"Bold","Italic","Underline","Strikethrough","Change case"}.contains(button->accessibleName())) continue;
        if (button->accessibleName()=="Bold") bold=button;
        if (formatY < 0) formatY=button->y();
        assert(button->y()==formatY && button->width()==38); ++formats;
    }
    assert(bold && formats==5);
    const QStringList alignmentNames{"Align left", "Align center", "Align right", "Justify"};
    int alignmentCount = 0, alignmentY = -1;
    for (const auto *button : dlg.findChildren<QToolButton*>()) {
        if (!alignmentNames.contains(button->accessibleName())) continue;
        if (alignmentY < 0) alignmentY = button->y();
        assert(button->y() == alignmentY && !button->icon().isNull());
        ++alignmentCount;
    }
    assert(alignmentCount == 4);
    QStringList shortSpacingLabels;
    for (const auto *label : dlg.findChildren<QLabel*>()) {
        assert(label->text() != "Alignment");
        if (QStringList{"Letter", "Line", "Kerning"}.contains(label->text())) {
            assert(label->buddy());
            shortSpacingLabels.append(label->text());
        }
    }
    shortSpacingLabels.sort();
    assert((shortSpacingLabels == QStringList{"Kerning", "Letter", "Line"}));
    const QImage off = bold->grab().toImage();
    bold->click(); app.processEvents(); assert(dlg.style().bold);
    const QImage on = bold->grab().toImage();
    assert(off.pixelColor(5,20)!=on.pixelColor(5,20));
    const int y = edit->mapTo(&dlg,QPoint()).y();
    if (sc->verticalScrollBar()->maximum()>0) sc->verticalScrollBar()->setValue(sc->verticalScrollBar()->maximum());
    app.processEvents(); assert(edit->mapTo(&dlg,QPoint()).y()==y);
    int footerY = -1, foot = 0;
    for (auto *b : dlg.findChildren<QPushButton*>()) {
        if (!QStringList{"Reset","Cancel","OK"}.contains(b->text())) continue;
        if (footerY < 0) footerY=b->y();
        assert(b->y()==footerY); ++foot;
    }
    assert(foot==3);
    sc->verticalScrollBar()->setValue(0); edit->setFocus(); app.processEvents();
    edit->setPlainText("Here’s space to write.\nThe formatting controls stay below.");
    app.processEvents();
    dlg.grab().save(QString("text-tool-%1-%2.png").arg(rotation).arg(dlg.width()));
}
