#include "metricaggregator.h"

QList<DaemonMetrics> MetricAggregator::aggregate(const QList<DaemonMetrics> &daemons) {
    QMap<qint64, DaemonMetrics> processMap = mapDaemons(daemons);

    // Ініціалізуємо загальні показники власними значеннями
    for (auto &d : processMap) {
        d.totalCpuUsagePercent = d.cpuUsagePercent;
        d.totalMemoryUsageMegabytes = d.memoryUsageMegabytes;
    }

    sumChildMetricsToParents(processMap);
    return mapToList(processMap);
}

QMap<qint64, DaemonMetrics> MetricAggregator::mapDaemons(const QList<DaemonMetrics> &daemons) {
    QMap<qint64, DaemonMetrics> map;
    for (const DaemonMetrics &daemon : daemons) {
        map.insert(daemon.id, daemon);
    }
    return map;
}

void MetricAggregator::sumChildMetricsToParents(QMap<qint64, DaemonMetrics> &processMap) {
    for (const DaemonMetrics &child : processMap.values()) {
        addMetricsToAncestors(child, processMap);
    }
}

void MetricAggregator::addMetricsToAncestors(const DaemonMetrics &child, QMap<qint64, DaemonMetrics> &processMap) {
    qint64 parentId = child.parentProcessId;
    while (processMap.contains(parentId) && parentId != child.id && parentId > 0) {

        processMap[parentId].totalCpuUsagePercent += child.cpuUsagePercent;
        processMap[parentId].totalMemoryUsageMegabytes += child.memoryUsageMegabytes;
        parentId = processMap[parentId].parentProcessId;
    }
}

QList<DaemonMetrics> MetricAggregator::mapToList(const QMap<qint64, DaemonMetrics> &processMap) {
    return processMap.values();
}