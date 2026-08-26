#pragma once

#include "daemonlistreader.h"
#include <QList>
#include <QMap>

class MetricAggregator {
public:
    MetricAggregator() = default;
    QList<DaemonMetrics> aggregate(const QList<DaemonMetrics> &daemons);

private:
    QMap<qint64, DaemonMetrics> mapDaemons(const QList<DaemonMetrics> &daemons);
    void sumChildMetricsToParents(QMap<qint64, DaemonMetrics> &processMap);
    QList<DaemonMetrics> mapToList(const QMap<qint64, DaemonMetrics> &processMap);
    void addMetricsToAncestors(const DaemonMetrics &child, QMap<qint64, DaemonMetrics> &processMap);
};