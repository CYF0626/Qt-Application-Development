#include "codeedit.h"
#include <QPainter>
#include <QTextBlock>
#include <QEvent>
#include <QResizeEvent>
#include <QPaintEvent>
namespace {
class Gutter : public QWidget {
public:
 explicit Gutter(CodeEdit *editor) : QWidget(editor), editor(editor) {}
 void paintEvent(QPaintEvent *event) override { editor->paintNumbers(event); }
private:
 CodeEdit *editor;
};
}
CodeEdit::CodeEdit(QWidget *parent) : QPlainTextEdit(parent), gutter(new Gutter(this)) {
 gutter->setObjectName("lineNumberArea");
 connect(this, &QPlainTextEdit::blockCountChanged, this, &CodeEdit::updateGutter);
 connect(this, &QPlainTextEdit::updateRequest, this, [this](const QRect &rect, int dy) {
  if (dy) gutter->scroll(0, dy);
  else gutter->update(0, rect.y(), gutter->width(), rect.height());
 });
 updateGutter();
}
int CodeEdit::gutterWidth() const {
 return numbers ? 16 + fontMetrics().horizontalAdvance(QString::number(blockCount())) : 0;
}
void CodeEdit::setNumbers(bool show) { numbers = show; updateGutter(); }
void CodeEdit::updateGutter() {
 const QRect r = contentsRect();
 setViewportMargins(gutterWidth(), 0, 0, 0);
 gutter->setGeometry(r.left(), r.top(), gutterWidth(), r.height());
 gutter->setVisible(numbers);
 gutter->update();
}
void CodeEdit::resizeEvent(QResizeEvent *event) { QPlainTextEdit::resizeEvent(event); updateGutter(); }
void CodeEdit::changeEvent(QEvent *event) {
 QPlainTextEdit::changeEvent(event);
 if (event->type() == QEvent::FontChange && gutter) updateGutter();
}
void CodeEdit::paintNumbers(QPaintEvent *event) {
 QPainter p(gutter);
 p.setFont(font());
 p.fillRect(event->rect(), palette().alternateBase());
 p.setPen(palette().text().color());
 for (QTextBlock block = firstVisibleBlock(); block.isValid(); block = block.next()) {
  const auto top = blockBoundingGeometry(block).translated(contentOffset()).top();
  if (top >= event->rect().bottom()) break;
  if (block.isVisible() && top + blockBoundingRect(block).height() >= event->rect().top())
   p.drawText(0, qRound(top), gutter->width()-6, fontMetrics().height(),
              Qt::AlignRight, QString::number(block.blockNumber()+1));
 }
}
