#pragma once
#include <QMainWindow>
#include "data/node_repository.h"

class QTreeWidget;
class QTextBrowser;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onSelectionChanged();

private:
    void loadTree();

    NodeRepository m_repo;
    QTreeWidget *m_tree;
    QTextBrowser *m_view;
};