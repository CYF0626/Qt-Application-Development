#include "database.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QFile>
#include <QCryptographicHash>
#include <QUuid>
#include <QDateTime>
#include <QRegularExpression>
namespace {
QString uuid(){return QUuid::createUuid().toString(QUuid::Id128);}
QString digest(const QString &salt,const QString &password){
 return QString::fromLatin1(QCryptographicHash::hash((salt+password).toUtf8(),QCryptographicHash::Sha256).toHex());
}
}
DatabaseService::DatabaseService():connectionName(uuid()){
 db=QSqlDatabase::addDatabase("QSQLITE",connectionName);
}
DatabaseService::~DatabaseService(){db.close();db=QSqlDatabase();QSqlDatabase::removeDatabase(connectionName);}
bool DatabaseService::open(const QString &path){
 db.setDatabaseName(path);
 if(!db.open()){message=QStringLiteral("数据库连接失败：")+db.lastError().text();return false;}
 QFile schema(":/schema.sql");
 if(!schema.open(QIODevice::ReadOnly)){message="schema missing";return false;}
 const QString script=QString::fromUtf8(schema.readAll());
 for(const auto &part:script.split(';')){
  if(part.trimmed().isEmpty())continue;
  QSqlQuery q(db);
  if(!q.exec(part)){message=q.lastError().text();return false;}
 }
 QSqlQuery q(db);q.prepare("SELECT ID FROM User WHERE USERNAME=?");q.addBindValue("admin");
 if(!q.exec()){message=q.lastError().text();return false;}
 const bool exists=q.next();q.finish();
 if(!exists){
  const auto salt=uuid();
  q.prepare("INSERT INTO User VALUES(?,?,?,?,?)");
  q.addBindValue(uuid());q.addBindValue(QStringLiteral("演示管理员"));q.addBindValue("admin");q.addBindValue(salt);q.addBindValue(digest(salt,"123456"));
  if(!q.exec()){message=q.lastError().text();return false;}
 }
 message.clear();return true;
}
bool DatabaseService::login(const QString &username,const QString &password){
 userId.clear();fullName.clear();
 QSqlQuery q(db);q.prepare("SELECT ID,FULLNAME,SALT,PASSWORD_HASH FROM User WHERE USERNAME=?");
 q.addBindValue(username.trimmed());
 if(!q.exec()){message=q.lastError().text();return false;}
 if(!q.next()||digest(q.value(2).toString(),password)!=q.value(3).toString()){
  message=QStringLiteral("用户名或密码错误");return false;
 }
 userId=q.value(0).toString();fullName=q.value(1).toString();message.clear();return true;
}
bool DatabaseService::validate(const QVariantMap &v){
 if(userId.isEmpty()){message=QStringLiteral("请先登录");return false;}
 const auto name=v.value("NAME").toString().trimmed();
 const auto birth=QDate::fromString(v.value("DOB").toString(),Qt::ISODate);
 if(name.isEmpty()||name.size()>50){message=QStringLiteral("姓名不能为空，且不超过50个字符");return false;}
 if(!QRegularExpression("^[0-9]{17}[0-9Xx]$").match(v.value("ID_CARD").toString()).hasMatch()){
  message=QStringLiteral("身份证号须为18位，末位可为X");return false;
 }
 if(!birth.isValid()||birth>QDate::currentDate()||birth<QDate(1900,1,1)){message=QStringLiteral("出生日期须在1900年至今天之间");return false;}
 if(!QRegularExpression("^1[0-9]{10}$").match(v.value("MOBILEPHONE").toString()).hasMatch()){message=QStringLiteral("手机号须为11位数字并以1开头");return false;}
 bool h=false,w=false,sexOk=false;
 const double height=v.value("HEIGHT").toDouble(&h),weight=v.value("WEIGHT").toDouble(&w);
 const int sex=v.value("SEX").toInt(&sexOk);
 if(!h||!w||!sexOk||height<0||height>250||weight<0||weight>350||sex<0||sex>2){message=QStringLiteral("性别或身高体重范围不正确");return false;}
 return true;
}
bool DatabaseService::audit(const QString &event){
 QSqlQuery q(db);q.prepare("INSERT INTO History(USERID,EVENT,TIMESTAMP) VALUES(?,?,?)");
 q.addBindValue(userId);q.addBindValue(event);q.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
 if(!q.exec()){message=q.lastError().text();return false;}return true;
}
bool DatabaseService::savePatient(const QVariantMap &v,const QString &id){
 if(!validate(v))return false;
 if(!db.transaction()){message=db.lastError().text();return false;}
 QSqlQuery q(db);
 QStringList fields={"ID_CARD","NAME","SEX","DOB","HEIGHT","WEIGHT","MOBILEPHONE"};
 if(id.isEmpty())q.prepare("INSERT INTO Patient(ID_CARD,NAME,SEX,DOB,HEIGHT,WEIGHT,MOBILEPHONE,ID,CREATEDTIMESTAMP) VALUES(?,?,?,?,?,?,?,?,?)");
 else q.prepare("UPDATE Patient SET ID_CARD=?,NAME=?,SEX=?,DOB=?,HEIGHT=?,WEIGHT=?,MOBILEPHONE=? WHERE ID=?");
 for(const auto &f:fields){
  auto value=v.value(f);
  if(f=="NAME")value=value.toString().trimmed();
  if(f=="ID_CARD")value=value.toString().toUpper();
  q.addBindValue(value);
 }
 const auto target=id.isEmpty()?uuid():id;
 q.addBindValue(target);
 if(id.isEmpty())q.addBindValue(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
 if(!q.exec()){message=q.lastError().text();db.rollback();return false;}
 if(q.numRowsAffected()!=1){message=QStringLiteral("记录不存在或已被删除，请刷新后重试");db.rollback();return false;}
 if(!audit((id.isEmpty()?"ADD ":"UPDATE ")+target)){db.rollback();return false;}
 if(!db.commit()){message=db.lastError().text();db.rollback();return false;}
 message.clear();return true;
}
bool DatabaseService::deletePatient(const QString &id){
 if(userId.isEmpty()){message=QStringLiteral("请先登录");return false;}
 if(!db.transaction()){message=db.lastError().text();return false;}
 QSqlQuery q(db);q.prepare("DELETE FROM Patient WHERE ID=?");q.addBindValue(id);
 if(!q.exec()||q.numRowsAffected()!=1){message=QStringLiteral("删除失败，记录可能不存在");db.rollback();return false;}
 if(!audit("DELETE "+id)){db.rollback();return false;}
 if(!db.commit()){message=db.lastError().text();db.rollback();return false;}message.clear();return true;
}
