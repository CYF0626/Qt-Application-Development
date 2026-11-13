#include <QtTest>
#include <QTemporaryDir>
#include <QFile>
#include <QTextDocument>
#include "textops.h"
class EditorTests : public QObject {
 Q_OBJECT
private slots:
 void missingKeepsDocument() {
  QString text = "keep", error; TextOps::Format format;
  QTemporaryDir dir;
  QVERIFY(!TextOps::read(dir.filePath("missing.txt"), text, format, error));
  QCOMPARE(text, QString("keep")); QVERIFY(!error.isEmpty());
 }
 void invalidUtf8KeepsDocument() {
  QTemporaryDir dir; QFile file(dir.filePath("invalid.txt")); QVERIFY(file.open(QIODevice::WriteOnly));
  file.write(QByteArray::fromHex("fffe")); file.close();
  QString text = "keep", error; TextOps::Format format;
  QVERIFY(!TextOps::read(file.fileName(), text, format, error)); QCOMPARE(text, QString("keep"));
 }
 void roundTrip() {
  QTemporaryDir dir; QString text, error; TextOps::Format format;
  format.bom = true; format.crlf = true;
  const QString sample = QString::fromUtf8("\xe4\xb8\xad\xe6\x96\x87\nsecond\n");
  auto path = dir.filePath("sample.txt");
  QVERIFY(TextOps::write(path, sample, format, error));
  QFile file(path); QVERIFY(file.open(QIODevice::ReadOnly)); QVERIFY(file.readAll().startsWith(QByteArray::fromHex("efbbbf")));
  format = {}; QVERIFY(TextOps::read(path, text, format, error));
  QCOMPARE(text, sample); QVERIFY(format.bom); QVERIFY(format.crlf);
  QVERIFY(!TextOps::write(dir.path(), sample, format, error));
 }
 void searchWrap() {
  QTextDocument doc("alpha beta alpha"); bool wrapped = false;
  QCOMPARE(TextOps::next(&doc, "alpha", 5, false, wrapped).selectionStart(), 11); QVERIFY(!wrapped);
  QCOMPARE(TextOps::next(&doc, "alpha", 16, false, wrapped).selectionStart(), 0); QVERIFY(wrapped);
  QVERIFY(TextOps::next(&doc, "absent", 0, false, wrapped).isNull());
  QVERIFY(TextOps::next(&doc, "", 0, false, wrapped).isNull());
 }
 void selfContainingReplacement() {
  QTextDocument doc("a a"); doc.setUndoRedoEnabled(true);
  QCOMPARE(TextOps::replaceAll(&doc, "a", "aa", true), 2);
  QCOMPARE(doc.toPlainText(), QString("aa aa"));
  doc.undo(); QCOMPARE(doc.toPlainText(), QString("a a"));
  doc.redo(); QCOMPARE(doc.toPlainText(), QString("aa aa"));
  QCOMPARE(TextOps::replaceAll(&doc, "", "x", false), 0);
 }
};
QTEST_MAIN(EditorTests)
#include "tests.moc"
