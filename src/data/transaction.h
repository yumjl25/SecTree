#pragma once

#include <QSqlDatabase>
#include <QSqlError>
#include <stdexcept>

class Transaction {
public:
    Transaction()
        : db(QSqlDatabase::database())
    {
        if (!db.transaction()){
            throw std::runtime_error(
                db.lastError().text().toStdString()
            );
        }
    }

    ~Transaction(){
        if (!committed){
            db.rollback();
        }
    }

    void commit(){
        if (!db.commit()){
            throw std::runtime_error(
                db.lastError().text().toStdString()
            );
        }

        committed = true;
    }

    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

private:
    QSqlDatabase db;
    bool committed = false;
};