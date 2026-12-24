#include "KrimbleButtonStyle.h"
#include "KrimbleDialogButtonRows.h"
#include "../../libs/ui/krimble/KrimbleNumericInput.h"
#include "../../libs/ui/KrimbleCommonStyle.h"
#include <QApplication>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QStyleFactory>
#include <cassert>
#include <cstdio>
static QImage paint(KrimbleButtonStyle *style, QPushButton &b, QStyle::State state) {
 QStyleOptionButton o;
 o.initFrom(&b); o.rect=QRect(0,0,90,40); o.text=b.text(); o.icon=b.icon(); o.iconSize=b.iconSize(); o.state=state;
 QImage im(90,40,QImage::Format_ARGB32_Premultiplied); im.fill(Qt::transparent);
 QPainter p(&im); style->drawPrimitive(QStyle::PE_PanelButtonCommand,&o,&p,&b); p.end(); return im;
}
static int count(const QImage &im) {
 int pixels=0;for(int y=0;y<im.height();++y)for(int x=0;x<im.width();++x)pixels+=qAlpha(im.pixel(x,y))!=0;return pixels;
}
int main(int argc,char **argv) {
 QApplication app(argc,argv);
 auto *style=new KrimbleButtonStyle(QStyleFactory::create("Fusion"));
 app.setStyle(style);
 QDialog dialog;
 // Direct numeric input remains editable while the platform's edit menu
 // and cursor handles are suppressed. Ordinary text inputs are untouched.
 QSpinBox intField(&dialog); intField.setRange(-10, 10);
 QDoubleSpinBox decimalField(&dialog); decimalField.setRange(-1.0, 1.0);
 QSpinBox unsignedField(&dialog); unsignedField.setRange(0, 100);
 QLineEdit validated(&dialog); validated.setValidator(new QIntValidator(0, 100, &validated));
 QLineEdit ordinary(&dialog); ordinary.setText("filename");
 auto originalHints = ordinary.inputMethodHints();
 for (QWidget *field : QList<QWidget *>{&intField,&decimalField,&unsignedField,&validated}) {
    assert(KrimbleNumericInput::configure(field));
    assert(field->inputMethodHints().testFlag(Qt::ImhNoEditMenu));
    assert(field->inputMethodHints().testFlag(Qt::ImhNoTextHandles));
    assert(field->contextMenuPolicy()==Qt::PreventContextMenu);
 }
 assert(unsignedField.inputMethodHints().testFlag(Qt::ImhDigitsOnly));
 assert(intField.inputMethodHints().testFlag(Qt::ImhFormattedNumbersOnly));
 assert(decimalField.inputMethodHints().testFlag(Qt::ImhFormattedNumbersOnly));
 assert(!KrimbleNumericInput::configure(&ordinary) && ordinary.inputMethodHints()==originalHints);
 assert(!intField.isReadOnly() && !decimalField.isReadOnly());
 intField.setValue(3);intField.stepUp();assert(intField.value()==4);
 decimalField.setSingleStep(.1);decimalField.setValue(.2);decimalField.stepUp();assert(qAbs(decimalField.value()-.3)<.0001);
 assert(intField.findChild<QLineEdit *>()->inputMethodHints().testFlag(Qt::ImhNoEditMenu));
 assert(!krimbleNumericStepperStyleSheet().isEmpty());
 QPushButton shortButton("&RGB",&dialog), longButton("Remove",&dialog), glyph("★",&dialog),
 four("RGBA",&dialog), fourWithAmp("A&&BC",&dialog), five("ABCDE",&dialog);
 for(auto *b: {&shortButton,&glyph,&four,&fourWithAmp}) {
    assert(count(paint(style,*b,QStyle::State_Enabled))==0);
    auto img=paint(style,*b,QStyle::State_Enabled|QStyle::State_On);
    assert(qAlpha(img.pixel(45,20))==255 && qAlpha(img.pixel(0,20))==0);
    assert(count(paint(style,*b,QStyle::State_Enabled|QStyle::State_HasFocus))>0);
 }
 QPushButton iconOnly("",&dialog);
 QPixmap iconPixmap(12,12); iconPixmap.fill(Qt::black);
 iconOnly.setIcon(QIcon(iconPixmap));
 assert(count(paint(style,iconOnly,QStyle::State_Enabled))==0);
 assert(count(paint(style,longButton,QStyle::State_Enabled))>0);
 assert(count(paint(style,five,QStyle::State_Enabled))>0);
 QDialogButtonBox box(QDialogButtonBox::Ok|QDialogButtonBox::No,&dialog);
 assert(count(paint(style,*box.button(QDialogButtonBox::No),QStyle::State_Enabled))>0);
 shortButton.setProperty("krimbleKeepOutline",true);
 assert(count(paint(style,shortButton,QStyle::State_Enabled))>0);
 QToolButton arrow(&dialog);
 arrow.setArrowType(Qt::LeftArrow);
 QStyleOptionToolButton ar;
 ar.initFrom(&arrow); ar.rect=QRect(0,0,40,40); ar.state=QStyle::State_Enabled;
 ar.features=QStyleOptionToolButton::Arrow; ar.arrowType=Qt::LeftArrow;
 QImage arIm(40,40,QImage::Format_ARGB32_Premultiplied); arIm.fill(Qt::transparent);
 QPainter a(&arIm); style->drawComplexControl(QStyle::CC_ToolButton,&ar,&a,&arrow); a.end();
 // Native directional arrows must keep the face at rest, not just a glyph.
 assert(qAlpha(arIm.pixel(1,1))==255 && count(arIm)>220);
 QToolButton flatArrow(&dialog); flatArrow.setArrowType(Qt::LeftArrow); flatArrow.setAutoRaise(true);
 QImage flatFace(40,40,QImage::Format_ARGB32_Premultiplied); flatFace.fill(Qt::transparent);
 QPainter flatPainter(&flatFace); style->drawComplexControl(QStyle::CC_ToolButton,&ar,&flatPainter,&flatArrow); flatPainter.end();
 assert(qAlpha(flatFace.pixel(1,1))==0);
 QPushButton anchor("",&dialog);
 anchor.setProperty("krimbleDirectionalButton",true);
 anchor.setFixedSize(25,25);
 for(auto state : {QStyle::State(QStyle::State_Enabled), QStyle::State(QStyle::State_Enabled|QStyle::State_On), QStyle::State(QStyle::State_None)}) {
    QStyleOptionButton o;
    o.initFrom(&anchor); o.rect=QRect(0,0,25,25); o.state=state;
    QImage tile(25,25,QImage::Format_ARGB32_Premultiplied); tile.fill(Qt::transparent);
    QPainter p(&tile); style->drawPrimitive(QStyle::PE_PanelButtonCommand,&o,&p,&anchor); p.end();
    assert(qAlpha(tile.pixel(1,1))==255 && qAlpha(tile.pixel(12,12))==255);
    assert(style->sizeFromContents(QStyle::CT_PushButton,&o,QSize(15,15),&anchor)==style->baseStyle()->sizeFromContents(QStyle::CT_PushButton,&o,QSize(15,15),&anchor));
 }
 QTabBar tabs(&dialog);
 QToolButton tabScroll(&tabs); tabScroll.setArrowType(Qt::RightArrow);
 QStyleOptionToolButton scrollOpt;
 scrollOpt.initFrom(&tabScroll); scrollOpt.rect=QRect(0,0,24,24); scrollOpt.state=QStyle::State_Enabled;
 QImage tabFace(24,24,QImage::Format_ARGB32_Premultiplied); tabFace.fill(Qt::transparent);
 QPainter tabPainter(&tabFace); style->drawPrimitive(QStyle::PE_PanelButtonTool,&scrollOpt,&tabPainter,&tabScroll); tabPainter.end();
 assert(qAlpha(tabFace.pixel(1,1))==255);
 printf("Borderless captions, glyphs, focus, active states, exceptions and directional bevels passed.\\n");
 constexpr int width=84;
 auto setup=[&](QDialog &d,int n,int spacerAt=-1){
    auto *body=new QVBoxLayout(&d);
    auto *row=new QHBoxLayout;
    row->setSpacing(6); body->addLayout(row);
    for(int i=0;i<n;++i){
       if(i==spacerAt)row->addStretch(1);
       auto *b=new QPushButton(QString("Action %1").arg(i+1), &d);
       b->setMinimumWidth(width); row->addWidget(b);
    }
    d.show();app.processEvents();
    return row;
 };
 {QDialog d;auto *r=setup(d,3);assert(KrimbleDialogButtonRows::fit(r,320)); assert(r->count()==3);}
 {QDialog d;auto *r=setup(d,4);assert(KrimbleDialogButtonRows::fit(r,210)); auto *flow=r->itemAt(0)->layout();assert(flow && flow->count()==2);for(int i=0;i<2;++i)assert(flow->itemAt(i)->layout()->count()==3);}
 {QDialog d;auto *r=setup(d,3,1);assert(KrimbleDialogButtonRows::fit(r,210));auto *flow=r->itemAt(0)->layout();assert(flow && flow->count()==2);assert(flow->itemAt(0)->layout()->count()==2 && flow->itemAt(1)->layout()->count()==3);}
 {QDialog d;auto *r=setup(d,3);assert(KrimbleDialogButtonRows::fit(r,90));auto *flow=r->itemAt(0)->layout();assert(flow && flow->count()==3);}
 {QDialog d;auto *r=setup(d,2);r->addWidget(new QLineEdit(&d));assert(!KrimbleDialogButtonRows::fit(r,320));}
 printf("Wide rows, compact wrapping, paired footer, narrow fallback, mixed rows passed.\n");
}
