#pragma once

#include <QStringList>
#include <QVector>
#include <functional>

struct DecorCluster
{
    QString name;
    QVector<int> photoIndices;
    double confidence = 0.0;
};

struct RoomCluster
{
    QString name;
    QVector<DecorCluster> decors;
};

class BackgroundGrouper
{
public:
    // Hierarchical, experimental grouping: broad room similarity first,
    // then stricter decor similarity inside each room.
    // Indices refer to the original input QStringList.
    static QVector<RoomCluster> groupHierarchical(
        const QStringList &files,
        double decorThreshold,
        QStringList *warnings = nullptr,
        const std::function<void(int)> &progress = {});
};
