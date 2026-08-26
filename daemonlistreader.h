#pragma once

#include <QString>
#include <QList>
#include <unistd.h> // Потрібно для sysconf та _SC_CLK_TCK
#include <QMap>

struct DaemonMetrics {
    qint64 id;
    qint64 parentProcessId;
    int userId;
    QString name;
    QString cgroup;
    double cpuUsagePercent;
    double totalCpuUsagePercent;
    double memoryUsageMegabytes;
    double totalMemoryUsageMegabytes;
    double NetworkTrafficKilobytes;
};

class DaemonListReader {
public:
    DaemonListReader() = default;
    QList<DaemonMetrics> readAllDaemons();

private:
    double calculateCpuUsage(qint64 processId, const QString &statContent); // Онови аргументи
    QList<qint64> getActiveProcessIds();
    DaemonMetrics readMetricsForProcess(qint64 processId, double systemUptime);
    QString parseCgroup(const QString &cgroupContent);
    double getSystemUptime();
    double calculateCpuUsage(const QString &statContent, double systemUptime);

    QString readProcFile(qint64 processId, const QString &fileName);
    QString parseProcessName(qint64 processId);
    int parseUserId(const QString &statusContent);
    double parseMemoryUsage(const QString &statusContent);
    qint64 parseParentProcessId(const QString &statContent);
    QMap<qint64, qint64> prevTicks; // Зберігає суму uTime + sTime

};