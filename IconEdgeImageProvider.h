// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Alexey Andreyev <dev@aa13q.ru>

#pragma once

#include <QHash>
#include <QImage>
#include <QMap>
#include <QMutex>
#include <QMutexLocker>
#include <QPair>
#include <QPixmap>
#include <QQuickImageProvider>

#include "IconEdgeExtension.h"

class IconEdgeImageProvider : public QQuickImageProvider
{
public:
    explicit IconEdgeImageProvider(const QString &basePath = QString())
        : QQuickImageProvider(QQuickImageProvider::Pixmap)
        , m_basePath(basePath)
    {}

    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        QMutexLocker lock(&m_cacheMutex);
        auto &variants = m_cache[id];
        if (size)
            *size = variants.sourceSize;
        const QSize tile = requestedSize.isEmpty() ? variants.sourceSize : requestedSize;
        const auto cached = variants.pixmaps.constFind(qMakePair(tile.width(), tile.height()));
        if (cached != variants.pixmaps.constEnd())
            return cached.value();

        const QImage icon(m_basePath + '/' + id);
        if (icon.isNull()) {
            if (variants.pixmaps.isEmpty())
                m_cache.remove(id);
            return QPixmap();
        }

        variants.sourceSize = icon.size();
        if (size)
            *size = variants.sourceSize;
        const QSize target = requestedSize.isEmpty() ? icon.size() : requestedSize;
        const QPixmap pix = QPixmap::fromImage(IconEdgeExtension::render(icon, target));
        if (!pix.isNull())
            variants.pixmaps.insert(qMakePair(target.width(), target.height()), pix);
        return pix;
    }

private:
    struct Variants
    {
        QSize sourceSize;
        QMap<QPair<int, int>, QPixmap> pixmaps;
    };

    QString m_basePath;
    QMutex m_cacheMutex;
    QHash<QString, Variants> m_cache;
};
