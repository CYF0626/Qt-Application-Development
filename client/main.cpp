#include <QApplication>
#include <QCommandLineParser>
#include <QTimer>
#include "../common/chatwidgets.h"
int main(int argc,char **argv){QApplication app(argc,argv);QCommandLineParser p;p.addHelpOption();p.addOption({"host","Server IP","host","127.0.0.1"});p.addOption({"port","Server port","port","45454"});p.addOption({"name","Nickname","name",QStringLiteral("陈奕锋")});p.addOption({"connect","Connect immediately"});p.process(app);ChatClientWindow w;w.setConnection(p.value("host"),p.value("port").toInt(),p.value("name"));w.show();if(p.isSet("connect"))QTimer::singleShot(0,&w,&ChatClientWindow::connectToServer);return app.exec();}
