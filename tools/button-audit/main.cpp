/*
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "krimble/KrimbleButtonStyle.h"
#include "krimble/KrimbleStrokeBarLayout.h"
#include "KrimbleLogDialog.h"
#include "KrimbleBatchDialog.h"

#include <QApplication>
#include <QDebug>
#include <QStyleFactory>

namespace
{
struct ProbeStyle : KrimbleButtonStyle
{
    using KrimbleButtonStyle::KrimbleButtonStyle;
    mutable QRect renderedLabel;
    mutable int arrows = 0;

    void drawControl(ControlElement element, const QStyleOption *option,
                     QPainter *painter, const QWidget *widget) const override
    {
        if (element == CE_ToolButtonLabel) renderedLabel = option->rect;
        KrimbleButtonStyle::drawControl(element, option, painter, widget);
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                       QPainter *painter, const QWidget *widget) const override
    {
        if (element == PE_IndicatorArrowDown || element == PE_IndicatorButtonDropDown) ++arrows;
        KrimbleButtonStyle::drawPrimitive(element, option, painter, widget);
    }
};

struct ProbeButton : public QToolButton
{
    using QToolButton::QToolButton;
    QStyleOptionToolButton option()
    {
        QStyleOptionToolButton o;
        initStyleOption(&o);
        return o;
    }
};

void check(bool pass, const char *message)
{
    if (!pass) qFatal("%s", message);
}

void checkDialog(QDialog &dialog, int width, int height, bool compact)
{
    dialog.resize(width, height);
    dialog.show();
    QApplication::processEvents();
    check(dialog.width() == width, "dialog forced wider than requested");
    const auto buttons = dialog.findChildren<QPushButton *>();
    check(!buttons.isEmpty(), "expected dialog buttons");
    for (QPushButton *button : buttons) {
        if (!button->isVisible() || button->text().isEmpty()) continue;
        if (button->width() < button->sizeHint().width())
            qCritical() << dialog.windowTitle() << button->text() << button->size() << button->sizeHint();
        check(button->width() >= button->sizeHint().width(), "button smaller than its preferred label width");
        const int left = button->mapTo(&dialog, QPoint()).x();
        check(left >= 0 && left + button->width() <= dialog.width(), "button extends outside the dialog");
        if (compact)
            check(button->width() == button->sizeHint().width(), "log action button stretched beyond its natural width");
    }
    dialog.hide();
}
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    auto *style = new ProbeStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    app.setStyle(style);
    QFont font = app.font();
    font.setPointSize(13);
    app.setFont(font);

    QDialog parent;
    ProbeButton tool(&parent);
    QPixmap swatch(24, 24);
    swatch.fill(Qt::blue);
    tool.setIcon(QIcon(swatch));
    tool.setIconSize(QSize(24, 24));
    tool.setText(QStringLiteral("Add gradient"));
    tool.setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    tool.resize(tool.sizeHint().width(), 110); // tall row must not eat the text padding
    QPixmap img(tool.size());
    QPainter painter(&img);
    auto option = tool.option();
    style->drawComplexControl(QStyle::CC_ToolButton, &option, &painter, &tool);
    check(style->renderedLabel.width() >=
          tool.fontMetrics().horizontalAdvance(tool.text()) + tool.iconSize().width() + 4,
          "tall icon-and-label tool loses room for its text");

    auto *menu = new QMenu(&tool);
    menu->addAction(QStringLiteral("Stop Gradient"));
    tool.setMenu(menu);
    tool.setPopupMode(QToolButton::MenuButtonPopup);
    option = tool.option();
    style->arrows = 0;
    style->drawComplexControl(QStyle::CC_ToolButton, &option, &painter, &tool);
    check(style->arrows > 0, "split menu arrow was not painted");
    const auto zone = style->subControlRect(QStyle::CC_ToolButton, &option, QStyle::SC_ToolButtonMenu, &tool);
    check(zone.isValid() && style->hitTestComplexControl(QStyle::CC_ToolButton, &option, zone.center(), &tool)
          == QStyle::SC_ToolButtonMenu, "split menu hit target is not usable");

    QWidget view;
    Krimble::StrokeBar bar(&view);
    auto *row = new QHBoxLayout(&bar);
    row->setContentsMargins(6, 6, 6, 6);
    row->setSpacing(6);
    for (const QString &title : {QStringLiteral("Letzten Punkt rückgängig"), QStringLiteral("Fertig"), QStringLiteral("Abbrechen")}) {
        auto *button = new QPushButton(title, &bar);
        button->setMinimumHeight(44);
        row->addWidget(button);
    }
    view.resize(650, 500);
    Krimble::fitStrokeBar(&bar, &view);
    view.show();
    for (int width : {320, 650, 300, 650}) {
        view.resize(width, 500);
        QApplication::processEvents();
        check(bar.geometry().right() < width, "selection controls clipped by canvas");
        check(row->direction() == (width < 400 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight),
              "selection action layout did not reflow");
    }

    KrimbleLogDialog log(nullptr, QString(), QString());
    KrimbleBatchDialog batch(nullptr, {}, {}, QStringLiteral("Pictures/Krimble"));
    for (auto size : {QSize(320, 720), QSize(360, 800), QSize(412, 850), QSize(740, 390)}) {
        checkDialog(log, size.width(), size.height(), true);
        checkDialog(batch, size.width(), size.height(), false);
    }
    qInfo() << "Split arrow and hit area, tall toolbar label, selection reflow and four Log/Batch viewports passed.";
}
