#pragma once

#include <QMainWindow>
#include "services/node_service.h"
#include "services/auth_service.h"
#include "model/user_role.h"
#include "services/export_service.h"
#include "services/audit_service.h"
#include <QListWidget>

class QTreeWidget;
class QTextBrowser;
class QLineEdit;
class QComboBox;
class QTreeWidgetItem;
class QDateEdit;
class QDate;
class QCheckBox;

class MainWindow : public QMainWindow{
    Q_OBJECT

public:
    explicit MainWindow(UserRole role, const QString& login, QWidget* parent = nullptr);

private slots:
    void onSelectionChanged();
    void onAddNode();
    void onEditNode();
    void onDeleteNode();
    void onMoveNode();
    void onSearch();
    void onChangePassword();
    void onSummary();
    void onExportSection();
    void onOpenExport();
    void onCheckIntegrity();
    void onShowAudit();

private:
    void setupToolbar();
    void onResultClicked(QListWidgetItem* result);
    void onDateFilterChanged(bool enabled);
    void onDateFromChanged(const QDate& date);
    void onDateToChanged(const QDate& date);
    void onSortChanged(int column, Qt::SortOrder order);
    void loadTree();
    int selectedId() const;

    UserRole m_role;
    QString m_login;

    NodeService m_service;
    AuthService m_auth;
    AuditService m_audit;

    QTreeWidget* m_tree;
    QTextBrowser* m_view;
    QLineEdit* m_search;
    QComboBox* m_filter;
    QComboBox* m_searchMode;
    QListWidget* m_searchResults;
    QComboBox* m_sortField;
    QComboBox* m_sortOrder;

    QCheckBox* m_dateFilter;
    QDateEdit* m_dateFrom;
    QDateEdit* m_dateTo;
    ExportService m_export;
    QString nodePath(QTreeWidgetItem* item) const;
    bool inputArticleContent(Node& node, QString& content);
    int countDescendants(QTreeWidgetItem* item) const;
};
