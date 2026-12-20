#include "KrimbleOpenRecentDialog.h"
#include <QApplication>
#include <QLabel>
#include <QStandardItemModel>
#include <QTimer>
#include <cassert>
#include <cstdio>
using KrimbleOpenRecent::choose;
using KrimbleOpenRecent::Choice;
static void addHistory(QStandardItemModel &history, const QString &label, const QUrl &url, const QString &tip) {
    auto *item=new QStandardItem(label);
    item->setData(url,Qt::UserRole+1);item->setData(tip,Qt::ToolTipRole);history.appendRow(item);
}
int main(int argc,char **argv){
    QApplication app(argc,argv);
    QWidget win;win.resize(360,600);win.show();
    // The actual dashboard-hiding statements are also checked on a styled parent.
    QWidget page(&win);page.resize(win.size());
    auto *old=new QVBoxLayout(&page);
    auto *recent=new QPushButton("Recent tile",&page);old->addWidget(recent);
    auto *news=new QLabel("News",&page);old->addWidget(news);
    auto *dashboard = new QWidget(&page);
    dashboard->setLayout(page.layout());
    dashboard->hide();
    page.show();app.processEvents();
    assert(page.isVisible() && !recent->isVisible() && !news->isVisible());
    recent->show();news->show();app.processEvents();
    assert(!recent->isVisible() && !news->isVisible());
    QStandardItemModel history;
    assert(choose(&win,history).type==Choice::Browse);
    addHistory(history,"Local file",QUrl::fromLocalFile("/test/local.kra"),"/test/local.kra");
    addHistory(history,"Provider file",QUrl("content://provider/document/some%20file.kra"),QString());
    addHistory(history,"Missing path",QUrl(),QString());
    auto dialog=[] {
        auto *m=qobject_cast<QDialog *>(QApplication::activeModalWidget());
        assert(m && m->objectName()=="krimbleOpenRecent");return m;
    };
    QTimer::singleShot(0,&win,[&]{
        auto *d=dialog();auto *box=d->findChild<QDialogButtonBox*>();assert(box && !box->button(QDialogButtonBox::Open)->isEnabled());
        auto *browse=d->findChild<QPushButton*>("krimbleOpenBrowse");assert(browse);browse->click();
    });
    assert(choose(&win,history).type==Choice::Browse);
    QTimer::singleShot(0,&win,[&]{
        dialog()->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Cancel)->click();
    });
    assert(choose(&win,history).type==Choice::Cancel);
    for (int idx=0;idx<2;++idx) {
        QTimer::singleShot(0,&win,[&]{
            auto *d=dialog();auto *list=d->findChild<QListWidget*>("krimbleOpenRecentList");
            assert(list && list->count()==2);
            list->setCurrentRow(idx);
            auto *open=d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Open);
            assert(open->isEnabled());open->click();
        });
        auto result=choose(&win,history);
        assert(result.type==Choice::Recent);
        assert(result.path==(idx==0 ? "/test/local.kra" : "content://provider/document/some%20file.kra"));
    }
    puts("Blank dashboard, empty history, Browse, Cancel, local path, and Android provider URI checks passed.");
}
