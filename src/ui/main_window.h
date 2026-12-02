#pragma once

#include <QMainWindow>
#include "services/node_service.h"

class QTreeWidget;
class QTextBrowser;
class QLineEdit;
class QComboBox;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onSelectionChanged();
    void onAddNode();
    void onEditNode();
    void onDeleteNode();
    void onMoveNode();
    void onSearch();

private:
    void loadTree();
    int selectedId() const;

    NodeService m_service;
    QTreeWidget *m_tree;
    QTextBrowser *m_view;
    QLineEdit *m_search;
    QComboBox *m_filter;
};