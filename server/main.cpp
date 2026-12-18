#include <QApplication>
#include <QCommandLineParser>
#include <QTimer>
#include "../common/chatwidgets.h"
int main(int argc,char **argv){
    QApplication app(argc,argv);QCommandLineParser p;p.addHelpOption();p.addOption({"headless","Hide server window"});p.addOption({"port","Listening port","port","45454"});p.addOption({"log","Log file","path","server.log"});p.addOption({"auto-start","Start immediately"});p.process(app);
    ChatServerWindow w(p.value("log"));w.setPort(p.value("port").toInt());if(!p.isSet("headless"))w.show();if(p.isSet("headless")||p.isSet("auto-start"))QTimer::singleShot(0,&w,&ChatServerWindow::startServer);return app.exec();
}
