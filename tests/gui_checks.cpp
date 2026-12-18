#include <QtWidgets>
#include <QTcpServer>
#include <QJsonDocument>
#include <QJsonArray>
#include <iostream>
#include "chatwidgets.h"
// Real production GUI objects; fixture only controls TCP frame coalescing.
int main(int argc,char **argv){
    QApplication app(argc,argv);QTcpServer fixture;fixture.listen(QHostAddress::LocalHost,0);const int occupied=fixture.serverPort();
    ChatServerWindow server;server.setPort(occupied);server.startServer();
    ChatClientWindow client;client.setConnection("127.0.0.1",occupied,"GUI-check");
    QObject::connect(&fixture,&QTcpServer::newConnection,&fixture,[&]{
        auto *s=fixture.nextPendingConnection();
        QObject::connect(s,&QTcpSocket::readyRead,s,[s]{
            if(s->property("sent").toBool()){s->readAll();return;}s->setProperty("sent",true);s->readAll();
            QByteArray payload;auto add=[&](const QJsonObject &o){payload+=QJsonDocument(o).toJson(QJsonDocument::Compact)+'\n';};
            add({{"type","welcome"},{"id","1"},{"name","GUI-check"}});
            add({{"type","users"},{"users",QJsonArray{QJsonObject{{"id","1"},{"name","GUI-check"}}}}});
            for(int i=0;i<100;++i)add({{"type","message"},{"seq",i},{"from","fixture"},{"scope","broadcast"},{"text",QString("GUI-BURST-%1:").arg(i)+QString(2000,QChar(0x6d4b))}});
            s->write(payload);
        });
    });
    QTcpServer reserve;reserve.listen(QHostAddress::LocalHost,0);int unused=reserve.serverPort();reserve.close();
    ChatClientWindow refused;refused.setConnection("127.0.0.1",unused,"refused");refused.connectToServer();client.connectToServer();
    QTimer::singleShot(6500,&app,[&]{
        QString log=client.findChild<QPlainTextEdit*>("chatLog")->toPlainText();
        int count=log.count("GUI-BURST-");
        bool burst=count==100&&client.findChild<QListWidget*>("usersList")->count()==1&&!log.contains(QStringLiteral("协议错误"));
        bool failure=refused.findChild<QPushButton*>("connectButton")->isEnabled()&&!refused.findChild<QPushButton*>("sendButton")->isEnabled()&&refused.findChild<QPlainTextEdit*>("chatLog")->toPlainText().contains(QStringLiteral("连接提示"));
        bool portFailure=server.findChild<QLabel*>("serverStatus")->text().contains(QStringLiteral("启动失败"))&&server.findChild<QPushButton*>("startStop")->isEnabled();
        std::cout<<"GUI_COALESCED_100x2000 count="<<count<<" result="<<(burst?"PASS":"FAIL")<<'\n';
        std::cout<<"GUI_CONNECTION_REFUSED result="<<(failure?"PASS":"FAIL")<<'\n';
        std::cout<<"GUI_PORT_OCCUPIED result="<<(portFailure?"PASS":"FAIL")<<std::endl;
        if(!failure)std::cout<<"REFUSAL_DIAG state="<<refused.findChild<QTcpSocket*>()->state()<<" connect="<<refused.findChild<QPushButton*>("connectButton")->isEnabled()<<" send="<<refused.findChild<QPushButton*>("sendButton")->isEnabled()<<" history="<<refused.findChild<QPlainTextEdit*>("chatLog")->toPlainText().toUtf8().constData()<<std::endl;
        app.exit(burst&&failure&&portFailure?0:1);
    });
    return app.exec();
}
