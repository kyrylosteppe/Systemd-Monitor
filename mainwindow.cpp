#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMenu>
#include <QApplication>
#include <QTreeWidgetItemIterator>
#include <QSet>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);
    connect(ui->searchBox, &QLineEdit::textChanged, this, &MainWindow::onSearchTextChanged);

    ui->mainTree->setSortingEnabled(true); // Вмикаємо сортування по кліку на заголовок

    ui->mainTree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->mainTree, &QWidget::customContextMenuRequested, this, &MainWindow::showContextMenu);

    ui->mainTree->sortByColumn(2, Qt::DescendingOrder); // За замовчуванням сортуємо за CPU (від більшого)

    refreshDaemonMonitor();
    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::refreshDaemonMonitor);
    timer->start(1000);
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::refreshDaemonMonitor() {
    QList<DaemonMetrics> allDaemons = listReader.readAllDaemons();
    QList<DaemonMetrics> aggregated = aggregator.aggregate(allDaemons);
    ClassifiedDaemons groups = classifier.classify(aggregated);

    QSet<QString> exp;
    QTreeWidgetItemIterator it(ui->mainTree);
    while (*it) { if ((*it)->isExpanded()) exp.insert((*it)->text(0)); ++it; }

    ui->mainTree->clear();

    // Створюємо елементи з батьком ui->mainTree
    auto *appRoot = new QTreeWidgetItem(ui->mainTree, {"Програми"});
    auto *sysRoot = new QTreeWidgetItem(ui->mainTree, {"Система"});
    auto *kerRoot = new QTreeWidgetItem(ui->mainTree, {"Ядро"});

    // Додаємо їх у дерево як верхній рівень
    ui->mainTree->addTopLevelItem(appRoot);
    ui->mainTree->addTopLevelItem(sysRoot);
    ui->mainTree->addTopLevelItem(kerRoot);

    buildCategoryBranch(appRoot, groups.applications);
    buildCategoryBranch(sysRoot, groups.system);
    buildCategoryBranch(kerRoot, groups.kernel);

    QTreeWidgetItemIterator it2(ui->mainTree);
    while (*it2) { if (exp.contains((*it2)->text(0))) (*it2)->setExpanded(true); ++it2; }
}

void MainWindow::buildCategoryBranch(QTreeWidgetItem *categoryRoot, const QList<DaemonMetrics> &daemons) {
    QMap<qint64, QTreeWidgetItem*> itemMap;

    // 1. Створюємо всі елементи
    for (const DaemonMetrics &d : daemons) {
        auto *item = new NumericTreeWidgetItem();

        item->setText(0, QString::number(d.id));
        item->setText(1, d.name);

        // Перевіряємо, чи є в нас "група" (тобто чи є діти, або чи відрізняється total від self)
        bool hasChildren = (d.totalCpuUsagePercent > d.cpuUsagePercent + 0.01) ||
                           (d.totalMemoryUsageMegabytes > d.memoryUsageMegabytes + 0.1);

        if (hasChildren) {
            item->setText(2, QString("%1% (%2%)").arg(d.cpuUsagePercent, 0, 'f', 1).arg(d.totalCpuUsagePercent, 0, 'f', 1));
            item->setText(3, QString("%1 MB (%2 MB)").arg(d.memoryUsageMegabytes, 0, 'f', 1).arg(d.totalMemoryUsageMegabytes, 0, 'f', 1));
        } else {
            item->setText(2, QString("%1%").arg(d.cpuUsagePercent, 0, 'f', 1));
            item->setText(3, QString("%1 MB").arg(d.memoryUsageMegabytes, 0, 'f', 1));
        }

        item->setData(2, Qt::UserRole, d.totalCpuUsagePercent);
        item->setData(3, Qt::UserRole, d.totalMemoryUsageMegabytes);

        itemMap[d.id] = item;
    }

    // 2. Будуємо ієрархію
    for (const DaemonMetrics &d : daemons) {
        if (d.parentProcessId > 0 && itemMap.contains(d.parentProcessId)) {
            itemMap[d.parentProcessId]->addChild(itemMap[d.id]);
        } else {
            categoryRoot->addChild(itemMap[d.id]);
        }
    }
}

void MainWindow::onSearchTextChanged(const QString &searchText) {
    for (int i = 0; i < ui->mainTree->topLevelItemCount(); ++i) {
        applySearchFilter(ui->mainTree->topLevelItem(i), searchText);
    }
}

bool MainWindow::applySearchFilter(QTreeWidgetItem *item, const QString &searchText) {
    bool childMatches = filterChildren(item, searchText);
    bool itemMatches = matchesSearchCriteria(item, searchText);

    bool shouldBeVisible = itemMatches || childMatches;
    item->setHidden(!shouldBeVisible);

    return shouldBeVisible;
}

bool MainWindow::filterChildren(QTreeWidgetItem *parent, const QString &searchText) {
    bool anyChildVisible = false;
    for (int i = 0; i < parent->childCount(); ++i) {
        if (applySearchFilter(parent->child(i), searchText)) {
            anyChildVisible = true;
        }
    }
    return anyChildVisible;
}

bool MainWindow::matchesSearchCriteria(QTreeWidgetItem *item, const QString &searchText) {
    if (searchText.isEmpty()) return true;

    bool matchId = item->text(0).contains(searchText, Qt::CaseInsensitive);
    bool matchName = item->text(1).contains(searchText, Qt::CaseInsensitive);

    return matchId || matchName;
}

void MainWindow::showContextMenu(const QPoint &pos) {
    if (auto item = ui->mainTree->itemAt(pos)) {
        QMenu menu(this);
        QAction *actId = menu.addAction("Копіювати ID");
        QAction *actName = menu.addAction("Копіювати Назву");
        QAction *res = menu.exec(ui->mainTree->viewport()->mapToGlobal(pos));
        if (res == actId) QApplication::clipboard()->setText(item->text(0));
        if (res == actName) QApplication::clipboard()->setText(item->text(1));
    }
}
void MainWindow::copySelectedItem() {}

