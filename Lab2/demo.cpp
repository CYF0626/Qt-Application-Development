#include "window.h"
#include "codeedit.h"
#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QFileDialog>
#include <QMessageBox>
#include <QLineEdit>
#include <QPushButton>
#include <QPainter>
#include <QProcess>
#include <QLabel>
#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <QClipboard>
#include <QStatusBar>
#include <QToolBar>
#include <QColorDialog>
#include <QTextStream>
#include <QTemporaryDir>
#include <QTimer>

int main(int argc, char **argv) {
 QApplication app(argc,argv); app.setStyle("Fusion");
 QApplication::setQuitOnLastWindowClosed(false);
 const auto args=app.arguments();
 if (args.size()<3) return 2;
 QDir out(args.at(1)); QTemporaryDir sample;
 if (!sample.isValid()) return 2;
 EditorWindow main; main.move(20,20); main.show();
 auto *editor=main.findChild<QPlainTextEdit*>("editor");
 QProcess ff;
 ff.start(args.at(2),{"-y","-f","rawvideo","-pixel_format","rgb24","-video_size","1024x680","-framerate","10","-i","pipe:0","-an","-c:v","libx264","-preset","veryfast","-pix_fmt","yuv420p","-movflags","+faststart",out.filePath("实验二_连续测试.mp4")});
 if (!ff.waitForStarted()) return 3;
 ff.setProcessChannelMode(QProcess::ForwardedErrorChannel);
 QFile results(out.filePath("GUI测试日志.txt"));
 if (!results.open(QIODevice::WriteOnly | QIODevice::Text)) return 4;
 QTextStream evidence(&results); evidence.setCodec("UTF-8");
 QString caption; bool ok=true;
 auto check=[&](bool pass,const char *name) { evidence << (pass ? "PASS " : "FAIL ") << name << "\n"; evidence.flush(); ok &= pass; };
 auto draw=[&] {
  QImage frame(1024,680,QImage::Format_RGB888); frame.fill(QColor("#e9eef4"));
  QPainter p(&frame);
  p.setPen(QColor("#182334")); p.setFont(QFont("Microsoft YaHei",15));
  p.drawText(QRect(24,8,970,37),Qt::AlignVCenter,caption);
  p.drawPixmap(QRect(24,47,976,614),main.grab());
  if (auto *modal=QApplication::activeModalWidget()) {
   if (modal->isVisible()) {
    auto shot=modal->grab();
    QSize sz=shot.size()/shot.devicePixelRatio(); if (sz.width() > 940 || sz.height() > 570) sz.scale(940,570,Qt::KeepAspectRatio);
    p.fillRect(QRect(24,47,976,614),QColor(22,30,43,50));
    p.drawPixmap(QRect(QPoint((1024-sz.width())/2,(700-sz.height())/2),sz),shot);
   }
  }
  p.end(); return frame;
 };
 QTimer frames;
 QObject::connect(&frames,&QTimer::timeout,&main,[&] {
  if (ff.bytesToWrite()<4000000) {
   auto image=draw(); ff.write(reinterpret_cast<const char*>(image.constBits()),image.sizeInBytes());
  }
 });
 frames.start(100);
 const auto pause=[](int seconds){ QTest::qWait(seconds*1000); };
 const auto act=[&](const char *name){ main.findChild<QAction*>(name)->trigger(); };
 const auto snap=[&](const QString &name){ draw().save(out.filePath("screenshots/"+name+".png")); };
 const auto modal=[&](const std::function<void(QWidget*)> &body){
  QTimer::singleShot(450,&main,[=]{ if(auto *w=QApplication::activeModalWidget()) body(w); });
 };
 const auto enterFile=[&](const QString &path) {
  modal([&,path](QWidget *w){
   if (auto *input=w->findChild<QLineEdit*>("fileNameEdit")) input->setText(path);
   pause(3); QMetaObject::invokeMethod(w,"accept",Qt::DirectConnection);
  });
 };
 QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
 caption=QStringLiteral("实验二 简单文本编辑器 · 自动化实机演示"); pause(6);
 check(editor->document()->isEmpty(),"new blank document");
 act("actionNew"); pause(2);
 EditorWindow *other=nullptr;
 for(QWidget *w: QApplication::topLevelWidgets())
  if(w!=&main && w->isVisible() && (other=dynamic_cast<EditorWindow*>(w))) break;
 check(other!=nullptr,"independent new window");
 if(other) { other->grab().save(out.filePath("screenshots/02-new.png")); other->close(); }
 main.activateWindow();
 caption=QStringLiteral("输入多行中文 · 窗口标题标记未保存"); pause(2);
 editor->insertPlainText(QStringLiteral("实验二 · 简单文本编辑器\nQt 文本编辑\nQt 文件保存与查找\n"));
 check(main.isWindowModified(),"title modified"); snap("01-editor"); pause(6);
 const auto filename=sample.filePath("example.txt");
 caption=QStringLiteral("首次保存 · 为新文档选择文件路径");
 enterFile(filename); act("actionSave");
 check(QFile::exists(filename) && !main.isWindowModified(),"save action"); snap("03-saved"); pause(6);
 caption=QStringLiteral("另存为副本 · 打开原文件创建独立窗口");
 const auto copy=sample.filePath("example-copy.txt");
 enterFile(copy); act("actionSaveAs");
 check(QFile::exists(copy) && main.windowTitle().contains("example-copy.txt"),"save as action");
 enterFile(filename); act("actionOpen"); pause(2);
 other=nullptr;
 for(QWidget *w: QApplication::topLevelWidgets()) if(w!=&main && w->isVisible() && (other=dynamic_cast<EditorWindow*>(w))) break;
 check(other && other->findChild<QPlainTextEdit*>("editor")->toPlainText()==editor->toPlainText(),"open action");
 if(other) { other->close(); }
 pause(5);
 caption=QStringLiteral("撤销与重做 · 同步按钮状态");
 editor->moveCursor(QTextCursor::End); editor->insertPlainText("UNDO");
 act("actionUndo"); check(!editor->toPlainText().endsWith("UNDO"),"undo"); pause(4);
 act("actionRedo"); check(editor->toPlainText().endsWith("UNDO"),"redo"); snap("04-redo"); pause(4);
 caption=QStringLiteral("全部替换 · 两个 Qt 匹配项一次替换");
 editor->moveCursor(QTextCursor::Start);
 modal([&](QWidget *w){
  auto inputs=w->findChildren<QLineEdit*>();
  if(inputs.size()==2) { inputs[0]->setText("Qt"); inputs[1]->setText("Qt Widgets"); }
  for(auto *b:w->findChildren<QPushButton*>()) if(b->text()==QStringLiteral("全部替换")) b->click();
  check(editor->toPlainText().count("Qt Widgets")==2,"replacement containing search term");
  snap("05-replace"); pause(10); static_cast<QDialog*>(w)->accept();
 });
 act("actionReplace");
 caption=QStringLiteral("边界测试 · 查询不存在的文本，显示未找到");
 modal([&](QWidget *w){
  w->findChild<QLineEdit*>()->setText("missing-value");
  for(auto *b:w->findChildren<QPushButton*>()) if(b->text()==QStringLiteral("查找下一个")) b->click();
  bool missing = false;
  for(auto *l:w->findChildren<QLabel*>()) if(l->text()==QStringLiteral("未找到匹配内容")) missing = true;
  check(missing,"not found message");
  snap("06-missing-search"); pause(8); static_cast<QDialog*>(w)->accept();
 }); act("actionFind");
 caption=QStringLiteral("关闭修改过的文档 · 取消后正文保留");
 modal([&](QWidget *w){ snap("07-unsaved"); pause(8); auto *box=qobject_cast<QMessageBox*>(w); box->button(QMessageBox::Cancel)->click(); });
 act("actionClose"); check(main.isVisible() && main.isWindowModified(),"cancel close retains changes");
 caption=QStringLiteral("打开不存在的文件 · 提示错误，保留当前文档");
 const auto before=editor->toPlainText();
 modal([&](QWidget *w){ snap("08-open-error"); pause(7); static_cast<QDialog*>(w)->accept(); });
 check(!main.loadFile(sample.filePath("missing.txt")) && editor->toPlainText()==before,"failed open preserves buffer");
 caption=QStringLiteral("选择文本后启用剪切、复制 · 切换行号和换行");
 act("actionSelectAll"); check(main.findChild<QAction*>("actionCut")->isEnabled(),"selection enables cut and copy");
 snap("09-selection"); pause(4);
 act("actionCopy"); check(QApplication::clipboard()->text() == editor->toPlainText(),"copy selected text");
 act("actionCut"); check(editor->toPlainText().isEmpty(),"cut selected text");
 act("actionPaste"); check(editor->toPlainText() == before,"paste restores text");
 act("actionSave"); check(!main.isWindowModified(),"save existing file");
 main.findChild<QAction*>("actionToolbar")->setChecked(false);
 main.findChild<QAction*>("actionStatus")->setChecked(false);
 check(!main.findChild<QToolBar*>("toolbar")->isVisible() && !main.statusBar()->isVisible(),"toolbar and status toggle");
 main.findChild<QAction*>("actionToolbar")->setChecked(true);
 main.findChild<QAction*>("actionStatus")->setChecked(true);
 caption=QStringLiteral("格式设置 · 选择字体和字号");
 modal([&](QWidget *w){ snap("13-font"); pause(4); static_cast<QDialog*>(w)->accept(); }); act("actionFont");
 caption=QStringLiteral("设置背景色 · 应用到编辑器");
 modal([&](QWidget *w){
  auto *chooser=qobject_cast<QColorDialog*>(w);
  if (chooser) chooser->setCurrentColor(QColor("#fff6dd"));
  static_cast<QDialog*>(w)->accept();
 }); act("actionBackground");
 check(editor->palette().color(QPalette::Base)==QColor("#fff6dd"),"background applies");
 snap("14-color"); pause(4);
 main.findChild<QAction*>("actionNumbers")->setChecked(false);
 main.findChild<QAction*>("actionWrap")->setChecked(false);
 check(editor->lineWrapMode()==QPlainTextEdit::NoWrap,"wrap toggle"); snap("10-view"); pause(4);
 caption=QStringLiteral("关于对话框 · 课程与应用说明");
 modal([&](QWidget *w){ snap("11-about"); pause(5); static_cast<QDialog*>(w)->accept(); }); act("actionAbout");
 caption=QStringLiteral("Git 实验二提交记录 · lab2-editor 分支");
 QProcess git; git.start("git",{"--no-pager","log","--oneline","--","Lab2"}); git.waitForFinished();
 QDialog history(&main); history.setWindowTitle("Git log"); auto *layout=new QVBoxLayout(&history);
 auto *log=new QPlainTextEdit(QString::fromUtf8(git.readAllStandardOutput()),&history);
 log->setReadOnly(true); layout->addWidget(log); history.resize(850,320);
 QTimer::singleShot(700,&history,[&]{snap("12-git");});
 QTimer::singleShot(13000,&history,&QDialog::accept); history.exec();
 frames.stop(); ff.closeWriteChannel(); ff.waitForFinished(30000);
 return ok && ff.exitCode()==0 ? 0 : 1;
}

