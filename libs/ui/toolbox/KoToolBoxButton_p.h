/*
 * SPDX-FileCopyrightText: 2015 Friedrich W. H. Kossebau <kossebau@kde.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#ifndef _KO_TOOLBOXBUTTON_H_
#define _KO_TOOLBOXBUTTON_H_

#include <QToolButton>
#include <QTimer>
#include <QPoint>

class KoToolAction;

class KoToolBoxButton : public QToolButton
{
    Q_OBJECT
public:
    explicit KoToolBoxButton(KoToolAction *toolAction, QWidget * parent);
    void attachAction(QAction *action);
    void setHighlightColor();
    void krimbleRefreshIcon();
    void krimbleFitIconSize();
    void krimbleSetLongPress(bool on) { m_krimbleLongPress = on; update(); }
    bool krimbleHasLongPress() const { return m_krimbleLongPress; }
    KoToolAction *krimbleToolAction() const { return m_toolAction; }
    // a picture other than the tool's own (the Transform button shows the Transform mode in use); empty: the tool's own
    void krimbleSetIconOverride(const QString &iconName) { if (m_krimbleIconOverride == iconName) return; m_krimbleIconOverride = iconName; krimbleRefreshIcon(); }
    static void krimblePaintRaisedBox(QWidget *widget, bool down);
    // 2026-12-01 (George, old Mac ref: "Black and white theme still has unfinished toolbar. It should look like this."): one closed grid cell in Black and White (tool buttons and the Undo button)
    // static void krimblePaintBWCell(QToolButton *button);
    // 2026-12-05 5:15 PM MST (George, Brimstone vs the old v4 and v6 toolboxes: "Do the white parts in the icons and the other changes."
    // "Try to match as much as you can, please."): the same closed grid in Brimstone, one unit thick (lineScale 1); Black and White keeps 2
    static void krimblePaintBWCell(QToolButton *button, int lineScale = 2);
    // 2026-12-05 5:15 PM MST (George: "Do the white parts in the icons"): Brimstone fills the closed parts inside a tool symbol with white
    static QIcon krimbleWhiteFill(const QIcon &icon, const QSize &size, qreal dpr);

Q_SIGNALS:
    void krimbleLongPressed();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void setDataFromToolAction(QAction *action); // Generates tooltips.
private Q_SLOTS:
    void slotUpdateActionData();
private:
    KoToolAction *m_toolAction;
    bool m_krimbleLongPress {false};
    QString m_krimbleIconOverride;
    bool m_krimbleLongPressFired {false};
    QSize m_krimbleBaseIconSize;
    QSize m_krimbleSetIconSize;       // the size set for a full color picture (so a size set by the toolbox afterwards is noticed)
    bool m_krimbleColorFit {false};
    QPoint m_krimblePressPos;
    QTimer m_krimbleTimer;
};

#endif // _KO_TOOLBOXBUTTON_H_
