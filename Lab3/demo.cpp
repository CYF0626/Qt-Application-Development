#include "hospital.h"
#include <QtTest>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QProcess>
#include <QPainter>
#include <QTimer>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QTableView>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QMessageBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QPlainTextEdit>
#include <QDialog>
#include <QComboBox>
#include <QFontDatabase>
int main(int argc,char**argv){
 QApplication app(argc,argv);app.setStyle("Fusion");QApplication::setQuitOnLastWindowClosed(false);
 QFontDatabase::addApplicationFont("C:/Windows/Fonts/msyh.ttc");
 app.setFont(QFont("Microsoft YaHei",10));
 if(argc<3)return 2;
 QDir out(QString::fromLocal8Bit(argv[1]));out.mkpath("screenshots");
 const auto dbPath=out.filePath("hospital-demo.sqlite");
 // Recording is repeatable without deleting the previous database file.
 Hospital w(dbPath);w.resize(1120,720);w.show();
 auto *service=w.service();
 if(!service->login("admin","123456"))return 3;
 {QSqlQuery q(service->connection());q.exec("DELETE FROM History");q.exec("DELETE FROM Patient");}
 QFile logfile(out.filePath("GUI测试日志.txt"));if(!logfile.open(QIODevice::WriteOnly|QIODevice::Text))return 4;
 QTextStream log(&logfile);bool ok=true;
 auto check=[&](bool pass,const QString &label){log<<(pass?"PASS ":"FAIL ")<<label<<"\n";log.flush();ok &= pass;};
 auto edit=[&](const char*n,const QString&text){w.findChild<QLineEdit*>(n)->setText(text);};
 auto click=[&](const char*n){auto *b=w.findChild<QPushButton*>(n);QTest::mouseClick(b,Qt::LeftButton);};
 auto *table=w.findChild<QTableView*>("patientTable");
 auto *pages=w.findChild<QStackedWidget*>("pages");
 QString caption=QStringLiteral("实验三 医院患者信息管理 自动化连续演示");
 QProcess ff;ff.setProcessChannelMode(QProcess::ForwardedErrorChannel);
 ff.start(QString::fromLocal8Bit(argv[2]),{"-y","-f","rawvideo","-pixel_format","rgb24","-video_size","1120x780","-framerate","10","-i","pipe:0","-an","-c:v","libx264","-preset","veryfast","-pix_fmt","yuv420p","-movflags","+faststart",out.filePath("实验三_连续测试.mp4")});
 if(!ff.waitForStarted())return 5;
 auto frame=[&]{
  QImage image(1120,780,QImage::Format_RGB888);image.fill(Qt::white);QPainter p(&image);
  p.setPen(Qt::black);p.setFont(QFont("Microsoft YaHei",16));p.drawText(QRect(20,5,1080,45),Qt::AlignVCenter,caption);
  p.drawPixmap(QRect(0,55,1120,720),w.grab());
  if(auto *modal=QApplication::activeModalWidget()){if(modal->isVisible()){auto shot=modal->grab();QSize sz=shot.size()/shot.devicePixelRatio();if(sz.width()>1020||sz.height()>600)sz.scale(1020,600,Qt::KeepAspectRatio);p.fillRect(0,55,1120,720,QColor(0,0,0,30));p.drawPixmap(QRect(QPoint((1120-sz.width())/2,(800-sz.height())/2),sz),shot);}}
  p.end();return image;
 };
 QTimer timer;QObject::connect(&timer,&QTimer::timeout,&w,[&]{if(ff.bytesToWrite()<4000000){auto im=frame();ff.write(reinterpret_cast<const char*>(im.constBits()),im.sizeInBytes());}});timer.start(100);
 auto wait=[](int seconds){QTest::qWait(seconds*1000);};
 auto scene=[&](const QString &text){caption=text;wait(3);};
 auto snap=[&](const QString &name){frame().save(out.filePath("screenshots/"+name+".png"));};
 auto count=[&]{QSqlQuery q(service->connection());q.exec("SELECT count(*) FROM Patient");q.next();return q.value(0).toInt();};
 scene(QStringLiteral("登录校验 错误密码后仍停留在登录页"));
 edit("username","admin");edit("password","wrong");click("login");check(pages->currentIndex()==0,"wrong password rejected");snap("01-login-error");wait(6);
 edit("password","123456");click("login");check(pages->currentIndex()==1,"correct login");snap("02-home");wait(5);
 click("patients");check(table->model()->rowCount()==0,"initial empty database");snap("03-empty");wait(4);
 scene(QStringLiteral("新增患者 必填字段缺失时提示"));
 click("add");click("save");check(pages->currentIndex()==3&&count()==0,"missing required fields rejected");snap("04-required");wait(6);
 edit("patientName",QStringLiteral("演示患者甲"));edit("idCard","110101199001010011");edit("mobile","13800000001");
 w.findChild<QComboBox*>("gender")->setCurrentIndex(2);
 click("save");check(count()==1&&table->model()->rowCount()==1,"insert committed and view refreshed");snap("05-added");wait(7);
 {QSqlQuery q(service->connection());q.exec("SELECT SEX FROM Patient");q.next();check(q.value(0).toInt()==2,"delegate editor value persisted");}
 scene(QStringLiteral("重复身份证号 保存失败且数据库条数不变"));
 click("add");edit("patientName",QStringLiteral("演示患者乙"));edit("idCard","110101199001010011");edit("mobile","13800000002");click("save");
 check(count()==1&&pages->currentIndex()==3,"duplicate ID rejected");snap("06-duplicate");wait(7);click("cancel");
 scene(QStringLiteral("查询无结果与带引号的搜索 均保持安全查询"));
 edit("search",QStringLiteral("不存在"));click("query");check(table->model()->rowCount()==0,"no match empty view");snap("07-no-results");wait(6);
 edit("search","' OR 1=1 --");click("query");check(table->model()->rowCount()==0,"search input bound literally");click("all");wait(4);
 scene(QStringLiteral("修改患者 保存后界面与数据库同步"));
 table->selectRow(0);click("edit");edit("patientName",QStringLiteral("演示患者甲 已修改"));click("save");
 {QSqlQuery q(service->connection());q.exec("SELECT NAME FROM Patient");q.next();check(q.value(0).toString()==QStringLiteral("演示患者甲 已修改"),"update persisted");}
 check(table->model()->index(0,1).data().toString()==QStringLiteral("演示患者甲 已修改"),"updated name visible");snap("08-updated");wait(7);
 scene(QStringLiteral("删除确认 先取消再确认"));
 table->selectRow(0);
 QTimer::singleShot(800,&w,[&]{snap("09-delete-confirm");wait(5);static_cast<QMessageBox*>(QApplication::activeModalWidget())->button(QMessageBox::No)->click();});click("delete");
 check(count()==1&&table->model()->rowCount()==1,"cancel deletion preserves row");wait(4);
 QTimer::singleShot(800,&w,[&]{wait(3);static_cast<QMessageBox*>(QApplication::activeModalWidget())->button(QMessageBox::Yes)->click();});click("delete");
 check(count()==0&&table->model()->rowCount()==0,"delete persisted and view refreshed");snap("10-deleted");wait(6);
 scene(QStringLiteral("数据库核验 查看表结构与实际操作日志"));
 QDialog schema(&w);schema.setWindowTitle(QStringLiteral("SQLite 实际结构与记录"));auto *layout=new QVBoxLayout(&schema);auto *content=new QPlainTextEdit(&schema);content->setReadOnly(true);layout->addWidget(content);
 {QSqlQuery q(service->connection());q.exec("SELECT name,sql FROM sqlite_master WHERE type='table' AND name IN('User','Patient','History')");while(q.next())content->appendPlainText(q.value(1).toString()+"\n");q.exec("SELECT EVENT,TIMESTAMP FROM History");while(q.next())content->appendPlainText(q.value(0).toString()+" "+q.value(1).toString());}
 schema.resize(1020,520);QTimer::singleShot(800,&schema,[&]{snap("11-schema");});QTimer::singleShot(10000,&schema,&QDialog::accept);schema.exec();
 scene(QStringLiteral("Git 提交历史 lab3-hospital 分支"));
 QProcess git;git.start("git",{"--no-pager","log","--oneline","--","Lab3"});git.waitForFinished();
 content->setPlainText(QString::fromUtf8(git.readAllStandardOutput()));schema.setWindowTitle(QStringLiteral("Git 历史"));
 QTimer::singleShot(800,&schema,[&]{snap("12-git");});QTimer::singleShot(11000,&schema,&QDialog::accept);schema.exec();
 // Leave a useful demo row in the delivered database after the deletion proof.
 QVariantMap v={{"NAME",QStringLiteral("演示患者甲")},{"ID_CARD","110101199001010011"},{"SEX",1},{"DOB","1990-01-01"},{"HEIGHT",170},{"WEIGHT",65},{"MOBILEPHONE","13800000001"}};
 check(service->savePatient(v),"demo database seeded");
 w.refresh();scene(QStringLiteral("测试结束 已显示可供复查的演示数据"));snap("13-final");wait(5);
 timer.stop();ff.closeWriteChannel();ff.waitForFinished(30000);return ok&&ff.exitCode()==0?0:1;
}

