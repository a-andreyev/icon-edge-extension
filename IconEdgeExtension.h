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

inline void gaussianBlurAxis(QImage &dst, const QImage &src, double sigma, bool horizontal)
{
    const int W = src.width();
    const int H = src.height();
    const int L = horizontal ? W : H;
    const int M = horizontal ? H : W;

    // Young and van Vliet (1995), doi:10.1016/0165-1684(95)00020-E.
    const double q = sigma >= 2.5 ? 0.98711 * sigma - 0.96330
                                  : 3.97156 - 4.14554 * std::sqrt(1.0 - 0.26891 * sigma);
    const double q2 = q * q;
    const double q3 = q2 * q;
    const double b0 = 1.57825 + 2.44413 * q + 1.4281 * q2 + 0.422205 * q3;
    const double a1 = (2.44413 * q + 2.85619 * q2 + 1.26661 * q3) / b0;
    const double a2 = -(1.4281 * q2 + 1.26661 * q3) / b0;
    const double a3 = 0.422205 * q3 / b0;
    const double gain = 1.0 - (a1 + a2 + a3);

    // Triggs and Sdika (2006), doi:10.1109/TSP.2006.871980.
    // Map the final causal state to the backward state for constant extension.
    const double denominator = (1.0 + a1 - a2 + a3) * (1.0 + a2 + (a1 - a3) * a3);
    double boundary[3] = {(1.0 - a2 - a3 * (a1 + a3)) / denominator,
                          (a3 + a1) * (a2 + a3 * a1) / denominator,
                          a3 * (a1 + a3 * a2) / denominator};
    double tail[3][3];
    for (auto &row : tail) {
        const double first = boundary[0];
        boundary[0] = row[0] = first * a1 + boundary[1];
        boundary[1] = row[1] = first * a2 + boundary[2];
        boundary[2] = row[2] = first * a3;
    }

    std::vector<double> chR(L), chG(L), chB(L);
    for (int j = 0; j < M; ++j) {
        const QRgb *hLine = horizontal ? reinterpret_cast<const QRgb *>(src.constScanLine(j)) : nullptr;
        for (int i = 0; i < L; ++i) {
            const QRgb px = horizontal ? hLine[i]
                                       : reinterpret_cast<const QRgb *>(src.constScanLine(i))[j];
            chR[i] = qRed(px);
            chG[i] = qGreen(px);
            chB[i] = qBlue(px);
        }
        double *ch[3] = {chR.data(), chG.data(), chB.data()};
        for (int c = 0; c < 3; ++c) {
            double *v = ch[c];
            const double edge = v[L - 1];
            double y1 = v[0], y2 = v[0], y3 = v[0];
            for (int i = 0; i < L; ++i) {
                const double y = gain * v[i] + a1 * y1 + a2 * y2 + a3 * y3;
                y3 = y2;
                y2 = y1;
                y1 = y;
                v[i] = y;
            }
            const auto outside = [&](int i) {
                return edge + tail[i][0] * (y1 - edge) + tail[i][1] * (y2 - edge)
                            + tail[i][2] * (y3 - edge);
            };
            double z1 = outside(0), z2 = outside(1), z3 = outside(2);
            for (int i = L - 1; i >= 0; --i) {
                const double z = gain * v[i] + a1 * z1 + a2 * z2 + a3 * z3;
                z3 = z2;
                z2 = z1;
                z1 = z;
                v[i] = z;
            }
        }
        QRgb *hDst = horizontal ? reinterpret_cast<QRgb *>(dst.scanLine(j)) : nullptr;
        for (int i = 0; i < L; ++i) {
            const QRgb out = qRgb(qBound(0, int(chR[i] + 0.5), 255),
                                  qBound(0, int(chG[i] + 0.5), 255),
                                  qBound(0, int(chB[i] + 0.5), 255));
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
    gaussianBlurAxis(b, a, double(radius), true);
    gaussianBlurAxis(a, b, double(radius), false);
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
