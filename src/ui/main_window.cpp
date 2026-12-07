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
#include <QDialog>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QFileDialog>
#include "utils/text_loader.h"
#include <QJsonObject>
#include <QJsonArray>
#include <QStringList>
#include <QDateEdit>
#include <QCheckBox>
#include <QDateTime>
#include <QDate>
#include <QSignalBlocker>
#include <algorithm>

namespace {

class SortableTreeItem : public QTreeWidgetItem {
public:
    using QTreeWidgetItem::QTreeWidgetItem;

    bool operator<(
        const QTreeWidgetItem& other
    ) const override
    {
        int column = treeWidget()->sortColumn();

        if (column == 2 || column == 3){
            return data(column, Qt::UserRole).toDateTime()
                < other.data(column, Qt::UserRole).toDateTime();
        }

        if (column == 1){
            return data(1, Qt::UserRole).toInt()
                < other.data(1, Qt::UserRole).toInt();
        }

        return QString::localeAwareCompare(
            text(column),
            other.text(column)
        ) < 0;
    }
};

}

MainWindow::MainWindow(UserRole role, const QString& login, QWidget* parent) : QMainWindow(parent), m_role(role), m_login(login), m_service(role, login), m_export(role, login){
    QString roleName =
        m_role == UserRole::Author
            ? "Автор"
            : "Читатель";

    setWindowTitle(
        "SecTree — " + roleName + " (" + m_login + ")"
    );
    resize(900, 560);

    m_tree = new QTreeWidget;
    m_tree->setHeaderLabels({
        "Название",
        "Тип",
        "Создан",
        "Изменён"
    });
    m_tree->setColumnWidth(0, 260);
    m_tree->setColumnHidden(2, true);
    m_tree->setColumnHidden(3, true);    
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
    m_searchMode = new QComboBox;

    m_searchMode->addItems({
        "По названию",
        "По тексту статьи"
    });

    leftLayout->addWidget(m_searchMode);

    m_searchResults = new QListWidget;

    m_searchResults->setMaximumHeight(180);
    m_searchResults->hide();

    leftLayout->addWidget(m_searchResults);

    connect(
        m_searchMode,
        &QComboBox::currentIndexChanged,
        this,
        [this](int){
            onSearch();
        }
    );
    m_filter = new QComboBox;

    m_filter->addItems({
        "Все узлы",
        "Разделы",
        "Подразделы",
        "Статьи"
    });

    leftLayout->addWidget(m_filter);

    m_sortField = new QComboBox;

    m_sortField->addItems({
        "По названию",
        "По типу",
        "По дате создания",
        "По дате изменения"
    });

    m_sortOrder = new QComboBox;

    m_sortOrder->addItems({
        "По возрастанию",
        "По убыванию"
    });

    auto* sortLayout = new QHBoxLayout;

    sortLayout->addWidget(m_sortField);
    sortLayout->addWidget(m_sortOrder);

    leftLayout->addLayout(sortLayout);

    m_dateFilter = new QCheckBox(
        "Фильтровать по дате изменения"
    );

    m_dateFrom = new QDateEdit(
        QDate::currentDate().addMonths(-1)
    );

    m_dateTo = new QDateEdit(
        QDate::currentDate()
    );

    m_dateFrom->setCalendarPopup(true);
    m_dateTo->setCalendarPopup(true);

    m_dateFrom->setDisplayFormat("dd.MM.yyyy");
    m_dateTo->setDisplayFormat("dd.MM.yyyy");

    m_dateFrom->setEnabled(false);
    m_dateTo->setEnabled(false);

    auto* dateLayout = new QHBoxLayout;

    dateLayout->addWidget(new QLabel("С:"));
    dateLayout->addWidget(m_dateFrom);

    dateLayout->addWidget(new QLabel("По:"));
    dateLayout->addWidget(m_dateTo);

    leftLayout->addWidget(m_dateFilter);
    leftLayout->addLayout(dateLayout);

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
            "Экспорт раздела",
            this, &MainWindow::onExportSection
        );

        toolbar->addAction(
            "Открыть файл экспорта",
            this, &MainWindow::onOpenExport
        );

        toolbar->addSeparator();

        toolbar->addAction(
            "Журнал аудита",
            this, &MainWindow::onShowAudit
        );

        toolbar->addAction(
            "Проверить целостность",
            this, &MainWindow::onCheckIntegrity
        );

        toolbar->addAction(
            "Сменить пароль",
            this, &MainWindow::onChangePassword
        );

        toolbar->addSeparator();
    }

    toolbar->addAction("Обновить", this, [this](){
        try {
            loadTree();
        }
        catch (const std::exception& e){
            QMessageBox::critical(
                this,
                "Ошибка",
                QString::fromUtf8(e.what())
            );
        }
    });

    toolbar->addAction(
        "Сводка по базе",
        this, &MainWindow::onSummary
    );

    toolbar->addAction(
        "Выход",
        this, &QWidget::close
    );

    connect(
        m_searchResults,
        &QListWidget::itemClicked,
        this,
        [this](QListWidgetItem* result){

            if (!result->data(Qt::UserRole).isValid())
                return;

            int id =
                result->data(Qt::UserRole).toInt();

            QTreeWidgetItemIterator it(m_tree);

            while (*it){
                QTreeWidgetItem* item = *it;

                if (item->data(0, Qt::UserRole).toInt() == id){

                    m_tree->setCurrentItem(item);
                    m_tree->scrollToItem(item);

                    return;
                }

                ++it;
            }
        }
    );
        connect(
        m_sortField,
        &QComboBox::currentIndexChanged,
        this,
        [this](int){
            onSearch();
        }
    );

    connect(
        m_sortOrder,
        &QComboBox::currentIndexChanged,
        this,
        [this](int){
            onSearch();
        }
    );

    connect(
        m_dateFilter,
        &QCheckBox::toggled,
        this,
        [this](bool enabled){
            m_dateFrom->setEnabled(enabled);
            m_dateTo->setEnabled(enabled);

            onSearch();
        }
    );

    connect(
        m_dateFrom,
        &QDateEdit::dateChanged,
        this,
        [this](const QDate& date){
            if (date > m_dateTo->date()){
                QSignalBlocker blocker(m_dateTo);
                m_dateTo->setDate(date);
            }

            onSearch();
        }
    );

    connect(
        m_dateTo,
        &QDateEdit::dateChanged,
        this,
        [this](const QDate& date){
            if (date < m_dateFrom->date()){
                QSignalBlocker blocker(m_dateFrom);
                m_dateFrom->setDate(date);
            }

            onSearch();
        }
    );

    connect(
        m_tree->header(),
        &QHeaderView::sortIndicatorChanged,
        this,
        [this](int column, Qt::SortOrder order){
            int orderIndex =
                order == Qt::AscendingOrder ? 0 : 1;

            if (m_sortField->currentIndex() == column &&
                m_sortOrder->currentIndex() == orderIndex)
            {
                return;
            }

            QSignalBlocker fieldBlocker(m_sortField);
            QSignalBlocker orderBlocker(m_sortOrder);

            m_sortField->setCurrentIndex(column);
            m_sortOrder->setCurrentIndex(orderIndex);

            onSearch();
        }
    );

    loadTree();
}


void MainWindow::loadTree(){
    m_tree->setSortingEnabled(false);
    m_tree->clear();

    const QVector<Node> nodes =
        m_service.loadAll();

    QHash<int, QTreeWidgetItem*> items;

    for (const Node& n : nodes){
        auto* item = new SortableTreeItem(
            QStringList{
                n.title,
                nodeTypeRussian(n.type),
                n.createdAt.toString("dd.MM.yyyy HH:mm:ss"),
                n.updatedAt.toString("dd.MM.yyyy HH:mm:ss")
            }
        );

        item->setData(
            0, Qt::UserRole, n.id
        );

        item->setData(
            1, Qt::UserRole,
            static_cast<int>(n.type)
        );

        item->setData(
            0, Qt::UserRole + 1,
            n.sourceFilename
        );

        item->setData(
            2, Qt::UserRole, n.createdAt
        );

        item->setData(
            3, Qt::UserRole, n.updatedAt
        );

        items.insert(n.id, item);
    }

    for (const Node& n : nodes){
        if (!n.parentId){
            m_tree->addTopLevelItem(items[n.id]);
        }
        else {
            items[*n.parentId]->addChild(items[n.id]);
        }
    }

    m_tree->setSortingEnabled(true);
    m_tree->expandAll();

    onSearch();
}

void MainWindow::onSelectionChanged(){
    const auto selected =
        m_tree->selectedItems();

    if (selected.isEmpty()){
        m_view->clear();
        return;
    }

    QTreeWidgetItem* item = selected.first();

    const int id =
        item->data(0, Qt::UserRole).toInt();

    const auto type = static_cast<NodeType>(
        item->data(1, Qt::UserRole).toInt()
    );

    QString text = item->text(0) + "\n\n";

    text += "Тип: " +
        nodeTypeRussian(type) + "\n";

    text += "Путь: " +
        nodePath(item) + "\n";

    text += "Дата создания: " +
        item->text(2) + "\n";

    text += "Дата изменения: " +
        item->text(3) + "\n";

    try {
        if (type == NodeType::Article){
            QString filename = item->data(
                0, Qt::UserRole + 1
            ).toString();

            if (!filename.isEmpty()){
                text += "Исходный файл: " +
                    filename + "\n";
            }

            text += "\n";
            text += m_service.articleText(id);
        }

        m_view->setPlainText(text);
    }
    catch (const std::exception& e){
        m_view->clear();

        QMessageBox::warning(
            this,
            "Ошибка",
            QString::fromUtf8(e.what())
        );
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

    if (node.type == NodeType::Article){
        if (!inputArticleContent(node, content))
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

            if (node.type == NodeType::Article){
                content = m_service.articleText(id);

                if (!inputArticleContent(node, content))
                    return;
            }

            auto answer = QMessageBox::question(
                this,
                "Подтверждение изменений",
                "Сохранить изменения узла «" +
                    node.title + "»?",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::No
            );

            if (answer != QMessageBox::Yes)
                return;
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

    if (id == 0){
        QMessageBox::warning(
            this,
            "Ошибка",
            "Выберите узел"
        );

        return;
    }

    auto* item = m_tree->currentItem();

    if (!item)
        return;

    int descendants = countDescendants(item);

    QString message =
        "Удалить узел «" +
        item->text(0) + "»?\n\n";

    message +=
        "Вложенных узлов: " +
        QString::number(descendants) + "\n";

    message +=
        "Всего будет удалено узлов: " +
        QString::number(descendants + 1) +
        "\n\n";

    message +=
        "Это действие нельзя отменить.";

    auto answer = QMessageBox::question(
        this,
        "Подтверждение удаления",
        message,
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
    catch (const std::exception& e){
        QMessageBox::warning(
            this,
            "Ошибка",
            QString::fromUtf8(e.what())
        );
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

        bool byContent =
            m_searchMode->currentIndex() == 1;

        int sortColumn =
            m_sortField->currentIndex();

        bool ascending =
            m_sortOrder->currentIndex() == 0;

        bool filterByDate =
            m_dateFilter->isChecked();

        QDate from = m_dateFrom->date();
        QDate to = m_dateTo->date();

        bool showResults =
            !text.isEmpty() ||
            filter != 0 ||
            filterByDate ||
            sortColumn != 0 ||
            !ascending;

        QSet<int> matchedIds;
        QSet<int> visibleIds;

        QVector<QTreeWidgetItem*> results;

        m_searchResults->clear();
        m_searchResults->setVisible(showResults);

        if (!text.isEmpty()){
            QVector<int> found =
                m_service.searchNodes(text, byContent);

            for (int id : found)
                matchedIds.insert(id);
        }

        m_tree->sortItems(
            sortColumn,
            ascending
                ? Qt::AscendingOrder
                : Qt::DescendingOrder
        );

        QTreeWidgetItemIterator it(m_tree);

        while (*it){
            QTreeWidgetItem* item = *it;

            int id =
                item->data(0, Qt::UserRole).toInt();

            int type =
                item->data(1, Qt::UserRole).toInt();

            QDate updated = item->data(
                3, Qt::UserRole
            ).toDateTime().date();

            bool matchesSearch =
                text.isEmpty() ||
                matchedIds.contains(id);

            bool matchesType =
                filter == 0 ||
                type == filter - 1;

            bool matchesDate =
                !filterByDate ||
                (updated.isValid() &&
                 updated >= from &&
                 updated <= to);

            if (matchesSearch &&
                matchesType &&
                matchesDate)
            {
                results.push_back(item);

                visibleIds.insert(id);

                QTreeWidgetItem* parent =
                    item->parent();

                while (parent){
                    visibleIds.insert(
                        parent->data(
                            0, Qt::UserRole
                        ).toInt()
                    );

                    parent = parent->parent();
                }
            }

            ++it;
        }

        QTreeWidgetItemIterator current(m_tree);

        while (*current){
            QTreeWidgetItem* item = *current;

            int id =
                item->data(0, Qt::UserRole).toInt();

            item->setHidden(
                !visibleIds.contains(id)
            );

            ++current;
        }

        std::sort(
            results.begin(),
            results.end(),
            [sortColumn, ascending](
                QTreeWidgetItem* a,
                QTreeWidgetItem* b
            ){
                int comparison = 0;

                if (sortColumn == 0){
                    comparison =
                        QString::localeAwareCompare(
                            a->text(0),
                            b->text(0)
                        );
                }
                else if (sortColumn == 1){
                    int first = a->data(
                        1, Qt::UserRole
                    ).toInt();

                    int second = b->data(
                        1, Qt::UserRole
                    ).toInt();

                    comparison =
                        (first > second) -
                        (first < second);
                }
                else {
                    QDateTime first = a->data(
                        sortColumn, Qt::UserRole
                    ).toDateTime();

                    QDateTime second = b->data(
                        sortColumn, Qt::UserRole
                    ).toDateTime();

                    comparison =
                        (first > second) -
                        (first < second);
                }

                if (comparison == 0){
                    int firstId = a->data(
                        0, Qt::UserRole
                    ).toInt();

                    int secondId = b->data(
                        0, Qt::UserRole
                    ).toInt();

                    comparison =
                        (firstId > secondId) -
                        (firstId < secondId);
                }

                return ascending
                    ? comparison < 0
                    : comparison > 0;
            }
        );

        if (showResults){
            for (QTreeWidgetItem* item : results){
                QString label = nodePath(item);

                if (sortColumn == 2 ||
                    sortColumn == 3)
                {
                    label += " | " +
                        item->text(sortColumn);
                }

                auto* result =
                    new QListWidgetItem(label);

                result->setData(
                    Qt::UserRole,
                    item->data(0, Qt::UserRole)
                );

                m_searchResults->addItem(result);
            }

            if (results.isEmpty()){
                auto* emptyItem =
                    new QListWidgetItem(
                        "Совпадений нет"
                    );

                emptyItem->setFlags(Qt::NoItemFlags);

                m_searchResults->addItem(emptyItem);
            }
        }

        m_tree->clearSelection();
        m_view->clear();
        m_tree->expandAll();

        if (m_tree->topLevelItemCount() == 0){
            m_view->setPlainText(
                "В базе знаний нет материалов"
            );

            statusBar()->showMessage(
                "В базе знаний нет материалов"
            );
        }
        else if (results.isEmpty()){
            statusBar()->showMessage(
                "Совпадений нет"
            );
        }
        else {
            statusBar()->showMessage(
                "Найдено узлов: " +
                QString::number(results.size())
            );
        }
    }
    catch (const std::exception& e){
        QMessageBox::warning(
            this,
            "Ошибка",
            QString::fromUtf8(e.what())
        );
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

void MainWindow::onSummary(){
    try {
        KnowledgeSummary summary =
            m_service.getSummary();

        QDialog dialog(this);

        dialog.setWindowTitle(
            "Сводка по базе знаний"
        );

        dialog.resize(800, 400);

        auto* layout = new QVBoxLayout(&dialog);

        auto* table = new QTableWidget(&dialog);

        table->setColumnCount(5);

        table->setHorizontalHeaderLabels({
            "Раздел",
            "Подразделы",
            "Статьи",
            "Символы",
            "Глубина"
        });

        table->setRowCount(
            summary.sections.size()
        );

        for (int i = 0;
             i < summary.sections.size();
             ++i)
        {
            const SectionSummary& s =
                summary.sections[i];

            table->setItem(i, 0,
                new QTableWidgetItem(s.title));

            table->setItem(i, 1,
                new QTableWidgetItem(
                    QString::number(s.subsectionCount)));

            table->setItem(i, 2,
                new QTableWidgetItem(
                    QString::number(s.articleCount)));

            table->setItem(i, 3,
                new QTableWidgetItem(
                    QString::number(s.textLength)));

            table->setItem(i, 4,
                new QTableWidgetItem(
                    QString::number(s.maxDepth)));
        }

        table->setEditTriggers(
            QAbstractItemView::NoEditTriggers
        );

        table->horizontalHeader()
            ->setSectionResizeMode(QHeaderView::Stretch);

        layout->addWidget(table);

        auto* totalLabel = new QLabel(
            "Всего узлов: " +
            QString::number(summary.totalNodes) +
            "\nМаксимальная глубина: " +
            QString::number(summary.maxDepth),
            &dialog
        );

        layout->addWidget(totalLabel);

        auto* closeButton =
            new QPushButton("Закрыть", &dialog);

        layout->addWidget(closeButton);

        connect(
            closeButton,
            &QPushButton::clicked,
            &dialog,
            &QDialog::accept
        );

        dialog.exec();
    }
    catch (const std::exception& e){
        QMessageBox::warning(
            this,
            "Ошибка",
            QString::fromUtf8(e.what())
        );
    }
}

bool MainWindow::inputArticleContent(
    Node& node,
    QString& content)
{
    bool ok;

    QStringList methods = {
        "Ввести текст вручную",
        "Загрузить из TXT-файла"
    };

    QString method = QInputDialog::getItem(
        this,
        "Содержимое статьи",
        "Способ заполнения:",
        methods,
        0,
        false,
        &ok
    );

    if (!ok)
        return false;

    if (method == methods[0]){
        QString text = QInputDialog::getMultiLineText(
            this,
            "Текст статьи",
            "Введите текст:",
            content,
            &ok
        );

        if (!ok)
            return false;

        content = text;

        return true;
    }

    QString path = QFileDialog::getOpenFileName(
        this,
        "Выберите текстовый файл",
        QString(),
        "Текстовые файлы (*.txt *.TXT)"
    );

    if (path.isEmpty())
        return false;

    try {
        TextFile file = loadTextFile(path);

        content = file.content;
        node.sourceFilename = file.filename;

        return true;
    }
    catch (const std::exception& e){
        QMessageBox::warning(
            this,
            "Ошибка загрузки файла",
            QString::fromUtf8(e.what())
        );

        return false;
    }
}

void MainWindow::onExportSection(){
    int id = selectedId();

    if (id <= 0){
        QMessageBox::warning(
            this,
            "Экспорт",
            "Выберите раздел для экспорта"
        );

        return;
    }

    auto* item = m_tree->currentItem();

    NodeType type = static_cast<NodeType>(
        item->data(1, Qt::UserRole).toInt()
    );

    if (type != NodeType::Section){
        QMessageBox::warning(
            this,
            "Экспорт",
            "Для экспорта необходимо выбрать раздел"
        );

        return;
    }

    QString path = QFileDialog::getSaveFileName(
        this,
        "Экспорт раздела",
        item->text(0) + ".sectree",
        "Файлы SecTree (*.sectree)"
    );

    if (path.isEmpty())
        return;

    if (!path.endsWith(
            ".sectree", Qt::CaseInsensitive))
    {
        path += ".sectree";
    }

    try {
        int count = m_export.exportSection(id, path);

        QMessageBox::information(
            this,
            "Экспорт",
            "Раздел успешно экспортирован.\n\n"
            "Экспортировано узлов: " +
                QString::number(count)
        );
    }
    catch (const std::exception& e){
        QMessageBox::warning(
            this,
            "Ошибка экспорта",
            QString::fromUtf8(e.what())
        );
    }
}

void MainWindow::onOpenExport(){
    QString path = QFileDialog::getOpenFileName(
        this,
        "Открытие файла SecTree",
        QString(),
        "Файлы SecTree (*.sectree)"
    );

    if (path.isEmpty())
        return;

    try {
        QJsonObject data =
            m_export.openExport(path);

        QJsonArray nodes =
            data["nodes"].toArray();

        QDialog dialog(this);

        dialog.setWindowTitle(
            "SecTree — просмотр экспортированного раздела"
        );

        dialog.resize(900, 550);

        auto* layout = new QVBoxLayout(&dialog);

        auto* label = new QLabel(
            "Контрольная сумма совпадает. "
            "Режим просмотра.",
            &dialog
        );

        layout->addWidget(label);

        auto* splitter = new QSplitter(&dialog);

        auto* tree = new QTreeWidget(splitter);
        auto* view = new QTextBrowser(splitter);

        tree->setHeaderLabels({
            "Название",
            "Тип"
        });

        tree->setColumnWidth(0, 240);

        view->setPlaceholderText(
            "Выберите статью"
        );

        splitter->addWidget(tree);
        splitter->addWidget(view);

        splitter->setSizes({400, 500});

        layout->addWidget(splitter);

        QHash<int, QTreeWidgetItem*> items;

        for (const QJsonValue& value : nodes){
            QJsonObject node = value.toObject();

            int id = node["id"].toInt();

            auto* item = new QTreeWidgetItem();

            item->setText(
                0,
                node["title"].toString()
            );

            NodeType type = nodeTypeFromDb(
                node["type"].toString()
            );

            item->setText(
                1,
                nodeTypeRussian(type)
            );

            item->setData(
                0,
                Qt::UserRole,
                node["content"].toString()
            );

            item->setData(
                1,
                Qt::UserRole,
                static_cast<int>(type)
            );

            item->setData(
                0,
                Qt::UserRole + 1,
                node["source_filename"].toString()
            );

            items.insert(id, item);
        }

        for (const QJsonValue& value : nodes){
            QJsonObject node = value.toObject();

            int id = node["id"].toInt();

            QTreeWidgetItem* item =
                items.value(id);

            if (node["parent_id"].isNull()){
                tree->addTopLevelItem(item);
            }
            else {
                int parentId =
                    node["parent_id"].toInt();

                if (items.contains(parentId)){
                    items[parentId]->addChild(item);
                }
                else {
                    tree->addTopLevelItem(item);
                }
            }
        }

        connect(
            tree,
            &QTreeWidget::itemSelectionChanged,
            &dialog,
            [tree, view](){
                auto* item = tree->currentItem();

                if (!item){
                    view->clear();
                    return;
                }

                NodeType type =
                    static_cast<NodeType>(
                        item->data(
                            1, Qt::UserRole
                        ).toInt()
                    );

                if (type != NodeType::Article){
                    view->clear();
                    return;
                }

                QString text =
                    item->text(0) + "\n\n";

                QString filename =
                    item->data(
                        0, Qt::UserRole + 1
                    ).toString();

                if (!filename.isEmpty()){
                    text += "Исходный файл: " +
                            filename + "\n\n";
                }

                text += item->data(
                    0, Qt::UserRole
                ).toString();

                view->setPlainText(text);
            }
        );

        tree->expandAll();

        auto* closeButton =
            new QPushButton("Закрыть", &dialog);

        layout->addWidget(closeButton);

        connect(
            closeButton,
            &QPushButton::clicked,
            &dialog,
            &QDialog::accept
        );

        dialog.exec();
    }
    catch (const std::exception& e){
        QMessageBox::warning(
            this,
            "Ошибка открытия файла",
            QString::fromUtf8(e.what())
        );
    }
}

void MainWindow::onCheckIntegrity(){
    try {
        IntegrityResult nodes =
            m_service.checkIntegrity();

        QVector<qint64> damagedEntries =
            m_audit.checkIntegrity(m_role);

        bool valid =
            nodes.isValid() &&
            damagedEntries.isEmpty();

        m_audit.log(
            m_login,
            "INTEGRITY_CHECK",
            valid ? "SUCCESS" : "DAMAGED"
        );

        QString message =
            "Проверено узлов: " +
            QString::number(nodes.checkedNodes) +
            "\nПовреждено узлов: " +
            QString::number(nodes.damagedNodes.size()) +
            "\nПовреждено записей журнала: " +
            QString::number(damagedEntries.size()) +
            "\n\n";

        if (valid){
            message +=
                "Целостность базы знаний подтверждена.\n"
                "Цепочка хешей журнала не нарушена.";

            QMessageBox::information(
                this,
                "Проверка целостности",
                message
            );

            return;
        }

        for (const DamagedNode& node :
             nodes.damagedNodes)
        {
            message +=
                "ID узла: " +
                QString::number(node.id) +
                "\nНазвание: " +
                node.title +
                "\nПричина: " +
                node.reason +
                "\n\n";
        }

        for (qint64 id : damagedEntries){
            message +=
                "Повреждена запись журнала №" +
                QString::number(id) +
                "\n";
        }

        QMessageBox box(this);

        box.setIcon(QMessageBox::Warning);
        box.setWindowTitle("Нарушение целостности");
        box.setText("Обнаружены нарушения целостности");
        box.setDetailedText(message);
        box.setStandardButtons(QMessageBox::Ok);

        box.exec();
    }
    catch (const std::exception& e){
        QMessageBox::warning(
            this,
            "Ошибка проверки",
            QString::fromUtf8(e.what())
        );
    }
}

void MainWindow::onShowAudit(){
    try {
        QVector<AuditEntry> entries =
            m_audit.loadAll(m_role);

        QDialog dialog(this);

        dialog.setWindowTitle("SecTree — журнал аудита");
        dialog.resize(1000, 550);

        auto* layout = new QVBoxLayout(&dialog);

        auto* label = new QLabel(
            "Всего записей: " +
            QString::number(entries.size()),
            &dialog
        );

        layout->addWidget(label);

        auto* table = new QTableWidget(&dialog);

        table->setColumnCount(6);
        table->setRowCount(entries.size());

        table->setHorizontalHeaderLabels({
            "ID",
            "Дата и время",
            "Пользователь",
            "Действие",
            "ID узла",
            "Результат"
        });

        table->setEditTriggers(
            QAbstractItemView::NoEditTriggers
        );

        table->setSelectionBehavior(
            QAbstractItemView::SelectRows
        );

        table->setAlternatingRowColors(true);
        table->verticalHeader()->setVisible(false);

        for (int i = 0; i < entries.size(); ++i){
            const AuditEntry& entry = entries[i];

            table->setItem(i, 0,
                new QTableWidgetItem(
                    QString::number(entry.id)
                ));

            table->setItem(i, 1,
                new QTableWidgetItem(
                    entry.eventTime.toLocalTime().toString(
                        "dd.MM.yyyy HH:mm:ss"
                    )
                ));

            table->setItem(i, 2,
                new QTableWidgetItem(entry.actor));

            table->setItem(i, 3,
                new QTableWidgetItem(entry.action));

            table->setItem(i, 4,
                new QTableWidgetItem(
                    entry.nodeId.has_value()
                        ? QString::number(entry.nodeId.value())
                        : "—"
                ));

            table->setItem(i, 5,
                new QTableWidgetItem(entry.result));
        }

        table->horizontalHeader()->setSectionResizeMode(
            QHeaderView::ResizeToContents
        );

        table->horizontalHeader()->setStretchLastSection(true);

        layout->addWidget(table);

        auto* closeButton =
            new QPushButton("Закрыть", &dialog);

        layout->addWidget(closeButton);

        connect(
            closeButton,
            &QPushButton::clicked,
            &dialog,
            &QDialog::accept
        );

        dialog.exec();
    }
    catch (const std::exception& e){
        QMessageBox::warning(
            this,
            "Ошибка журнала аудита",
            QString::fromUtf8(e.what())
        );
    }
}

QString MainWindow::nodePath(QTreeWidgetItem* item) const
{
    QStringList parts;

    while (item){
        parts.prepend(item->text(0));

        item = item->parent();
    }

    return parts.join(" / ");
}

int MainWindow::countDescendants(
    QTreeWidgetItem* item) const
{
    int count = 0;

    for (int i = 0; i < item->childCount(); ++i){
        ++count;

        count += countDescendants(
            item->child(i)
        );
    }

    return count;
}