/* This file is part of the KDE libraries
   SPDX-FileCopyrightText: 1999 Daniel M. Duley <mosfet@kde.org>
   SPDX-FileCopyrightText: 2026 Arkady Flury <arkady.flury@gmail.com>

   SPDX-License-Identifier: LGPL-2.0-only
*/

#include "KoDualColorButton.h"
#include "KoColor.h"
#include "KoColorDisplayRendererInterface.h"
#include <kcolormimedata.h>
#include <kconfiggroup.h>
#include <ksharedconfig.h>

#include "dcolorreset.xpm"

#include <QColorDialog>
#include "KisDlgInternalColorSelector.h"

#include "kis_signals_blocker.h"
#include <kis_icon.h>
#include "kis_canvas_resource_provider.h"

#include <QBrush>
#include <QDrag>
#include <QDragEnterEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <qdrawutil.h>
#include <QApplication>
#include <kis_signal_auto_connection.h>

class KoDualColorButton::Private
{
public:
    Private(const KoColor &fgColor, const KoColor &bgColor,
            QWidget *_dialogParent,
            const KoColorDisplayRendererInterface *_displayRenderer)
        : dialogParent(_dialogParent)
        , dragFlag( false )
        , miniCtlFlag( false )
        , foregroundColor(fgColor)
        , backgroundColor(bgColor)
        , displayRenderer(_displayRenderer)
    {
        popDialog = true;
    }

    QWidget* dialogParent;

    bool dragFlag, miniCtlFlag;
    KoColor foregroundColor;
    KoColor backgroundColor;
    KisDlgInternalColorSelector *colorSelectorDialog;
    struct ColorDialogState {
        KisSignalAutoConnectionsStore connections;
        Selection selection = Foreground;
    };
    std::optional<ColorDialogState> colorDialogState;

    QPoint dragPosition;
    Selection tmpSelection;
    bool popDialog;
    QPointer<const KoColorDisplayRendererInterface> displayRenderer;

    void init(KoDualColorButton *q);
};



void KoDualColorButton::Private::init(KoDualColorButton *q)
{
    if ( q->sizeHint().isValid() )
        q->setMinimumSize( q->sizeHint() );

    q->setAcceptDrops( true );
    QString caption = i18n("Select a Color");
    KisDlgInternalColorSelector::Config config = KisDlgInternalColorSelector::Config();
    config.modal = false;
    colorSelectorDialog = new KisDlgInternalColorSelector(q, foregroundColor, config, caption, displayRenderer);
    connect(colorSelectorDialog, &KisDlgInternalColorSelector::finished, q, &KoDualColorButton::slotColorDialogClosed);

}

KoDualColorButton::KoDualColorButton(KisCanvasResourceProvider *canvasResourceProvider,
                                     const KoColorDisplayRendererInterface *displayRenderer,
                                     QWidget *parent, QWidget* dialogParent)
    : QWidget( parent ),
      d( new Private(canvasResourceProvider->fgColor(),canvasResourceProvider->bgColor(),
                     dialogParent,
                     displayRenderer) )
{
    d->init(this);
}

KoDualColorButton::~KoDualColorButton()
{
    delete d;
}

void KoDualColorButton::updateArrows() {
    resetPixmap = QPixmap( (const char **)dcolorreset_xpm );

    QColor windowText = d->dialogParent->palette().windowText().color();

    arrowBitmap = KisIconUtils::loadIcon("swap_arrow").pixmap(12,12);
    
    QPainter pen(&arrowBitmap);
    
    pen.setCompositionMode(QPainter::CompositionMode_SourceIn);
    pen.fillRect(arrowBitmap.rect(),windowText);
    pen.end();

    resetArrowPixmap = KisIconUtils::loadIcon("reset_arrow").pixmap(10,12);
    
    pen.begin(&resetArrowPixmap);

    pen.setCompositionMode(QPainter::CompositionMode_SourceIn);
    pen.fillRect(resetArrowPixmap.rect(),windowText);
    pen.end();
}

void KoDualColorButton::setColorDialogState(Selection state){
    d->colorDialogState->selection = state;
    d->tmpSelection = state;
}

KoColor KoDualColorButton::foregroundColor() const
{
    return d->foregroundColor;
}

KoColor KoDualColorButton::backgroundColor() const
{
    return d->backgroundColor;
}

bool KoDualColorButton::popDialog() const
{
    return d->popDialog;
}

QSize KoDualColorButton::sizeHint() const
{
    return QSize(34, 34);
}

void KoDualColorButton::setForegroundColor(const KoColor &color)
{
    d->foregroundColor = color;
    if (d->colorDialogState && d->colorDialogState->selection == Foreground) {
        /**
         * The internal color selector might Q_EMIT the color of a different profile, so
         * we should break this cycling dependency somehow.
         */
        KisSignalsBlocker b(d->colorSelectorDialog);
        d->colorSelectorDialog->slotColorUpdated(color);
    }
    update();
}

void KoDualColorButton::setBackgroundColor( const KoColor &color )
{
    d->backgroundColor = color;

    if (d->colorDialogState && d->colorDialogState->selection == Background) {
        /**
         * The internal color selector might Q_EMIT the color of a different profile, so
         * we should break this cycling dependency somehow.
         */
        KisSignalsBlocker b(d->colorSelectorDialog);
        d->colorSelectorDialog->slotColorUpdated(color);
    }
    update();
}

void KoDualColorButton::setDisplayRenderer(const KoColorDisplayRendererInterface *displayRenderer)
{
    if (d->displayRenderer && d->displayRenderer != KoDumbColorDisplayRenderer::instance()) {
        d->displayRenderer->disconnect(this);
    }
    if (displayRenderer) {
        d->displayRenderer = displayRenderer;
        d->colorSelectorDialog->setDisplayRenderer(displayRenderer);
        connect(d->displayRenderer, SIGNAL(destroyed()), this, SLOT(setDisplayRenderer()), Qt::UniqueConnection);
        connect(d->displayRenderer, SIGNAL(displayConfigurationChanged()), this, SLOT(update()));
    } else {
        d->displayRenderer = KoDumbColorDisplayRenderer::instance();
    }
}

void KoDualColorButton::updateColorSpace()
{
    d->colorSelectorDialog->lockUsedColorSpace(d->displayRenderer->getPaintingColorSpace());
}

QColor KoDualColorButton::getColorFromDisplayRenderer(KoColor c)
{
    QColor col;
    if (d->displayRenderer) {
        c.convertTo(d->displayRenderer->getPaintingColorSpace());
        col = d->displayRenderer->toQColor(c);
    } else {
        col = c.toQColor();
    }
    return col;
}

void KoDualColorButton::setPopDialog( bool popDialog )
{
    d->popDialog = popDialog;
}


// 2026-12-01 (George: "Make color wells at bottom of toolbox centered and more like Ps color wells. The foreground should overlap
// with outline effect." "Yes. Color wells like this." refs ps-current-toolbar.png): measured on his reference, in a block 61 units
// square: each well 36 units, the foreground at the top left, the background 23 units right and down under it, each with a dark
// outer line (#171717) and a white inner line; the swap arrow top right, the default-colors mark bottom left. Only the toolbox's
// wells (property krimblePsWells), scaled to the widget and centered in it.
static bool krimblePsWells(const QWidget *w) { return w->property("krimblePsWells").toBool(); }

struct KrimbleWellLayout {
    QRectF block, fg, bg, swap, reset;
    qreal unit = 1.0;
};

static KrimbleWellLayout krimbleWellLayout(const QWidget *w)
{
    KrimbleWellLayout l;
    const qreal d = qMin(w->width(), w->height());
    l.block = QRectF((w->width() - d) / 2.0, (w->height() - d) / 2.0, d, d);
    l.unit = d / 61.0;
    const qreal u = l.unit;
    const QPointF o = l.block.topLeft();
    // l.fg = QRectF(o.x() + 1 * u, o.y(), 36 * u, 36 * u);
    // l.bg = QRectF(o.x() + 24 * u, o.y() + 23 * u, 36 * u, 36 * u);
    // 2026-12-05 5:30 PM MST (George, old v4 and v6 toolboxes: "Our foreground color well does not intrude as much into the background
    // color well."): measured on his v4 and v6 toolboxes the background well sits about 45% of a well's width right and down from the
    // foreground (ours was 64%). Wells 41 units, the background 18 units right and 19 down; the corner marks keep their places.
    l.fg = QRectF(o.x() + 1 * u, o.y(), 41 * u, 41 * u);
    l.bg = QRectF(o.x() + 19 * u, o.y() + 19 * u, 41 * u, 41 * u);
    l.swap = QRectF(o.x() + 47 * u, o.y(), 14 * u, 14 * u);
    l.reset = QRectF(o.x(), o.y() + 47 * u, 14 * u, 14 * u);
    return l;
}

static void krimblePaintWell(QPainter &p, const QRectF &r, const QColor &c, qreal line)
{
    // 2026-12-01 (George, old Mac ref: "Black and white theme still has unfinished toolbar. It should look like this."): in Black
    // and White a well is one-bit, a plain one-line black frame around the color, no white inner line
    if (qApp->property("krimbleBWTheme").toBool()) {
        p.fillRect(r, Qt::black);
        p.fillRect(r.adjusted(line, line, -line, -line), c);
        return;
    }
    p.fillRect(r, QColor(0x17, 0x17, 0x17));
    p.fillRect(r.adjusted(line, line, -line, -line), Qt::white);
    p.fillRect(r.adjusted(2 * line, 2 * line, -2 * line, -2 * line), c);
}

static void krimbleUpdateWellRects(KoDualColorButton *b)
{
    if (!krimblePsWells(b)) return;
    const KrimbleWellLayout l = krimbleWellLayout(b);
    b->foregroundRect = l.fg.toAlignedRect();
    b->backgroundRect = l.bg.toAlignedRect();
}

void KoDualColorButton::paintEvent(QPaintEvent *)
{
    if (krimblePsWells(this)) {
        krimbleUpdateWellRects(this);
        const KrimbleWellLayout l = krimbleWellLayout(this);
        QPainter painter(this);
        QColor fgColor = getColorFromDisplayRenderer(d->foregroundColor);
        QColor bgColor = getColorFromDisplayRenderer(d->backgroundColor);
        if (resetColours) { fgColor = Qt::black; bgColor = Qt::white; }
        const qreal line = qMax<qreal>(1.0 / qMax<qreal>(1.0, devicePixelRatioF()), l.unit);
        krimblePaintWell(painter, l.bg, bgColor, line);
        krimblePaintWell(painter, l.fg, fgColor, line);
        // the swap arrow, in the text color, drawn at its own size for a sharp line
        const QColor ink = palette().windowText().color();
        const qreal dpr = devicePixelRatioF();
        // 2026-12-05 12:30 AM MST (George, 1.0.88 list: "Same visual issues as the other build."; 1.0.87 list: "3. Triangle on toolbox."
        // "It looks insane. Fix it."): the arrow picture came out about three times its corner's size, so only its left arrowhead
        // showed, as a big gray triangle cut off at the toolbox edge. The arrow is now drawn straight into its corner (the two
        // arrows of swap_arrow.svg, 12 units square), no picture.
        // QPixmap arrow = KisIconUtils::loadIcon("swap_arrow").pixmap((l.swap.size() * dpr).toSize());
        // if (!arrow.isNull()) {
        //     QPainter tint(&arrow);
        //     tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
        //     tint.fillRect(arrow.rect(), ink);
        //     tint.end();
        //     arrow.setDevicePixelRatio(dpr);
        //     painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        //     painter.drawPixmap(l.swap.topLeft(), arrow);
        // }
        {
            QPainterPath swapPath;
            swapPath.moveTo(4, 0); swapPath.lineTo(0, 3.5); swapPath.lineTo(4, 7); swapPath.lineTo(4, 4);
            swapPath.lineTo(8, 4); swapPath.lineTo(8, 3); swapPath.lineTo(4, 3); swapPath.closeSubpath();
            swapPath.moveTo(5, 8); swapPath.lineTo(8.5, 12); swapPath.lineTo(12, 8); swapPath.lineTo(9, 8);
            swapPath.lineTo(9, 4); swapPath.lineTo(8, 4); swapPath.lineTo(8, 8); swapPath.closeSubpath();
            const qreal scale = qMin(l.swap.width(), l.swap.height()) / 12.0;
            painter.save();
            painter.setRenderHint(QPainter::Antialiasing, true);
            painter.translate(l.swap.topLeft());
            painter.scale(scale, scale);
            painter.setPen(Qt::NoPen);
            painter.setBrush(ink);
            painter.drawPath(swapPath);
            painter.restore();
        }
        // the default colors mark: a small black well over a small white one, as in the reference
        const qreal small = 9 * l.unit;
        const qreal thin = qMax<qreal>(1.0 / qMax<qreal>(1.0, dpr), l.unit * 0.8);
        krimblePaintWell(painter, QRectF(l.reset.left() + 5 * l.unit, l.reset.top() + 5 * l.unit, small, small), Qt::white, thin);
        krimblePaintWell(painter, QRectF(l.reset.left(), l.reset.top(), small, small), Qt::black, thin);
        return;
    }

    QPainter painter( this );

    QBrush defBrush = palette().brush( QPalette::Button );

    QBrush foregroundBrush( getColorFromDisplayRenderer(d->foregroundColor), Qt::SolidPattern );
    QBrush backgroundBrush( getColorFromDisplayRenderer(d->backgroundColor), Qt::SolidPattern );

    if (resetColours) {
        foregroundBrush = Qt::black;
        backgroundBrush = Qt::white;
    }

    Q_UNUSED(defBrush);
    qDrawShadeRect( &painter, backgroundRect, palette(), false, 1, 0, &backgroundBrush );
    qDrawShadeRect( &painter, foregroundRect, palette(), false, 1, 0, &foregroundBrush );

    painter.setPen( palette().color( QPalette::Shadow ) );

    paint_icons(painter);
}

void KoDualColorButton::paint_icons(QPainter &painter){
    painter.drawPixmap( foregroundRect.right() + 2, 1, arrowBitmap );
    painter.drawPixmap( 1, foregroundRect.bottom() + 2, resetPixmap );
}


void KoDualColorButton::dragEnterEvent( QDragEnterEvent *event )
{
    event->setAccepted( isEnabled() && KColorMimeData::canDecode( event->mimeData() ) );
}

void KoDualColorButton::dropEvent( QDropEvent *event )
{
    Q_UNUSED(event);
}

void KoDualColorButton::slotSetForegroundColorFromDialog(const KoColor color)
{
    d->foregroundColor = color;
    update();
    Q_EMIT foregroundColorChanged(d->foregroundColor);
}

void KoDualColorButton::slotSetBackgroundColorFromDialog(const KoColor color)
{
    d->backgroundColor = color;
    update();
    Q_EMIT backgroundColorChanged(d->backgroundColor);
}

void KoDualColorButton::slotColorDialogClosed()
{
    d->colorDialogState = std::nullopt;
}

static bool krimbleOpenColorLab(bool background)
{
    static int counter = 0;
    const QWidgetList widgets = QApplication::allWidgets();
    for (QWidget *w : widgets) {
        if (w->objectName() == QLatin1String("KrimbleColorStudio")) {
            w->setProperty("krimbleEditTarget", (++counter) * 2 + (background ? 1 : 0));
            return true;
        }
    }
    return false;
}

void KoDualColorButton::openForegroundDialog()
{
    if (krimbleOpenColorLab(false)) return;
    d->colorDialogState.emplace();
    d->colorDialogState->selection = Foreground;
    // TODO: fix cyclic connections in a proper way
    d->colorDialogState->connections.addUniqueConnection(d->colorSelectorDialog, SIGNAL(signalForegroundColorChosen(KoColor)), this, SLOT(slotSetForegroundColorFromDialog(KoColor)));
    d->colorDialogState->connections.addUniqueConnection(this, SIGNAL(foregroundColorChanged(KoColor)), d->colorSelectorDialog, SLOT(slotColorUpdated(KoColor)));
    d->colorSelectorDialog->slotColorUpdated(d->foregroundColor);
    d->colorSelectorDialog->setPreviousColor(d->foregroundColor);
    d->colorSelectorDialog->show();
    update();
}

void KoDualColorButton::openBackgroundDialog()
{
    if (krimbleOpenColorLab(true)) return;
    d->colorDialogState.emplace();
    d->colorDialogState->selection = Background;
    // TODO: fix cyclic connections in a proper way
    d->colorDialogState->connections.addUniqueConnection(d->colorSelectorDialog, SIGNAL(signalForegroundColorChosen(KoColor)), this, SLOT(slotSetBackgroundColorFromDialog(KoColor)));
    d->colorDialogState->connections.addUniqueConnection(this, SIGNAL(backgroundColorChanged(KoColor)), d->colorSelectorDialog, SLOT(slotColorUpdated(KoColor)));
    d->colorSelectorDialog->slotColorUpdated(d->backgroundColor);
    d->colorSelectorDialog->setPreviousColor(d->backgroundColor);
    d->colorSelectorDialog->show();
    update();
}

void KoDualColorButton::backgroundSelect(bool usePlatformDialog)
{
    if( d->popDialog) {
        if (usePlatformDialog) {
            QColor c = d->backgroundColor.toQColor();
            c = QColorDialog::getColor(c, this);
            if (c.isValid()) {
                d->backgroundColor = d->displayRenderer->approximateFromRenderedQColor(c);
                Q_EMIT backgroundColorChanged(d->backgroundColor);
            }
        }
        else {
            openBackgroundDialog();
        }
    }
}

void KoDualColorButton::foregroundSelect(bool usePlatformDialog)
{
    if( d->popDialog) {
        if (usePlatformDialog) {
            QColor c = d->foregroundColor.toQColor();
            c = QColorDialog::getColor(c, this);
            if (c.isValid()) {
                d->foregroundColor = d->displayRenderer->approximateFromRenderedQColor(c);
                Q_EMIT foregroundColorChanged(d->foregroundColor);
            }
        }
        else {
            openForegroundDialog();
        }
    }
}

void KoDualColorButton::mousePressEvent( QMouseEvent *event )
{

    d->dragPosition = event->pos();

    d->dragFlag = false;

    // 2026-12-01: the toolbox's wells are laid out like the reference; the swap arrow is the top right corner and the default
    // colors mark the bottom left corner (the old tests below go by the old fixed squares)
    krimbleUpdateWellRects(this);
    if (krimblePsWells(this) && !foregroundRect.contains(d->dragPosition) && !backgroundRect.contains(d->dragPosition)) {
        const KrimbleWellLayout l = krimbleWellLayout(this);
        if (event->pos().x() > l.fg.right() && event->pos().y() < l.bg.top()) {
            swapColours();
            d->miniCtlFlag = true;
        } else if (event->pos().x() < l.bg.left() && event->pos().y() > l.fg.bottom()) {
            ResetColours();
            d->miniCtlFlag = true;
        } else {
            d->miniCtlFlag = true;   // between the wells: nothing
        }
        update();
        return;
    }

    if ( foregroundRect.contains( d->dragPosition ) ) {
        d->tmpSelection = Foreground;
        d->miniCtlFlag = false;
    }
    else if( backgroundRect.contains( d->dragPosition ) ) {
        d->tmpSelection = Background;
        d->miniCtlFlag = false;
    }
    else if ( event->pos().x() > foregroundRect.width() ) {
        swapColours();

        d->miniCtlFlag = true;
    }
    else if ( event->pos().x() < backgroundRect.x() ) {
        ResetColours();
        
        d->miniCtlFlag = true;
    }
    update();
}


void KoDualColorButton::ResetColours()
{
    d->foregroundColor = d->displayRenderer->approximateFromRenderedQColor(Qt::black);
    d->backgroundColor = d->displayRenderer->approximateFromRenderedQColor(Qt::white);

    Q_EMIT backgroundColorChanged( d->backgroundColor );
    Q_EMIT foregroundColorChanged( d->foregroundColor );
}

void KoDualColorButton::swapColours()
{
    KoColor tmp = d->foregroundColor;
    d->foregroundColor = d->backgroundColor;
    d->backgroundColor = tmp;

    Q_EMIT backgroundColorChanged( d->backgroundColor );
    Q_EMIT foregroundColorChanged( d->foregroundColor );
}

void KoDualColorButton::mouseMoveEvent( QMouseEvent *event )
{
    if ( !d->miniCtlFlag ) {
        int delay = QApplication::startDragDistance();

        if ( event->x() >= d->dragPosition.x() + delay || event->x() <= d->dragPosition.x() - delay ||
             event->y() >= d->dragPosition.y() + delay || event->y() <= d->dragPosition.y() - delay ) {
            KColorMimeData::createDrag( d->tmpSelection == Foreground ?
                                            getColorFromDisplayRenderer(d->foregroundColor) :
                                            getColorFromDisplayRenderer(d->backgroundColor),
                                        this )->exec();
            d->dragFlag = true;
        }
    }
}

void KoDualColorButton::mouseReleaseEvent( QMouseEvent *event )
{
    d->dragFlag = false;

    if ( d->miniCtlFlag )
        return;

    d->miniCtlFlag = false;


    KConfigGroup cfg =  KSharedConfig::openConfig()->group("colorselector");
    bool usePlatformDialog = cfg.readEntry("UsePlatformColorDialog", false);

    krimbleUpdateWellRects(this);   // 2026-12-01: the toolbox's wells (see paintEvent)
    if (foregroundRect.contains( event->pos())) {
        if (d->tmpSelection == Foreground) {
            foregroundSelect(usePlatformDialog);
        }
        else {
            d->foregroundColor = d->backgroundColor;
            Q_EMIT foregroundColorChanged( d->foregroundColor );
        }
    }
    else if (backgroundRect.contains( event->pos())) {
        if(d->tmpSelection == Background ) {
            backgroundSelect(usePlatformDialog);
        } else {
            d->backgroundColor = d->foregroundColor;
            Q_EMIT backgroundColorChanged( d->backgroundColor );
        }
    }

    update();
}




void KoDualColorButton::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);

    switch (event->type()) {
    case QEvent::StyleChange:
    case QEvent::PaletteChange:
    updateArrows();
    default:
        break;
    }
}

bool KoDualColorButton::event(QEvent *event)
{
    if (event->type() == QEvent::ToolTip) {

        const QHelpEvent *helpEvent = static_cast<QHelpEvent*>(event);

        if (this->mapFromGlobal(helpEvent->globalPos()).x() < backgroundRect.x() ) {
            if (this->mapFromGlobal(helpEvent->globalPos()).y() < backgroundRect.y()){
                this->setToolTip(i18n("Foreground color selector"));
            }
            else{
                this->setToolTip(i18n("Set foreground and background colors to black and white"));
            }
        }
        else {
            if (this->mapFromGlobal(helpEvent->globalPos()).y() < backgroundRect.y() ) {
                this->setToolTip(i18n("Swap foreground and background colors"));
            }
            else{
                this->setToolTip(i18n("Background color selector"));
            }
        }
    }
    return QWidget::event(event);

}

