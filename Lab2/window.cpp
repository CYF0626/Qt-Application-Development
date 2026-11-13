#include "window.h"
#include "ui_window.h"
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QColorDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDialog>
#include <QMessageBox>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTextBlock>
#include <QMimeData>
#include <QStyle>
EditorWindow::EditorWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::EditorWindow) {
 ui->setupUi(this);
 auto *editor = ui->editor;
 editor->setFont(QFont(QStringLiteral("Microsoft YaHei"), 12));
 ui->toolbar->setMovable(false);
 ui->toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
 ui->actionNew->setIcon(style()->standardIcon(QStyle::SP_FileIcon));
 ui->actionOpen->setIcon(style()->standardIcon(QStyle::SP_DialogOpenButton));
 ui->actionSave->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
 const auto bind = [this](QAction *a, const std::function<void()> &slot) {
  connect(a, &QAction::triggered, this, slot);
 };
 bind(ui->actionNew, [] {
  auto *window = new EditorWindow;
  window->setAttribute(Qt::WA_DeleteOnClose);
  window->show();
 });
 bind(ui->actionOpen, [this] {
  auto filename = QFileDialog::getOpenFileName(this, tr("打开文本文件"), path, tr("文本文件 (*.txt);;所有文件 (*)"));
  if (filename.isEmpty()) return;
  if (path.isEmpty() && !ui->editor->document()->isModified() && ui->editor->document()->isEmpty()) {
   loadFile(filename); return;
  }
  auto *window = new EditorWindow;
  window->setAttribute(Qt::WA_DeleteOnClose);
  if (window->loadFile(filename)) window->show(); else delete window;
 });
 bind(ui->actionSave, [this] { save(false); });
 bind(ui->actionSaveAs, [this] { save(true); });
 bind(ui->actionClose, [this] { close(); });
 connect(ui->actionUndo, &QAction::triggered, editor, &QPlainTextEdit::undo);
 connect(ui->actionRedo, &QAction::triggered, editor, &QPlainTextEdit::redo);
 connect(ui->actionCut, &QAction::triggered, editor, &QPlainTextEdit::cut);
 connect(ui->actionCopy, &QAction::triggered, editor, &QPlainTextEdit::copy);
 connect(ui->actionPaste, &QAction::triggered, editor, &QPlainTextEdit::paste);
 connect(ui->actionSelectAll, &QAction::triggered, editor, &QPlainTextEdit::selectAll);
 bind(ui->actionFind, [this] { searchDialog(false); });
 bind(ui->actionReplace, [this] { searchDialog(true); });
 bind(ui->actionFont, [this, editor] {
  bool ok; auto font = QFontDialog::getFont(&ok, editor->font(), this);
  if (ok) editor->setFont(font);
 });
 const auto color = [this,editor](QPalette::ColorRole role) {
  auto palette = editor->palette();
  auto chosen = QColorDialog::getColor(palette.color(role), this);
  if (chosen.isValid()) { palette.setColor(role, chosen); editor->setPalette(palette); }
 };
 bind(ui->actionTextColor,[color] { color(QPalette::Text); });
 bind(ui->actionBackground,[color] { color(QPalette::Base); });
 connect(ui->actionWrap, &QAction::toggled, this, [editor](bool on) {
  editor->setLineWrapMode(on ? QPlainTextEdit::WidgetWidth : QPlainTextEdit::NoWrap);
 });
 connect(ui->actionNumbers,&QAction::toggled,editor,&CodeEdit::setNumbers);
 connect(ui->actionToolbar,&QAction::toggled,ui->toolbar,&QToolBar::setVisible);
 connect(ui->actionStatus,&QAction::toggled,ui->statusbar,&QStatusBar::setVisible);
 bind(ui->actionAbout,[this] { QMessageBox::about(this,tr("关于简单文本编辑器"),
  tr("简单文本编辑器\nQt 应用程序开发 · 实验二\n支持多窗口与 UTF-8 纯文本。")); });
 connect(editor,&QPlainTextEdit::selectionChanged,this,&EditorWindow::updateActions);
 connect(editor,&QPlainTextEdit::textChanged,this,[this]{ updateActions(); updateStatus(); });
 connect(editor,&QPlainTextEdit::cursorPositionChanged,this,&EditorWindow::updateStatus);
 connect(editor,&QPlainTextEdit::undoAvailable,ui->actionUndo,&QAction::setEnabled);
 connect(editor,&QPlainTextEdit::redoAvailable,ui->actionRedo,&QAction::setEnabled);
 connect(editor->document(),&QTextDocument::modificationChanged,this,&EditorWindow::updateTitle);
 connect(QApplication::clipboard(),&QClipboard::dataChanged,this,&EditorWindow::updateActions);
 updateActions(); updateStatus(); updateTitle();
}
EditorWindow::~EditorWindow() { delete ui; }
void EditorWindow::updateActions() {
 auto *e = ui->editor;
 const bool selected = e->textCursor().hasSelection();
 ui->actionCopy->setEnabled(selected);
 ui->actionCut->setEnabled(selected && !e->isReadOnly());
 ui->actionPaste->setEnabled(e->canPaste());
 ui->actionSelectAll->setEnabled(!e->document()->isEmpty());
 ui->actionUndo->setEnabled(e->document()->isUndoAvailable());
 ui->actionRedo->setEnabled(e->document()->isRedoAvailable());
}
void EditorWindow::updateTitle() {
 const auto name = path.isEmpty() ? tr("未命名") : QFileInfo(path).fileName();
 setWindowTitle(name + QStringLiteral("[*] — 简单文本编辑器"));
 setWindowModified(ui->editor->document()->isModified());
}
void EditorWindow::updateStatus() {
 auto cursor = ui->editor->textCursor();
 ui->statusbar->showMessage(tr("第 %1 行  第 %2 列     UTF-8%3     %4")
  .arg(cursor.blockNumber()+1).arg(cursor.positionInBlock()+1)
  .arg(format.bom ? QStringLiteral(" BOM") : QString())
  .arg(format.crlf ? QStringLiteral("CRLF") : QStringLiteral("LF")));
}
bool EditorWindow::loadFile(const QString &filename) {
 QString content, error;
 TextOps::Format detected;
 if (!TextOps::read(filename,content,detected,error)) {
  QMessageBox::warning(this,tr("打开失败"), filename + "\n" + error); return false;
 }
 path = filename;
 format = detected;
 ui->editor->setPlainText(content);
 ui->editor->document()->setModified(false);
 updateTitle(); updateStatus(); return true;
}
bool EditorWindow::saveFile(const QString &filename) {
 QString error;
 if (!TextOps::write(filename,ui->editor->toPlainText(),format,error)) {
  QMessageBox::warning(this,tr("保存失败"), filename + "\n" + error); return false;
 }
 path = filename;
 ui->editor->document()->setModified(false);
 updateTitle(); return true;
}
bool EditorWindow::save(bool as) {
 auto filename = path;
 if (as || filename.isEmpty())
  filename = QFileDialog::getSaveFileName(this,tr("保存文本文件"),path,tr("文本文件 (*.txt);;所有文件 (*)"));
 return !filename.isEmpty() && saveFile(filename);
}
bool EditorWindow::confirmClose() {
 if (!ui->editor->document()->isModified()) return true;
 const auto result = QMessageBox::warning(this,tr("未保存的修改"),tr("关闭前要保存当前文档吗？"),
  QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,QMessageBox::Save);
 return result == QMessageBox::Discard || (result == QMessageBox::Save && save(false));
}
void EditorWindow::closeEvent(QCloseEvent *event) {
 if (confirmClose()) event->accept(); else event->ignore();
}
void EditorWindow::searchDialog(bool replace) {
 QDialog dialog(this);
 dialog.setWindowTitle(replace ? tr("查找与替换") : tr("查找"));
 auto *layout = new QVBoxLayout(&dialog);
 auto *form = new QFormLayout;
 layout->addLayout(form);
 auto *term = new QLineEdit(&dialog);
 form->addRow(tr("查找内容"),term);
 auto *replacement = new QLineEdit(&dialog);
 if (replace) form->addRow(tr("替换为"),replacement); else replacement->hide();
 auto *exact = new QCheckBox(tr("区分大小写"),&dialog);
 layout->addWidget(exact);
 auto *message = new QLabel(&dialog);
 message->setMinimumHeight(24); layout->addWidget(message);
 auto *buttons = new QHBoxLayout; layout->addLayout(buttons);
 auto *find = new QPushButton(tr("查找下一个"),&dialog); buttons->addWidget(find);
 auto *e = ui->editor;
 const auto selectNext = [=] {
  if (term->text().isEmpty()) { message->setText(tr("请输入查找内容")); return; }
  bool wrapped;
  auto match = TextOps::next(e->document(),term->text(),e->textCursor().selectionEnd(),exact->isChecked(),wrapped);
  if (match.isNull()) message->setText(tr("未找到匹配内容"));
  else { e->setTextCursor(match); e->ensureCursorVisible(); message->setText(wrapped ? tr("已从文首继续查找") : tr("已找到匹配内容")); }
 };
 connect(find,&QPushButton::clicked,&dialog,selectNext);
 if (replace) {
  auto *one = new QPushButton(tr("替换当前"),&dialog);
  auto *all = new QPushButton(tr("全部替换"),&dialog);
  buttons->addWidget(one); buttons->addWidget(all);
  connect(one,&QPushButton::clicked,&dialog,[=] {
   auto cursor = e->textCursor();
   auto mode = exact->isChecked() ? Qt::CaseSensitive : Qt::CaseInsensitive;
   if (!term->text().isEmpty() && cursor.hasSelection() && cursor.selectedText().compare(term->text(),mode)==0) {
    cursor.insertText(replacement->text()); e->setTextCursor(cursor); message->setText(tr("已替换 1 处"));
   } else selectNext();
  });
  connect(all,&QPushButton::clicked,&dialog,[=] {
   const int count=TextOps::replaceAll(e->document(),term->text(),replacement->text(),exact->isChecked());
   message->setText(term->text().isEmpty() ? tr("请输入查找内容") :
    (count ? tr("已替换 %1 处").arg(count) : tr("未找到匹配内容")));
  });
 }
 auto *close = new QPushButton(tr("关闭"),&dialog); buttons->addWidget(close);
 connect(close,&QPushButton::clicked,&dialog,&QDialog::accept);
 find->setDefault(true);
 if (e->textCursor().hasSelection() && !e->textCursor().selectedText().contains(QChar::ParagraphSeparator))
  term->setText(e->textCursor().selectedText());
 term->selectAll(); dialog.setMinimumWidth(430); dialog.exec();
}
