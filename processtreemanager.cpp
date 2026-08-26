#include "processtreemanager.h"
#include <QDir>
#include <QFile>
#include <QTreeWidgetItemIterator>
#include <QRegularExpression>

ProcessTreeManager::ProcessTreeManager(QTreeWidget *appsTree, QTreeWidget *systemTree, QTreeWidget *kernelTree, QObject *parent)
    : QObject(parent), applicationsTreeWidget(appsTree), systemTreeWidget(systemTree), kernelTreeWidget(kernelTree) {}

void ProcessTreeManager::updateTree() {
    QSet<QString> expandedApps = saveExpandedState(applicationsTreeWidget);
    QSet<QString> expandedSystem = saveExpandedState(systemTreeWidget);
    QSet<QString> expandedKernel = saveExpandedState(kernelTreeWidget);

    clearAllTrees();

    QMap<qint64, QTreeWidgetItem*> processNodes;
    QMap<qint64, int> processUserIds;

    readProcessData(processNodes, processUserIds);
    buildTreeHierarchy(processNodes, processUserIds);

    restoreExpandedState(applicationsTreeWidget, expandedApps);
    restoreExpandedState(systemTreeWidget, expandedSystem);
    restoreExpandedState(kernelTreeWidget, expandedKernel);
}

QSet<QString> ProcessTreeManager::saveExpandedState(QTreeWidget *treeWidget) {
    QSet<QString> expandedProcessIds;
    QTreeWidgetItemIterator iterator(treeWidget);
    while (*iterator) {
        if ((*iterator)->isExpanded()) expandedProcessIds.insert((*iterator)->text(0));
        ++iterator;
    }
    return expandedProcessIds;
}

void ProcessTreeManager::restoreExpandedState(QTreeWidget *treeWidget, const QSet<QString> &expandedProcessIds) {
    QTreeWidgetItemIterator iterator(treeWidget);
    while (*iterator) {
        if (expandedProcessIds.contains((*iterator)->text(0))) (*iterator)->setExpanded(true);
        ++iterator;
    }
}

void ProcessTreeManager::clearAllTrees() {
    applicationsTreeWidget->clear();
    systemTreeWidget->clear();
    kernelTreeWidget->clear();
}

void ProcessTreeManager::readProcessData(QMap<qint64, QTreeWidgetItem*> &processNodes, QMap<qint64, int> &processUserIds) {
    QDir procDirectory("/proc");
    for (const QString &directoryName : procDirectory.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        qint64 processId = directoryName.toLongLong();
        if (processId == 0) continue;

        QFile statFile(QString("/proc/%1/stat").arg(processId));
        QFile statusFile(QString("/proc/%1/status").arg(processId));

        if (statFile.open(QIODevice::ReadOnly) && statusFile.open(QIODevice::ReadOnly)) {
            QString statData = statFile.readAll();
            QString statusData = statusFile.readAll();

            int leftParenthesis = statData.indexOf('(');
            int rightParenthesis = statData.lastIndexOf(')');
            if (leftParenthesis == -1 || rightParenthesis == -1) continue;

            int uidIndex = statusData.indexOf("Uid:");
            int userId = (uidIndex != -1) ? statusData.mid(uidIndex, 30).split(QRegularExpression("\\s+")).value(1).toInt() : 0;

            QString processName = statData.mid(leftParenthesis + 1, rightParenthesis - leftParenthesis - 1);
            qint64 parentProcessId = statData.mid(rightParenthesis + 2).split(' ').value(1).toLongLong();

            auto *treeItem = new QTreeWidgetItem({QString::number(processId), processName});
            treeItem->setData(0, Qt::UserRole, parentProcessId);

            processNodes[processId] = treeItem;
            processUserIds[processId] = userId;
        }
    }
}

void ProcessTreeManager::buildTreeHierarchy(const QMap<qint64, QTreeWidgetItem*> &processNodes, const QMap<qint64, int> &processUserIds) {
    for (auto *treeItem : processNodes) {
        qint64 processId = treeItem->text(0).toLongLong();
        qint64 parentProcessId = treeItem->data(0, Qt::UserRole).toLongLong();

        QTreeWidget *targetTreeWidget = (processId == 2 || parentProcessId == 2) ? kernelTreeWidget : (processUserIds[processId] >= 1000 ? applicationsTreeWidget : systemTreeWidget);

        if (processNodes.contains(parentProcessId) && processUserIds[processId] == processUserIds[parentProcessId] && processId != 2) {
            processNodes[parentProcessId]->addChild(treeItem);
        } else {
            targetTreeWidget->addTopLevelItem(treeItem);
        }
    }
}