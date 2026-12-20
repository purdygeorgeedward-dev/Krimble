#include "KrimbleButtonStyle.h"
#include "KrimbleDialogButtonRows.h"
#include <QApplication>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QStyleFactory>
#include <cassert>
#include <cstdio>
static QImage paint(KrimbleButtonStyle *style, QPushButton &b, QStyle::State state) {
 QStyleOptionButton o;
 o.initFrom(&b); o.rect=QRect(0,0,90,40); o.text=b.text(); o.state=state;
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
 QPushButton shortButton("&RGB",&dialog), longButton("Remove",&dialog), glyph("★",&dialog),
 four("RGBA",&dialog), fourWithAmp("A&&BC",&dialog), five("ABCDE",&dialog);
 for(auto *b: {&shortButton,&glyph,&four,&fourWithAmp}) {
    assert(count(paint(style,*b,QStyle::State_Enabled))==0);
    auto img=paint(style,*b,QStyle::State_Enabled|QStyle::State_On);
    assert(qAlpha(img.pixel(45,20))==255 && qAlpha(img.pixel(0,20))==0);
    assert(count(paint(style,*b,QStyle::State_Enabled|QStyle::State_HasFocus))>0);
 }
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
 assert(count(arIm)>0 && count(arIm)<220);
 printf("Borderless caption, glyph, focus, active, exceptions, arrow rendering passed.\n");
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
