#include "daemonclassifier.h"

ClassifiedDaemons DaemonClassifier::classify(const QList<DaemonMetrics> &daemons) {
    ClassifiedDaemons result;
    for (const DaemonMetrics &daemon : daemons) {
        if (isKernelSpace(daemon)) {
            result.kernel.append(daemon);
        } else if (isUserSpace(daemon)) {
            result.applications.append(daemon);
        } else {
            result.system.append(daemon);
        }
    }
    return result;
}

bool DaemonClassifier::isKernelSpace(const DaemonMetrics &daemon) {
    return (daemon.id == 2 || daemon.parentProcessId == 2);
}

bool DaemonClassifier::isUserSpace(const DaemonMetrics &daemon) {
    if (daemon.cgroup == "system.slice") return false;
    if (daemon.cgroup == "app.slice") return true;
    return daemon.userId >= 1000;
}