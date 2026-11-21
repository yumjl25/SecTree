#include <QApplication>
#include <QHash>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTreeWidget>
#include <QVariant>
#include <QVector>

// Читаем параметр подключения из переменной окружения
static QString env(const char *name, const QString &def = QString())
{
    return qEnvironmentVariableIsSet(name) ? qEnvironmentVariable(name) : def;
}

// Тип узла в базе английский, на экране показываем по-русски
static QString typeName(const QString &type)
{
    if (type == "section")    return "Раздел";
    if (type == "subsection") return "Подраздел";
    if (type == "article")    return "Статья";
    return type;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL");
    db.setHostName(env("DB_HOST", "localhost"));
    db.setPort(env("DB_PORT", "5432").toInt());
    db.setDatabaseName(env("POSTGRES_DB"));
    db.setUserName(env("POSTGRES_USER"));
    db.setPassword(env("POSTGRES_PASSWORD"));

    if (!db.open()) {
        QMessageBox::critical(nullptr, "Ошибка подключения к базе данных",
                              db.lastError().text());
        return 1;
    }

    QTreeWidget tree;
    tree.setWindowTitle("SecTree");
    tree.setHeaderLabels({"Название", "Тип"});
    tree.setColumnWidth(0, 300);

    // Проход 1: создаём элементы для всех узлов и запоминаем их по id
    QSqlQuery query("SELECT id, parent_id, node_type, title FROM nodes ORDER BY id");
    QHash<int, QTreeWidgetItem *> items;
    struct Row { int id; QVariant parentId; };
    QVector<Row> rows;

    while (query.next()) {
        int id = query.value(0).toInt();
        auto *item = new QTreeWidgetItem(
            QStringList{query.value(3).toString(), typeName(query.value(2).toString())});
        item->setData(0, Qt::UserRole, id);
        items.insert(id, item);
        rows.push_back({id, query.value(1)});
    }

    // Проход 2: связываем узлы с родителями
    for (const Row &r : rows) {
        if (r.parentId.isNull())
            tree.addTopLevelItem(items[r.id]);
        else
            items[r.parentId.toInt()]->addChild(items[r.id]);
    }

    tree.expandAll();
    tree.resize(520, 420);
    tree.show();
    return app.exec();
}