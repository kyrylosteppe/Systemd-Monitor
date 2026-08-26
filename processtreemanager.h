#ifndef PROCESSTREEMANAGER_H
#define PROCESSTREEMANAGER_H

#include <QObject>
#include <QTreeWidget>
#include <QMap>
#include <QSet>

class ProcessTreeManager : public QObject {
    Q_OBJECT
public:
    explicit ProcessTreeManager(QTreeWidget *appsTree, QTreeWidget *systemTree, QTreeWidget *kernelTree, QObject *parent = nullptr);
    void updateTree();

private:
    QTreeWidget *applicationsTreeWidget;
    QTreeWidget *systemTreeWidget;
    QTreeWidget *kernelTreeWidget;

    QSet<QString> saveExpandedState(QTreeWidget *treeWidget);
    void restoreExpandedState(QTreeWidget *treeWidget, const QSet<QString> &expandedProcessIds);
    void clearAllTrees();
    void readProcessData(QMap<qint64, QTreeWidgetItem*> &processNodes, QMap<qint64, int> &processUserIds);
    void buildTreeHierarchy(const QMap<qint64, QTreeWidgetItem*> &processNodes, const QMap<qint64, int> &processUserIds);
};

#endif