// KRIMBLE 2026-12-07 (his words, Dec 6: "Do shape extras, then multi point gradient tool, then virtual screens
// (up to 4 depending on resources), then 3d color triangle."; Nov 21 spec: "Dots make sense.").
//
// Virtual screens: up to 4 screens, each remembering one image and its own panel layout.
// Page dots sit at the bottom centre of the image area; a tap on a dot switches screens.
// The number of screens follows the device's memory: 4 at 7.5 GB or more, 3 at 5.5 GB or more, otherwise 2.
//
// No watcher and no event filter: the dots live inside KrimbleScreenStack (the main window's own
// central stacked widget), which places them from its own resizeEvent.

#include <QMainWindow>
#include <QMdiArea>
#include <QMouseEvent>
#include <QStackedWidget>
#include <QTextStream>

static int krimbleVirtualScreenCount()
{
    static int count = 0;
    if (count) return count;
    count = 2;
    QFile f(QStringLiteral("/proc/meminfo"));
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&f);
        while (!in.atEnd()) {
            const QString line = in.readLine();
            if (line.startsWith(QLatin1String("MemTotal:"))) {
                const qint64 kb = line.section(QLatin1Char(' '), 1, -1, QString::SectionSkipEmpty).section(QLatin1Char(' '), 0, 0).toLongLong();
                const qreal gb = kb / (1024.0 * 1024.0);
                count = gb >= 7.5 ? 4 : (gb >= 5.5 ? 3 : 2);
                break;
            }
        }
    }
    return count;
}

class KrimbleScreenDots : public QWidget
{
public:
    explicit KrimbleScreenDots(QWidget *parent)
        : QWidget(parent)
        , m_screens(krimbleVirtualScreenCount())
    {
        setAttribute(Qt::WA_TranslucentBackground);
        setFocusPolicy(Qt::NoFocus);
        setFixedSize(m_screens.size() * kCell, kCell);
        setToolTip(QStringLiteral("Screens"));
    }

    static const int kCell = 28;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        // A pill behind the dots, in the theme's own colours, so the dots read over any image.
        QColor back = palette().color(QPalette::Window);
        back.setAlpha(200);
        p.setPen(Qt::NoPen);
        p.setBrush(back);
        p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 4.5, -0.5, -4.5), (kCell - 9) / 2.0, (kCell - 9) / 2.0);

        const QColor ink = palette().color(QPalette::WindowText);
        for (int i = 0; i < m_screens.size(); ++i) {
            const QPointF c((i + 0.5) * kCell, kCell / 2.0);
            if (i == m_current) {
                p.setPen(Qt::NoPen);
                p.setBrush(ink);
                p.drawEllipse(c, 5.0, 5.0);
            } else {
                p.setPen(QPen(ink, 1.5));
                p.setBrush(m_screens[i].state.isEmpty() ? Qt::NoBrush : QBrush(QColor(ink.red(), ink.green(), ink.blue(), 90)));
                p.drawEllipse(c, 4.25, 4.25);
            }
        }
    }

    void mousePressEvent(QMouseEvent *e) override
    {
        const int i = qBound(0, int(e->pos().x() / kCell), m_screens.size() - 1);
        switchTo(i);
        e->accept();
    }

private:
    struct Screen {
        QPointer<KisView> view;
        QByteArray state;
    };

    void switchTo(int target)
    {
        if (target == m_current) return;
        KisMainWindow *mw = qobject_cast<KisMainWindow *>(window());
        if (!mw) return;

        // Keep what this screen shows now: its image and its panel layout.
        // m_screens[m_current].view = mw->activeKisView();   // build 91 failed: activeKisView() is private
        m_screens[m_current].view = mw->activeView();
        m_screens[m_current].state = mw->saveState();

        m_current = target;
        Screen &s = m_screens[m_current];
        if (!s.state.isEmpty()) mw->restoreState(s.state);
        if (s.view) {
            QMdiSubWindow *sub = qobject_cast<QMdiSubWindow *>(s.view->parentWidget());
            if (sub && sub->mdiArea()) sub->mdiArea()->setActiveSubWindow(sub);
        }
        // A screen used for the first time starts from the screen it was opened from;
        // whatever image and panels it holds when it is left are what it remembers.
        update();
    }

    QVector<Screen> m_screens;
    int m_current {0};
};

class KrimbleScreenStack : public QStackedWidget
{
public:
    explicit KrimbleScreenStack(QWidget *parent)
        : QStackedWidget(parent)
    {
        m_dots = new KrimbleScreenDots(this);
        m_dots->hide();
        QObject::connect(this, &QStackedWidget::currentChanged, m_dots, [this](int) { placeDots(); });
    }

protected:
    void resizeEvent(QResizeEvent *e) override
    {
        QStackedWidget::resizeEvent(e);
        placeDots();
    }

private:
    void placeDots()
    {
        if (!m_dots) return;
        // Only over the image area (page 1), never over the Recent Images page.
        if (currentIndex() != 1) { m_dots->hide(); return; }
        // Clear of the horizontal scroll bar (20 units) with a small gap.
        const int x = (width() - m_dots->width()) / 2;
        const int y = height() - m_dots->height() - 26;
        m_dots->move(qMax(0, x), qMax(0, y));
        m_dots->show();
        m_dots->raise();
    }

    KrimbleScreenDots *m_dots {nullptr};
};
