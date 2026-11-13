#pragma once
#include <QString>
#include <QTextCursor>
namespace TextOps {
struct Format { bool bom = false; bool crlf = false; };
bool read(const QString &path, QString &text, Format &format, QString &error);
bool write(const QString &path, const QString &text, Format format, QString &error);
QTextCursor next(QTextDocument *doc, const QString &term, int from, bool exact, bool &wrapped);
int replaceAll(QTextDocument *doc, const QString &term, const QString &replacement, bool exact);
}
