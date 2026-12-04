#pragma once
#include <QSqlDatabase>
#include <QVariantMap>
class DatabaseService {
public:
 DatabaseService();
 ~DatabaseService();
 bool open(const QString &path);
 bool login(const QString &username,const QString &password);
 bool savePatient(const QVariantMap &values,const QString &id={});
 bool deletePatient(const QString &id);
 QString error() const {return message;}
 QSqlDatabase connection() const {return db;}
 QString userName() const {return fullName;}
private:
 bool validate(const QVariantMap &values);
 bool audit(const QString &event);
 QSqlDatabase db;
 QString connectionName,userId,fullName,message;
};
