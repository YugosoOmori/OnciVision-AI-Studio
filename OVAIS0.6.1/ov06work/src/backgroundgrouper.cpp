#include "backgroundgrouper.h"

#include <QImage>
#include <QImageReader>
#include <QFileInfo>
#include <QColor>
#include <QtMath>
#include <array>
#include <algorithm>
#include <limits>

namespace {
// 4 peripheral regions x (HSV histogram + structural/edge statistics).
// The center is deliberately down-weighted because people commonly occupy it.
constexpr int kBins = 8;
constexpr int kRegions = 4;
constexpr int kHistPerRegion = kBins * 3;
constexpr int kStatsPerRegion = 4;
constexpr int kFeatureCount = kRegions * (kHistPerRegion + kStatsPerRegion);

struct Descriptor { std::array<double, kFeatureCount> values{}; };

Descriptor describe(const QImage &source)
{
    QImage img = source.convertToFormat(QImage::Format_RGB32)
                         .scaled(192, 144, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    Descriptor d;
    const int w = img.width(), h = img.height();

    for (int region = 0; region < kRegions; ++region) {
        std::array<double, kHistPerRegion> hist{};
        double sumS = 0, sumV = 0, sumEdge = 0, sumLuma = 0;
        int count = 0, edgeCount = 0;
        for (int y = 1; y < h - 1; y += 2) {
            for (int x = 1; x < w - 1; x += 2) {
                bool take = false;
                if (region == 0) take = y < h * 0.28;                 // upper wall / ceiling
                if (region == 1) take = y >= h * 0.78;                // floor / lower furniture
                if (region == 2) take = x < w * 0.20;                 // left background
                if (region == 3) take = x >= w * 0.80;                // right background
                if (!take) continue;

                const QColor c = img.pixelColor(x, y);
                const int hue = c.hsvHue() < 0 ? 0 : c.hsvHue();
                const int sat = c.hsvSaturation();
                const int val = c.value();
                const int bins[3] = {
                    qBound(0, hue * kBins / 360, kBins - 1),
                    qBound(0, sat * kBins / 256, kBins - 1),
                    qBound(0, val * kBins / 256, kBins - 1)
                };
                for (int ch = 0; ch < 3; ++ch) hist[ch * kBins + bins[ch]] += 1.0;
                sumS += sat / 255.0;
                sumV += val / 255.0;
                const double luma = (0.299*c.red() + 0.587*c.green() + 0.114*c.blue()) / 255.0;
                sumLuma += luma;

                const QColor right = img.pixelColor(x + 1, y);
                const QColor down = img.pixelColor(x, y + 1);
                const double gx = qAbs(c.red()-right.red()) + qAbs(c.green()-right.green()) + qAbs(c.blue()-right.blue());
                const double gy = qAbs(c.red()-down.red()) + qAbs(c.green()-down.green()) + qAbs(c.blue()-down.blue());
                const double edge = (gx + gy) / (6.0 * 255.0);
                sumEdge += edge;
                if (edge > 0.10) ++edgeCount;
                ++count;
            }
        }
        if (!count) continue;
        const int offset = region * (kHistPerRegion + kStatsPerRegion);
        for (int i = 0; i < kHistPerRegion; ++i)
            d.values[offset + i] = hist[i] / (count * 3.0);
        d.values[offset + kHistPerRegion + 0] = sumS / count;
        d.values[offset + kHistPerRegion + 1] = sumV / count;
        d.values[offset + kHistPerRegion + 2] = sumEdge / count;
        d.values[offset + kHistPerRegion + 3] = static_cast<double>(edgeCount) / count;
    }
    return d;
}

double distance(const Descriptor &a, const Descriptor &b)
{
    // Region weighting: upper/side backgrounds carry more room/decor evidence
    // than the floor, which varies with camera tilt and subject distance.
    constexpr double weights[kRegions] = {1.25, 0.65, 1.10, 1.10};
    double total = 0.0, weightTotal = 0.0;
    for (int r = 0; r < kRegions; ++r) {
        const int offset = r * (kHistPerRegion + kStatsPerRegion);
        double hist = 0.0;
        for (int i = 0; i < kHistPerRegion; ++i) {
            const double delta = a.values[offset+i] - b.values[offset+i];
            hist += delta * delta;
        }
        hist = qSqrt(hist / kHistPerRegion);
        double stats = 0.0;
        for (int i = 0; i < kStatsPerRegion; ++i) {
            const double delta = a.values[offset+kHistPerRegion+i] - b.values[offset+kHistPerRegion+i];
            stats += delta * delta;
        }
        stats = qSqrt(stats / kStatsPerRegion);
        total += weights[r] * (0.78 * hist + 0.22 * stats);
        weightTotal += weights[r];
    }
    return total / weightTotal;
}

struct Cluster {
    QVector<int> indices;
    Descriptor centroid;
};

QVector<Cluster> makeClusters(const QVector<Descriptor> &descriptors,
                              const QVector<int> &originalIndices,
                              double threshold)
{
    QVector<Cluster> clusters;
    for (int i = 0; i < descriptors.size(); ++i) {
        int best = -1;
        double bestDistance = std::numeric_limits<double>::max();
        for (int c = 0; c < clusters.size(); ++c) {
            const double d = distance(descriptors[i], clusters[c].centroid);
            if (d < bestDistance) { bestDistance = d; best = c; }
        }
        if (best >= 0 && bestDistance <= threshold) {
            Cluster &cluster = clusters[best];
            const double oldN = cluster.indices.size();
            const double newN = oldN + 1.0;
            for (int k = 0; k < kFeatureCount; ++k)
                cluster.centroid.values[k] = (cluster.centroid.values[k] * oldN + descriptors[i].values[k]) / newN;
            cluster.indices.append(originalIndices[i]);
        } else {
            Cluster c;
            c.indices.append(originalIndices[i]);
            c.centroid = descriptors[i];
            clusters.append(c);
        }
    }

    // Global consolidation pass: reduce order-dependent fragmentation by
    // merging clusters whose prototypes are still within the same threshold.
    bool merged = true;
    while (merged) {
        merged = false;
        for (int a = 0; a < clusters.size() && !merged; ++a) {
            for (int b = a + 1; b < clusters.size(); ++b) {
                if (distance(clusters[a].centroid, clusters[b].centroid) > threshold) continue;
                const double na = clusters[a].indices.size();
                const double nb = clusters[b].indices.size();
                for (int k = 0; k < kFeatureCount; ++k)
                    clusters[a].centroid.values[k] = (clusters[a].centroid.values[k]*na + clusters[b].centroid.values[k]*nb)/(na+nb);
                clusters[a].indices += clusters[b].indices;
                clusters.removeAt(b);
                merged = true;
                break;
            }
        }
    }
    return clusters;
}
}

QVector<RoomCluster> BackgroundGrouper::groupHierarchical(
    const QStringList &files, double decorThreshold, QStringList *warnings,
    const std::function<void(int)> &progress)
{
    QVector<Descriptor> descriptors;
    QVector<int> validIndices;
    descriptors.reserve(files.size());
    validIndices.reserve(files.size());

    for (int i = 0; i < files.size(); ++i) {
        QImageReader reader(files.at(i));
        reader.setAutoTransform(true);
        reader.setDecideFormatFromContent(true);
        reader.setScaledSize(QSize(192, 144));
        const QImage image = reader.read();
        if (image.isNull()) {
            if (warnings) warnings->append(QFileInfo(files.at(i)).fileName() +
                ": decodare indisponibilă; pentru Sony ARW este necesară integrarea LibRaw.");
        } else {
            descriptors.append(describe(image));
            validIndices.append(i);
        }
        if (progress && (i % 2 == 0 || i + 1 == files.size()))
            progress(files.isEmpty() ? 35 : (i + 1) * 35 / files.size());
    }

    // Room grouping is intentionally broader than decor grouping. The UI
    // threshold controls decor strictness; room threshold has a conservative floor.
    const double roomThreshold = qMax(0.060, decorThreshold * 2.15);
    const auto roomClusters = makeClusters(descriptors, validIndices, roomThreshold);
    QVector<RoomCluster> result;
    int roomNo = 1;
    int decorTotal = 0;
    for (const Cluster &room : roomClusters) {
        RoomCluster roomOut;
        roomOut.name = QString("Încăpere %1").arg(roomNo++, 2, 10, QChar('0'));

        QVector<Descriptor> roomDescriptors;
        QVector<int> roomIndices;
        for (int original : room.indices) {
            const int pos = validIndices.indexOf(original);
            if (pos >= 0) { roomDescriptors.append(descriptors[pos]); roomIndices.append(original); }
        }
        const auto decorClusters = makeClusters(roomDescriptors, roomIndices, decorThreshold);
        int decorNo = 1;
        for (const Cluster &decor : decorClusters) {
            DecorCluster decorOut;
            decorOut.name = QString("Decor %1").arg(decorNo++, 2, 10, QChar('0'));
            decorOut.photoIndices = decor.indices;
            decorOut.confidence = decor.indices.size() > 1 ? 0.75 : 0.40;
            roomOut.decors.append(decorOut);
            ++decorTotal;
        }
        result.append(roomOut);
        if (progress) progress(35 + (roomNo - 1) * 65 / static_cast<int>(qMax<qsizetype>(1, roomClusters.size())));
    }
    if (progress) progress(100);
    return result;
}
