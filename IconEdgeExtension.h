// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Alexey Andreyev <dev@aa13q.ru>

#pragma once

#include <QImage>
#include <QPainter>
#include <QSize>
#include <cmath>
#include <limits>
#include <vector>

#if __cplusplus >= 202002L
#include <numbers>
#endif

namespace detail {

#if __cplusplus >= 202002L
constexpr double kChamferDiagonal = std::numbers::sqrt2;
#else
const double kChamferDiagonal = std::sqrt(2.0);
#endif
const int kOpaqueAlphaThreshold = 128;
const int kBlurPasses = 3;

inline void boxBlurAxis(QImage &dst, const QImage &src, int radius, bool horizontal)
{
    const int W = src.width();
    const int H = src.height();
    const int L = horizontal ? W : H;
    const int M = horizontal ? H : W;

    for (int j = 0; j < M; ++j) {
        const QRgb *hLine = horizontal ? reinterpret_cast<const QRgb *>(src.constScanLine(j)) : nullptr;
        QRgb *hDst = horizontal ? reinterpret_cast<QRgb *>(dst.scanLine(j)) : nullptr;
        for (int i = 0; i < L; ++i) {
            int rSum = 0, gSum = 0, bSum = 0, cnt = 0;
            for (int k = -radius; k <= radius; ++k) {
                const int idx = i + k;
                if (idx < 0 || idx >= L)
                    continue;
                const QRgb px = horizontal
                    ? hLine[idx]
                    : reinterpret_cast<const QRgb *>(src.constScanLine(idx))[j];
                rSum += qRed(px);
                gSum += qGreen(px);
                bSum += qBlue(px);
                ++cnt;
            }
            const QRgb out = qRgb(rSum / cnt, gSum / cnt, bSum / cnt);
            if (horizontal)
                hDst[i] = out;
            else
                reinterpret_cast<QRgb *>(dst.scanLine(i))[j] = out;
        }
    }
}

inline QImage blurRGB(const QImage &src, int radius)
{
    if (radius <= 0)
        return src;

    QImage a = src;
    QImage b(a.size(), a.format());
    for (int pass = 0; pass < kBlurPasses; ++pass) {
        boxBlurAxis(b, a, radius, true);
        boxBlurAxis(a, b, radius, false);
    }
    return a;
}

} // namespace detail

class IconEdgeExtension
{
public:
    struct Options
    {
        qreal blurFraction;
        Options() : blurFraction(0.025) {}
    };

    static QImage render(const QImage &icon, const QSize &tile, const Options &o = Options())
    {
        QImage img = icon.convertToFormat(QImage::Format_ARGB32)
                         .scaled(tile, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

        const int W = img.width();
        const int H = img.height();
        const int N = W * H;

        std::vector<uchar> opaque(N, 0);
        std::vector<double> dist(N, std::numeric_limits<double>::infinity());
        std::vector<int> ny(N, 0), nx(N, 0);

        int opaqueCount = 0;
        for (int y = 0; y < H; ++y) {
            const QRgb *line = reinterpret_cast<const QRgb *>(img.constScanLine(y));
            for (int x = 0; x < W; ++x) {
                const QRgb p = line[x];
                const int idx = y * W + x;
                if (qAlpha(p) > detail::kOpaqueAlphaThreshold) {
                    opaque[idx] = 1;
                    dist[idx] = 0.0;
                    ny[idx] = y;
                    nx[idx] = x;
                    ++opaqueCount;
                }
            }
        }

        if (opaqueCount == 0 || opaqueCount == N)
            return img;

        const int dyF[4] = {-1, -1, -1, 0};
        const int dxF[4] = {-1, 0, 1, -1};
        const double wF[4] = {detail::kChamferDiagonal, 1.0, detail::kChamferDiagonal, 1.0};
        const int dyB[4] = {1, 1, 1, 0};
        const int dxB[4] = {1, 0, -1, 1};
        const double wB[4] = {detail::kChamferDiagonal, 1.0, detail::kChamferDiagonal, 1.0};

        auto relax = [&](int y, int x, const int *dy, const int *dx, const double *w) {
            const int idx = y * W + x;
            if (opaque[idx])
                return;
            double best = dist[idx];
            int by = ny[idx], bx = nx[idx];
            for (int k = 0; k < 4; ++k) {
                const int y2 = y + dy[k], x2 = x + dx[k];
                if (y2 < 0 || y2 >= H || x2 < 0 || x2 >= W)
                    continue;
                const double d = dist[y2 * W + x2] + w[k];
                if (d < best) {
                    best = d;
                    by = ny[y2 * W + x2];
                    bx = nx[y2 * W + x2];
                }
            }
            dist[idx] = best;
            ny[idx] = by;
            nx[idx] = bx;
        };

        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                relax(y, x, dyF, dxF, wF);
        for (int y = H - 1; y >= 0; --y)
            for (int x = W - 1; x >= 0; --x)
                relax(y, x, dyB, dxB, wB);

        QImage filled = img;
        for (int y = 0; y < H; ++y) {
            QRgb *line = reinterpret_cast<QRgb *>(filled.scanLine(y));
            for (int x = 0; x < W; ++x) {
                const int idx = y * W + x;
                if (!opaque[idx]) {
                    const QRgb c = reinterpret_cast<const QRgb *>(img.constScanLine(ny[idx]))[nx[idx]];
                    line[x] = qRgba(qRed(c), qGreen(c), qBlue(c), 255);
                }
            }
        }

        const int radius = qMax(1, qRound(qMin(W, H) * o.blurFraction));
        QImage blurred = detail::blurRGB(filled, radius);

        QImage result(blurred);
        QPainter p(&result);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawImage(0, 0, img);
        p.end();

        return result;
    }

    static QImage render(const QImage &icon, int size, const Options &o = Options())
    {
        return render(icon, QSize(size, size), o);
    }
};
