#include "main_window.h"
#include <QHash>
#include <QSplitter>
#include <QStatusBar>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QVariant>
#include <QToolBar>
#include <QAction>
#include <QInputDialog>
#include <QMessageBox>
#include <QLineEdit>
#include <exception>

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

    connect(m_tree, &QTreeWidget::itemSelectionChanged,
            this, &MainWindow::onSelectionChanged);

    auto *toolbar = addToolBar("Управление");
    toolbar->setMovable(false);

    toolbar->addAction("Добавить",
        this, &MainWindow::onAddNode);

    toolbar->addAction("Изменить",
        this, &MainWindow::onEditNode);

    toolbar->addAction("Переместить",
        this, &MainWindow::onMoveNode);

    toolbar->addAction("Удалить",
        this, &MainWindow::onDeleteNode);

    toolbar->addSeparator();

    toolbar->addAction("Обновить", this, [this]() {
        try {
            loadTree();
        }
        catch (const std::exception& e) {
            QMessageBox::critical(this, "Ошибка",
                QString::fromUtf8(e.what()));
        }
    });

    loadTree();
}



void MainWindow::loadTree(){
    m_tree->clear();
    const QVector<Node> nodes = m_service.loadAll();

    QHash<int, QTreeWidgetItem *> items;
    for (const Node &n : nodes) {
        auto *item = new QTreeWidgetItem(
            QStringList{n.title, nodeTypeRussian(n.type)});
        item->setData(0, Qt::UserRole, n.id);
        item->setData(1, Qt::UserRole, static_cast<int>(n.type));
        items.insert(n.id, item);
    }

    for (const Node &n : nodes){
        if (!n.parentId)
            m_tree->addTopLevelItem(items[n.id]);
        else
            items[*n.parentId]->addChild(items[n.id]);
    }
    m_tree->expandAll();
}

void MainWindow::onSelectionChanged(){
    const auto selected = m_tree->selectedItems();
    if (selected.isEmpty()) {
        m_view->clear();
        return;
    }

    QTreeWidgetItem *item = selected.first();
    const int id = item->data(0, Qt::UserRole).toInt();
    const auto type = static_cast<NodeType>(item->data(1, Qt::UserRole).toInt());

    if (type == NodeType::Article) {
        m_view->setPlainText(item->text(0) + "\n\n" + m_service.articleText(id));
    } else {
        m_view->clear();
    }
}

int MainWindow::selectedId() const {
    auto items = m_tree->selectedItems();

    if (items.isEmpty())
        return 0;

    return items.first() ->data(0, Qt::UserRole).toInt();
}

void MainWindow::onAddNode(){
    bool ok;

    QStringList types = {
        "Раздел", "Подраздел", "Статья"
    };

    QString type = QInputDialog::getItem(this, "Добавление узла", "Тип узла:", types, 0, false, &ok);

    if (!ok)
        return;

    Node node;

    node.type = static_cast<NodeType>(
        types.indexOf(type)
    );

    if (node.type != NodeType::Section) {
        int id = selectedId();

        if (id == 0) {
            QMessageBox::warning(this, "Ошибка",
                "Выберите родительский узел");
            return;
        }

        node.parentId = id;
    }

    node.title = QInputDialog::getText(
        this, "Добавление узла",
        "Название:", QLineEdit::Normal,
        QString(), &ok
    );

    if (!ok)
        return;

    QString content;

    if (node.type == NodeType::Article) {
        content = QInputDialog::getMultiLineText(
            this, "Новая статья",
            "Текст статьи:", QString(), &ok
        );

        if (!ok)
            return;
    }

    try {
        m_service.addNode(node, content);
        loadTree();

        statusBar()->showMessage(
            "Узел добавлен", 5000
        );
    }
    catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка",
            QString::fromUtf8(e.what()));
    }
}

void MainWindow::onEditNode(){
    int id = selectedId();

    if (id == 0) {
        QMessageBox::warning(this, "Ошибка",
            "Выберите узел");
        return;
    }

    try {
        QVector<Node> nodes = m_service.loadAll();

        for (Node node : nodes) {
            if (node.id != id)
                continue;

            bool ok;

            node.title = QInputDialog::getText(
                this, "Редактирование",
                "Название:", QLineEdit::Normal,
                node.title, &ok
            );

            if (!ok)
                return;

            QString content;

            if (node.type == NodeType::Article) {
                content =
                    QInputDialog::getMultiLineText(
                        this, "Редактирование статьи",
                        "Текст статьи:",
                        m_service.articleText(id),
                        &ok
                    );

                if (!ok)
                    return;
            }

            m_service.editNode(node, content);
            loadTree();

            statusBar()->showMessage(
                "Узел изменён", 5000
            );

            return;
        }
    }
    catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка",
            QString::fromUtf8(e.what()));
    }
}

void MainWindow::onDeleteNode(){
    int id = selectedId();

    if (id == 0) {
        QMessageBox::warning(this, "Ошибка",
            "Выберите узел");
        return;
    }

    auto answer = QMessageBox::question(
        this,
        "Подтверждение удаления",
        "Удалить выбранный узел "
        "и все вложенные узлы?",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (answer != QMessageBox::Yes)
        return;

    try {
        m_service.removeNode(id);
        loadTree();

        statusBar()->showMessage(
            "Узел удалён", 5000
        );
    }
    catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка",
            QString::fromUtf8(e.what()));
    }
}

void MainWindow::onMoveNode(){
    int id = selectedId();
    if (id == 0) {
        QMessageBox::warning(this, "Ошибка", "Выберите узел");
        return;
    }

    try{
        QVector<Node> nodes = m_service.loadAll();
        QStringList titles;
        QVector<std::optional<int>> parentIds;

        titles.append("Корень дерева");
        parentIds.append(std::nullopt);

        for (const Node& node : nodes){
            if (node.id == id)
                continue;

            if (node.type == NodeType::Article)
                continue;

            titles.append(node.title + " (ID: " + QString::number(node.id) + ")");

            parentIds.append(node.id);
        }

        bool ok;

        QString selected = QInputDialog::getItem(this, "Перемещение узла", "Новый родительский узел:", titles, 0, false, &ok);

        if (!ok)
            return;

        int index = titles.indexOf(selected);

        if (index < 0)
            return;

        m_service.moveNode(id, parentIds[index]);

        loadTree();

        statusBar()->showMessage(
            "Узел перемещён", 5000
        );
    }
    catch (const std::exception& e){
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}