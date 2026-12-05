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
#include <QVBoxLayout>
#include <QPushButton>
#include <QHBoxLayout>
#include <QSet>
#include <QTreeWidgetItemIterator>
#include <QComboBox>
#include <exception>

MainWindow::MainWindow(UserRole role, const QString& login, QWidget* parent) : QMainWindow(parent), m_role(role), m_login(login), m_service(role){
    QString roleName =
        m_role == UserRole::Author
            ? "Автор"
            : "Читатель";

    setWindowTitle(
        "SecTree — " + roleName + " (" + m_login + ")"
    );
    resize(900, 560);

    m_tree = new QTreeWidget;
    m_tree->setHeaderLabels({"Название", "Тип"});
    m_tree->setColumnWidth(0, 260);
    m_tree->setSortingEnabled(true);
    m_tree->sortItems(0, Qt::AscendingOrder);

    m_view = new QTextBrowser;
    m_view->setPlaceholderText("Выберите статью в дереве слева");

    auto *splitter = new QSplitter;
    m_search = new QLineEdit;
    m_search->setPlaceholderText("Поиск по базе знаний...");
    m_search->setClearButtonEnabled(true);

    auto *searchButton = new QPushButton("Найти");

    auto *searchLayout = new QHBoxLayout;
    searchLayout->addWidget(m_search);
    searchLayout->addWidget(searchButton);

    auto *leftPanel = new QWidget;
    auto *leftLayout = new QVBoxLayout(leftPanel);
    

    leftLayout->addLayout(searchLayout);
    m_filter = new QComboBox;

    m_filter->addItems({
        "Все узлы",
        "Разделы",
        "Подразделы",
        "Статьи"
    });

    leftLayout->addWidget(m_filter);

    connect(m_filter, &QComboBox::currentIndexChanged,
            this, [this](int) {
        onSearch();
    });
    leftLayout->addWidget(m_tree);

    splitter->addWidget(leftPanel);

    connect(searchButton, &QPushButton::clicked,
            this, &MainWindow::onSearch);

    connect(m_search, &QLineEdit::returnPressed,
            this, &MainWindow::onSearch);

    connect(m_search, &QLineEdit::textChanged,
            this, [this](const QString& text) {
        if (text.trimmed().isEmpty())
            onSearch();
    });
    splitter->addWidget(m_view);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({430, 470});
    setCentralWidget(splitter);

    statusBar()->showMessage("БД: подключена");

    connect(m_tree, &QTreeWidget::itemSelectionChanged,
            this, &MainWindow::onSelectionChanged);

    auto *toolbar = addToolBar("Управление");
    toolbar->setMovable(false);

    if (m_role == UserRole::Author){
        toolbar->addAction(
            "Добавить",
            this, &MainWindow::onAddNode
        );

        toolbar->addAction(
            "Изменить",
            this, &MainWindow::onEditNode
        );

        toolbar->addAction(
            "Переместить",
            this, &MainWindow::onMoveNode
        );

        toolbar->addAction(
            "Удалить",
            this, &MainWindow::onDeleteNode
        );

        toolbar->addSeparator();

        toolbar->addAction(
            "Сменить пароль",
            this, &MainWindow::onChangePassword
        );

        toolbar->addSeparator();
    }

    toolbar->addAction("Обновить", this, [this]() {
        try {
            loadTree();
        }
        catch (const std::exception& e) {
            QMessageBox::critical(this, "Ошибка",
                QString::fromUtf8(e.what()));
        }
    });
    toolbar->addAction(
        "Выход",
        this, &QWidget::close
    );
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
    onSearch();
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

void MainWindow::onSearch(){
    try {
        QString text = m_search->text().trimmed();
        int filter = m_filter->currentIndex();

        QSet<int> matchedIds;
        QSet<int> visibleIds;

        if (!text.isEmpty()) {
            QVector<int> found = m_service.searchNodes(text);

            for (int id : found)
                matchedIds.insert(id);
        }

        int count = 0;

        QTreeWidgetItemIterator it(m_tree);

        while (*it) {
            QTreeWidgetItem *item = *it;

            int id = item->data(0, Qt::UserRole).toInt();
            int type = item->data(1, Qt::UserRole).toInt();

            bool matchesSearch =
                text.isEmpty() || matchedIds.contains(id);

            bool matchesType =
                filter == 0 || type == filter - 1;

            if (matchesSearch && matchesType) {
                ++count;
                visibleIds.insert(id);

                QTreeWidgetItem *parent = item->parent();

                while (parent) {
                    visibleIds.insert(
                        parent->data(0, Qt::UserRole).toInt()
                    );

                    parent = parent->parent();
                }
            }

            ++it;
        }

        QTreeWidgetItemIterator current(m_tree);

        while (*current) {
            QTreeWidgetItem *item = *current;

            int id = item->data(0, Qt::UserRole).toInt();

            item->setHidden(!visibleIds.contains(id));

            ++current;
        }

        m_tree->clearSelection();
        m_view->clear();
        m_tree->expandAll();

        statusBar()->showMessage(
            "Найдено узлов: " + QString::number(count)
        );
    }
    catch (const std::exception& e){
        QMessageBox::warning(this, "Ошибка",
            QString::fromUtf8(e.what()));
    }
}

void MainWindow::onChangePassword(){
    if (m_role != UserRole::Author)
        return;

    bool ok;

    QString oldPassword = QInputDialog::getText(
        this,
        "Смена пароля",
        "Текущий пароль:",
        QLineEdit::Password,
        QString(),
        &ok
    );

    if (!ok)
        return;

    QString newPassword = QInputDialog::getText(
        this,
        "Смена пароля",
        "Новый пароль:",
        QLineEdit::Password,
        QString(),
        &ok
    );

    if (!ok)
        return;

    QString confirmation = QInputDialog::getText(
        this,
        "Смена пароля",
        "Повторите новый пароль:",
        QLineEdit::Password,
        QString(),
        &ok
    );

    if (!ok)
        return;

    try {
        m_auth.changePassword(
            m_login,
            oldPassword,
            newPassword,
            confirmation
        );

        QMessageBox::information(
            this,
            "Смена пароля",
            "Пароль успешно изменён"
        );
    }
    catch (const std::exception& e){
        QMessageBox::warning(
            this,
            "Ошибка",
            QString::fromUtf8(e.what())
        );
    }
}