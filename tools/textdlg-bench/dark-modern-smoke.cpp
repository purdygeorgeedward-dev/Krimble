#include "KrimbleModernStyle.h"
#include "KrimbleModernLightStyle.h"
#include <QApplication>
#include <QAbstractItemView>
#include <QComboBox>
#include <QCheckBox>
#include <QDateEdit>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFontComboBox>
#include <QGridLayout>
#include <QImage>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QSettings>
#include <QSpinBox>
#include <QStyleFactory>
#include <QTextEdit>
#include <cassert>
#include <cstdio>
static int pixels(QWidget *w, const QColor &c) {
    const auto im=w->grab().toImage().convertToFormat(QImage::Format_RGB32);
    int n=0;
    for(int y=0;y<im.height();++y)for(int x=0;x<im.width();++x)n+=im.pixel(x,y)==c.rgb();
    return n;
}
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    app.setStyle(QStyleFactory::create("Fusion"));
    const QString scheme = argc > 1 ? QString::fromLocal8Bit(argv[1])
                                    : QStringLiteral("krita/data/themes/KrimbleModern.colors");
    QSettings cfg(scheme,QSettings::IniFormat);
    assert((cfg.value("Colors:View/BackgroundNormal").toStringList()==QStringList{"0","0","0"}));
    assert((cfg.value("Colors:View/ForegroundNormal").toStringList()==QStringList{"242","242","242"}));
    assert((cfg.value("Colors:Window/BackgroundNormal").toStringList()==QStringList{"44","44","44"}));
    app.setStyleSheet(krimbleModernStyleSheet());
    QDialog d;
    QGridLayout grid(&d);
    QLineEdit line("Text"); QLineEdit disabled("Disabled"); disabled.setEnabled(false);
    QSpinBox spin; QDoubleSpinBox decimal; QDateEdit date; QFontComboBox font;
    QComboBox combo; combo.addItems({"One","Two","Three"});
    QComboBox editable; editable.setEditable(true); editable.addItems({"Editable","Option"});
    QPlainTextEdit plain("Plain text"); plain.setFixedHeight(54);
    QTextEdit rich("Rich text"); rich.setFixedHeight(54);
    QListWidget list; list.addItems({"First","Second"}); list.setFixedHeight(57);
    QCheckBox check("Check");
    QList<QWidget*> controls={&line,&disabled,&spin,&decimal,&date,&font,&combo,&editable,&plain,&rich,&list,&check};
    for(int i=0;i<controls.size();++i)grid.addWidget(controls.at(i),i/2,i%2);
    d.resize(470,300);d.show();app.processEvents();
    for(int i=0;i<controls.size()-1;++i) {
        auto *w=controls.at(i); const auto im=w->grab();
        fprintf(stdout,"%s black=%d\n",w->metaObject()->className(),pixels(w,Qt::black));
        assert(pixels(w,Qt::black)>im.width()*im.height()/4);
    }
    assert(pixels(&line,QColor("#f2f2f2"))>0);
    assert(pixels(&disabled,QColor("#a0a0a0"))>0);
    assert(pixels(&check,Qt::black)>30);
    combo.showPopup();app.processEvents();
    assert(combo.view()->isVisible() && pixels(combo.view()->viewport(),Qt::black)>100);
    combo.hidePopup();
    app.setStyleSheet(krimbleModernLightStyleSheet());app.processEvents();
    assert(pixels(&line,Qt::white)>100 && pixels(&combo,Qt::white)>100);
    fprintf(stdout,"Dark fields, disabled text, checkbox, combo popup, and Light Modern isolation passed.\n");
}
