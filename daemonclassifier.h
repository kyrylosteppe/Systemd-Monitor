#pragma once

#include "daemonlistreader.h"
#include <QList>

struct ClassifiedDaemons {
    QList<DaemonMetrics> applications;
    QList<DaemonMetrics> system;
    QList<DaemonMetrics> kernel;
};

class DaemonClassifier {
public:
    DaemonClassifier() = default;
    ClassifiedDaemons classify(const QList<DaemonMetrics> &daemons);

private:
    bool isKernelSpace(const DaemonMetrics &daemon);
    bool isUserSpace(const DaemonMetrics &daemon);
    qint64 parseParentProcessId(const QString &statContent);
};