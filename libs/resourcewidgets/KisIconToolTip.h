/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 1999 Carsten Pfeiffer (pfeiffer@kde.org)
 * SPDX-FileCopyrightText: 2002 Igor Jansen (rm@kde.org)
 * SPDX-FileCopyrightText: 2018 Boudewijn Rempt <boud@valdyas.org>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
*/

#ifndef KISICONTOOLTIP_H
#define KISICONTOOLTIP_H

#include "KoItemToolTip.h"

#include <QImage>
#include <functional>

#include "kritaresourcewidgets_export.h"

class KoCheckerBoardPainter;

class KRITARESOURCEWIDGETS_EXPORT KisIconToolTip: public KoItemToolTip
{

public:
    KisIconToolTip();
    ~KisIconToolTip() override;

    void setFixedToolTipThumbnailSize(const QSize &size);
    void setToolTipShouldRenderCheckers(bool value);
    void setThumbnailProvider(std::function<QImage(const QModelIndex &)> provider);

protected:
    QTextDocument *createDocument( const QModelIndex &index ) override;

private:
    QSize m_fixedToolTipThumbnailSize;
    QScopedPointer<KoCheckerBoardPainter> m_checkersPainter;
    std::function<QImage(const QModelIndex &)> m_thumbnailProvider;
};

#endif // KISICONTOOLTIP_H
