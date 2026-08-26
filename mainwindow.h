#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTreeWidget>
#include <QLineEdit>
#include "daemonlistreader.h"
#include "daemonclassifier.h"
#include "metricaggregator.h" // Додаємо агрегатор
#include <QClipboard>
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

// Клас, що вчить дерево сортувати за прихованими числами, а не за текстом
class NumericTreeWidgetItem : public QTreeWidgetItem {
public:
    using QTreeWidgetItem::QTreeWidgetItem;
    bool operator<(const QTreeWidgetItem &other) const override {
        int column = treeWidget()->sortColumn();
        if (column == 0 || column == 2 || column == 3) { // Колонки ID, CPU, RAM
            return data(column, Qt::UserRole).toDouble() < other.data(column, Qt::UserRole).toDouble();
        }
        return QTreeWidgetItem::operator<(other); // Для назви залишаємо алфавітне
    }
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onSearchTextChanged(const QString &searchText);
    void showContextMenu(const QPoint &pos);
    void copySelectedItem();

private:
    Ui::MainWindow *ui;
    DaemonListReader listReader;
    DaemonClassifier classifier;
    MetricAggregator aggregator; // Створюємо екземпляр

    void refreshDaemonMonitor();
    void buildCategoryBranch(QTreeWidgetItem *categoryRoot, const QList<DaemonMetrics> &daemons);

    bool applySearchFilter(QTreeWidgetItem *item, const QString &searchText);
    bool filterChildren(QTreeWidgetItem *parent, const QString &searchText);
    bool matchesSearchCriteria(QTreeWidgetItem *item, const QString &searchText);
};
#endif