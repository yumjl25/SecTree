#include "main_window.h"
#include <QHash>
#include <QSplitter>
#include <QStatusBar>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QVariant>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("SecTree");
    resize(900, 560);

    m_tree = new QTreeWidget;
    m_tree->setHeaderLabels({"Название", "Тип"});
    m_tree->setColumnWidth(0, 260);

    m_view = new QTextBrowser;
    m_view->setPlaceholderText("Выберите статью в дереве слева");

    auto *splitter = new QSplitter;
    splitter->addWidget(m_tree);
    splitter->addWidget(m_view);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({430, 470});
    setCentralWidget(splitter);

    statusBar()->showMessage("БД: подключена");

    // Сигнал дерева "выбор изменился" вызывает наш метод
    connect(m_tree, &QTreeWidget::itemSelectionChanged,
            this, &MainWindow::onSelectionChanged);

    loadTree();
}

void MainWindow::loadTree()
{
    m_tree->clear();
    const QVector<Node> nodes = m_repo.loadAll();

    // Проход 1: создаём элементы для всех узлов
    QHash<int, QTreeWidgetItem *> items;
    for (const Node &n : nodes) {
        auto *item = new QTreeWidgetItem(
            QStringList{n.title, nodeTypeRussian(n.type)});
        item->setData(0, Qt::UserRole, n.id);
        item->setData(1, Qt::UserRole, static_cast<int>(n.type));
        items.insert(n.id, item);
    }

    // Проход 2: связываем узлы с родителями
    for (const Node &n : nodes) {
        if (!n.parentId)
            m_tree->addTopLevelItem(items[n.id]);
        else
            items[*n.parentId]->addChild(items[n.id]);
    }
    m_tree->expandAll();
}

void MainWindow::onSelectionChanged()
{
    const auto selected = m_tree->selectedItems();
    if (selected.isEmpty()) {
        m_view->clear();
        return;
    }

    QTreeWidgetItem *item = selected.first();
    const int id = item->data(0, Qt::UserRole).toInt();
    const auto type = static_cast<NodeType>(item->data(1, Qt::UserRole).toInt());

    if (type == NodeType::Article) {
        // setPlainText показывает текст как есть и не исполняет HTML
        m_view->setPlainText(item->text(0) + "\n\n" + m_repo.articleText(id));
    } else {
        m_view->clear();
    }
}