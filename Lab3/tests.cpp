#include <QtTest>
#include <QTemporaryDir>
#include <QSqlQuery>
#include "database.h"
class Tests:public QObject {
 Q_OBJECT
 QVariantMap patient() const {
 return {{"ID_CARD","110101199001010011"},{"NAME",QString::fromUtf8("测试患者")},{"SEX",1},{"DOB","1990-01-01"},{"HEIGHT",170.5},{"WEIGHT",65.0},{"MOBILEPHONE","13800000001"}};
 }
private slots:
 void connectionFailure(){QTemporaryDir t;DatabaseService s;QVERIFY(!s.open(t.filePath("missing/db.sqlite")));QVERIFY(!s.error().isEmpty());}
 void workflow(){
 QTemporaryDir t;DatabaseService s;QVERIFY2(s.open(t.filePath("test.sqlite")),qPrintable(s.error()));
 QVERIFY(!s.savePatient(patient()));QVERIFY(!s.login("admin","' OR 1=1 --"));QVERIFY(s.login("admin","123456"));
 auto v=patient();v["NAME"]="";QVERIFY(!s.savePatient(v));QVERIFY(s.savePatient(patient()));QVERIFY(!s.savePatient(patient()));
 QSqlQuery q(s.connection());QVERIFY(q.exec("SELECT ID FROM Patient"));QVERIFY(q.next());auto id=q.value(0).toString();q.finish();
 v=patient();v["NAME"]="updated";QVERIFY(s.savePatient(v,id));
 QVERIFY(q.exec("SELECT NAME FROM Patient"));QVERIFY(q.next());QCOMPARE(q.value(0).toString(),QString("updated"));q.finish();
 QVERIFY(!s.savePatient(v,"missing"));v["DOB"]="2999-01-01";QVERIFY(!s.savePatient(v,id));
 QVERIFY(s.deletePatient(id));QVERIFY(!s.deletePatient(id));
 QVERIFY(q.exec("SELECT count(*) FROM Patient"));QVERIFY(q.next());QCOMPARE(q.value(0).toInt(),0);
 q.finish();QVERIFY(q.exec("SELECT count(*) FROM History"));QVERIFY(q.next());QCOMPARE(q.value(0).toInt(),3);
 }
};
QTEST_MAIN(Tests)
#include "tests.moc"
