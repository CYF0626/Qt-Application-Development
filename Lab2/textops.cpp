#include "textops.h"
#include <QTextDocument>
bool TextOps::read(const QString &, QString &, Format &, QString &) { return false; }
bool TextOps::write(const QString &, const QString &, Format, QString &) { return false; }
QTextCursor TextOps::next(QTextDocument *, const QString &, int, bool, bool &) { return {}; }
int TextOps::replaceAll(QTextDocument *, const QString &, const QString &, bool) { return 0; }
