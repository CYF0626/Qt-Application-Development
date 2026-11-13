#include "textops.h"
#include <QFile>
#include <QSaveFile>
#include <QTextCodec>
#include <QTextDocument>
namespace TextOps {
bool read(const QString &path, QString &text, Format &format, QString &error) {
 QFile file(path);
 if (!file.open(QIODevice::ReadOnly)) { error = file.errorString(); return false; }
 QByteArray bytes = file.readAll();
 if (file.error() != QFileDevice::NoError) { error = file.errorString(); return false; }
 Format detected;
 const auto bom = QByteArray::fromHex("efbbbf");
 detected.bom = bytes.startsWith(bom);
 if (detected.bom) bytes.remove(0, bom.size());
 if (bytes.contains('\0')) { error = QStringLiteral("文件包含 NUL，无法作为 UTF-8 纯文本打开。"); return false; }
 QTextCodec::ConverterState state(QTextCodec::ConvertInvalidToNull);
 QString decoded = QTextCodec::codecForName("UTF-8")->toUnicode(bytes.constData(), bytes.size(), &state);
 if (state.invalidChars || state.remainingChars) {
  error = QStringLiteral("文件不是有效的 UTF-8 文本。"); return false;
 }
 const int crlf = decoded.count("\r\n");
 detected.crlf = crlf > 0 && crlf * 2 >= decoded.count('\n');
 decoded.replace("\r\n", "\n").replace('\r','\n');
 text = decoded; format = detected; error.clear(); return true;
}
bool write(const QString &path, const QString &text, Format format, QString &error) {
 QSaveFile file(path);
 if (!file.open(QIODevice::WriteOnly)) { error = file.errorString(); return false; }
 QString normalized = text;
 if (format.crlf) normalized.replace("\n", "\r\n");
 QByteArray bytes = normalized.toUtf8();
 if (format.bom) bytes.prepend(QByteArray::fromHex("efbbbf"));
 if (file.write(bytes) != bytes.size() || !file.commit()) { error = file.errorString(); return false; }
 error.clear(); return true;
}
QTextCursor next(QTextDocument *doc, const QString &term, int from, bool exact, bool &wrapped) {
 wrapped = false;
 if (term.isEmpty()) return {};
 const auto flags = exact ? QTextDocument::FindFlags(QTextDocument::FindCaseSensitively) : QTextDocument::FindFlags();
 auto match = doc->find(term, from, flags);
 if (!match.isNull() || from == 0) return match;
 match = doc->find(term, 0, flags); wrapped = !match.isNull(); return match;
}
int replaceAll(QTextDocument *doc, const QString &term, const QString &replacement, bool exact) {
 if (term.isEmpty()) return 0;
 const auto flags = exact ? QTextDocument::FindFlags(QTextDocument::FindCaseSensitively) : QTextDocument::FindFlags();
 QList<QPair<int,int>> ranges;
 for (auto match = doc->find(term, 0, flags); !match.isNull(); match = doc->find(term, match.selectionEnd(), flags))
  ranges.append(qMakePair(match.selectionStart(), match.selectionEnd()));
 QTextCursor edit(doc);
 // Reverse order keeps original match offsets valid and skips newly inserted text.
 edit.beginEditBlock();
 for (auto it = ranges.crbegin(); it != ranges.crend(); ++it) {
  edit.setPosition(it->first); edit.setPosition(it->second, QTextCursor::KeepAnchor); edit.insertText(replacement);
 }
 edit.endEditBlock();
 return ranges.size();
}
}
