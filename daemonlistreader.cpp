#include "daemonlistreader.h"
#include <QDir>
#include <QFile>
#include <QRegularExpression>

QList<DaemonMetrics> DaemonListReader::readAllDaemons() {
    QList<DaemonMetrics> metricsList;
    double currentUptime = getSystemUptime();

    for (qint64 processId : getActiveProcessIds()) {
        metricsList.append(readMetricsForProcess(processId, currentUptime));
    }
    return metricsList;
}

QList<qint64> DaemonListReader::getActiveProcessIds() {
    QList<qint64> activeIds;
    for (const QString &folderName : QDir("/proc").entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        qint64 processId = folderName.toLongLong();
        if (processId > 0) activeIds.append(processId);
    }
    return activeIds;
}

DaemonMetrics DaemonListReader::readMetricsForProcess(qint64 processId, double systemUptime) {
    DaemonMetrics metrics;
    metrics.id = processId;
    metrics.name = parseProcessName(processId);

    QString statusContent = readProcFile(processId, "status");
    metrics.userId = parseUserId(statusContent);
    metrics.memoryUsageMegabytes = parseMemoryUsage(statusContent);

    QString statContent = readProcFile(processId, "stat");
    metrics.parentProcessId = parseParentProcessId(statContent);
    metrics.cpuUsagePercent = calculateCpuUsage(processId, statContent);
    QString cgroupContent = readProcFile(processId, "cgroup");
    metrics.cgroup = parseCgroup(cgroupContent);

    return metrics;
}

double DaemonListReader::getSystemUptime() {
    QFile file("/proc/uptime");
    if (!file.open(QIODevice::ReadOnly)) return 0.0;
    return QString(file.readAll()).split(' ').first().toDouble();
}

double DaemonListReader::calculateCpuUsage(qint64 processId, const QString &statContent) {
    int rightParenthesis = statContent.lastIndexOf(')');
    QStringList tokens = statContent.mid(rightParenthesis + 2).split(' ');

    // Перевірка на достатню кількість токенів (мінімум 13-й і 14-й)
    if (tokens.size() < 15) return 0.0;

    qint64 currentTicks = tokens[11].toLongLong() + tokens[12].toLongLong();

    double cpuPercent = 0.0;
    if (prevTicks.contains(processId)) {
        qint64 diff = currentTicks - prevTicks[processId];
        cpuPercent = (diff * 100.0) / (sysconf(_SC_CLK_TCK));
    }
    prevTicks[processId] = currentTicks;

    int cores = sysconf(_SC_NPROCESSORS_ONLN);
    return (cores > 0) ? (cpuPercent / cores) : cpuPercent;
}

qint64 DaemonListReader::parseParentProcessId(const QString &statContent) {
    int rightParenthesis = statContent.lastIndexOf(')');
    if (rightParenthesis == -1) return 0;

    QString dataAfterName = statContent.mid(rightParenthesis + 2);
    return dataAfterName.split(' ').value(1).toLongLong();
}

QString DaemonListReader::readProcFile(qint64 processId, const QString &fileName) {
    QFile file(QString("/proc/%1/%2").arg(processId).arg(fileName));
    if (!file.open(QIODevice::ReadOnly)) return "";
    return QString(file.readAll());
}

QString DaemonListReader::parseProcessName(qint64 processId) {
    return readProcFile(processId, "comm").trimmed();
}

int DaemonListReader::parseUserId(const QString &statusContent) {
    QRegularExpression regex("Uid:\\s+(\\d+)");
    QRegularExpressionMatch match = regex.match(statusContent);
    if (match.hasMatch()) return match.captured(1).toInt();
    return 0;
}

double DaemonListReader::parseMemoryUsage(const QString &statusContent) {
    QRegularExpression regex("VmRSS:\\s+(\\d+)\\s+kB");
    QRegularExpressionMatch match = regex.match(statusContent);
    if (match.hasMatch()) return match.captured(1).toDouble() / 1024.0;
    return 0.0;
}
QString DaemonListReader::parseCgroup(const QString &cgroupContent) {
    if (cgroupContent.contains("system.slice")) return "system.slice";
    if (cgroupContent.contains("app.slice")) return "app.slice";
    if (cgroupContent.contains("user.slice")) return "user.slice";
    return "";
}