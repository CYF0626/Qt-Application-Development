#include <QtWidgets>
#include <QJsonDocument>
#include <QJsonArray>
#include "../common/chatwidgets.h"

int main(int argc,char **argv){
    QApplication app(argc,argv);QCommandLineParser cmd;cmd.addHelpOption();cmd.addOption({"record","Save real widget frames and evidence","directory"});cmd.addOption({"git-log","Actual Git history text","file"});cmd.addOption({"port","Demo port","port","45455"});cmd.process(app);
    QString dir=cmd.value("record");if(!dir.isEmpty()){QDir().mkpath(dir+"/frames");QDir().mkpath(dir+"/screenshots");}
    QWidget window;window.setWindowTitle(QStringLiteral("实验4 多线程聊天室真实TCP演示"));window.setStyleSheet(labStyle());window.resize(1600,1000);
    auto *layout=new QVBoxLayout(&window);auto *title=new QLabel(QStringLiteral("实验4 多线程聊天室   陈奕锋 2024414300205 软件三班   真实Qt界面与TCP连接"));title->setStyleSheet("font-size:14pt;font-weight:bold;");layout->addWidget(title);
    auto *stage=new QLabel(QStringLiteral("准备启动服务器"));stage->setStyleSheet("font-size:12pt;font-weight:bold;color:#1868ad;");layout->addWidget(stage);
    auto *grid=new QGridLayout;auto *server=new ChatServerWindow(dir.isEmpty()?"demo-server.log":dir+"/demo-server.log");int port=cmd.value("port").toInt();server->setPort(port);
    auto *a=new ChatClientWindow,*b=new ChatClientWindow,*c=new ChatClientWindow;
    a->setConnection("127.0.0.1",port,QStringLiteral("陈奕锋"));b->setConnection("127.0.0.1",port,QStringLiteral("同学A"));c->setConnection("127.0.0.1",port,QStringLiteral("同学B"));
    for(auto *widget:{static_cast<QWidget*>(server),static_cast<QWidget*>(a),static_cast<QWidget*>(b),static_cast<QWidget*>(c)})widget->setMinimumSize(0,0);
    grid->addWidget(server,0,0);grid->addWidget(a,0,1);grid->addWidget(b,1,0);grid->addWidget(c,1,1);grid->setColumnStretch(0,1);grid->setColumnStretch(1,1);grid->setRowStretch(0,1);grid->setRowStretch(1,1);layout->addLayout(grid,1);
    auto *git=new QPlainTextEdit;git->setReadOnly(true);git->setMaximumHeight(92);git->setStyleSheet("font-family:Consolas;font-size:9pt;");QFile log(cmd.value("git-log"));if(log.open(QIODevice::ReadOnly))git->setPlainText(QString::fromUtf8(log.readAll()));else git->setPlainText(QStringLiteral("请在项目目录执行 git log --oneline --all 查看真实提交历史"));layout->addWidget(git);
    window.show();
    QJsonArray observations;int frame=0;
    QTimer capture;
    if(!dir.isEmpty()){QObject::connect(&capture,&QTimer::timeout,&window,[&]{window.grab().save(dir+QString("/frames/frame-%1.png").arg(frame++,5,10,QChar('0')));});capture.start(333);}
    auto snapshot=[&](const QString &label){
        QJsonObject o{{"stage",label}};QJsonArray clients;
        for(auto *client:{a,b,c}){
            auto *u=client->findChild<QListWidget*>("usersList");QJsonArray names;for(int i=0;i<u->count();++i)names.append(u->item(i)->text());
            clients.append(QJsonObject{{"status",client->findChild<QLabel*>("statusLabel")->text()},{"users",names},{"messages",client->findChild<QPlainTextEdit*>("chatLog")->toPlainText()}});
        }
        o["clients"]=clients;o["serverStatus"]=server->findChild<QLabel*>("serverStatus")->text();observations.append(o);
        if(!dir.isEmpty()){window.grab().save(dir+"/screenshots/"+label+".png");server->grab().save(dir+"/screenshots/server-"+label+".png");a->grab().save(dir+"/screenshots/client-"+label+".png");}
    };
    auto at=[&](int ms,std::function<void()> fn){QTimer::singleShot(ms,&window,fn);};
    at(1000,[&]{stage->setText(QStringLiteral("01 启动服务端，监听127.0.0.1"));server->startServer();});
    at(2500,[&]{a->connectToServer();stage->setText(QStringLiteral("02 客户端陈奕锋加入"));});
    at(4000,[&]{b->connectToServer();stage->setText(QStringLiteral("03 第二客户端加入，在线列表同步"));});
    at(5500,[&]{c->connectToServer();stage->setText(QStringLiteral("04 三个客户端同时在线"));});
    at(8000,[&]{a->sendText(QStringLiteral("大家好！这是陈奕锋发送的广播，三个客户端各显示一次。"));stage->setText(QStringLiteral("05 广播消息：包含发送者在内的三端均接收"));});
    at(10500,[&]{b->sendText(QStringLiteral("收到广播，用户列表显示三名成员。"));});
    at(12500,[&]{snapshot("01-broadcast");});
    at(14500,[&]{auto *u=b->findChild<QListWidget*>("usersList");QString id;for(int i=0;i<u->count();++i)if(u->item(i)->text().contains(QStringLiteral("同学A")))id=u->item(i)->data(Qt::UserRole).toString();a->sendText(QStringLiteral("这是一条只发给同学A的私聊。"),id);stage->setText(QStringLiteral("06 选做私聊：仅发送者和收件人显示，第三端不显示"));});
    at(17000,[&]{snapshot("02-private");});
    at(19000,[&]{c->disconnectFromServer();stage->setText(QStringLiteral("07 第三客户端主动退出，其他端在线列表变为两人"));});
    at(21500,[&]{snapshot("03-leave");});
    at(23500,[&]{c->connectToServer();stage->setText(QStringLiteral("08 客户端重新加入，列表恢复三人"));});
    at(26000,[&]{server->stopServer();stage->setText(QStringLiteral("09 断线场景：停止服务器，三个客户端提示断开并清空列表"));});
    at(28500,[&]{snapshot("04-stopped");});
    at(30500,[&]{server->startServer();stage->setText(QStringLiteral("10 服务器重新启动"));});
    at(32500,[&]{a->connectToServer();b->connectToServer();c->connectToServer();stage->setText(QStringLiteral("11 三端重连，连接与用户列表恢复"));});
    at(35500,[&]{snapshot("05-reconnected");});
    at(37500,[&]{for(int i=1;i<=10;++i)b->sendText(QStringLiteral("快速发送 %1/10：检查序号和重复消息").arg(i));stage->setText(QStringLiteral("12 快速连发十条消息，三端接收，GUI继续更新"));});
    at(40500,[&]{snapshot("06-burst");});
    at(42500,[&]{stage->setText(QStringLiteral("13 下方展示真实Git提交历史；完整6类TCP测试结果见提交包日志"));});
    at(46500,[&]{capture.stop();snapshot("07-complete");if(!dir.isEmpty()){QFile f(dir+"/observations.json");if(f.open(QIODevice::WriteOnly))f.write(QJsonDocument(observations).toJson());}app.quit();});
    return app.exec();
}
