#include "serverworker.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QDateTime>
#include <QFile>
#include <QTextStream>
#include <QThread>
#include <algorithm>

ServerWorker::ServerWorker(const QString &path,QObject *parent):QObject(parent),logPath(path){}
void ServerWorker::log(const QString &text){
    const QString line=QString("%1 [thread=%2] %3").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz")).arg(quintptr(QThread::currentThreadId())).arg(text);
    if(!logPath.isEmpty()){QFile f(logPath);if(f.open(QIODevice::WriteOnly|QIODevice::Append)){QTextStream out(&f);out.setCodec("UTF-8");out<<line<<'\n';}}
    emit logLine(line);
}
void ServerWorker::start(quint16 port,const QString &host){
    Q_ASSERT(QThread::currentThread()==thread());
    if(server){emit status(true,QStringLiteral("服务器已在监听"));return;}
    server=new QTcpServer(this);
    connect(server,&QTcpServer::newConnection,this,&ServerWorker::accept);
    QHostAddress addr;
    if(!addr.setAddress(host)){server->deleteLater();server=nullptr;emit status(false,QStringLiteral("无效监听地址"));return;}
    if(!server->listen(addr,port)){QString reason=server->errorString();log("ERROR listen "+reason);server->deleteLater();server=nullptr;emit status(false,QStringLiteral("启动失败：")+reason);return;}
    log(QString("START %1:%2").arg(host).arg(server->serverPort()));
    emit status(true,QStringLiteral("监听中 %1:%2").arg(host).arg(server->serverPort()));publishUsers();
}
void ServerWorker::stop(){
    Q_ASSERT(QThread::currentThread()==thread());
    if(server){server->close();server->deleteLater();server=nullptr;}
    for(auto *s:peers.keys()){s->blockSignals(true);s->abort();s->deleteLater();}
    peers.clear();publishUsers();log("STOP clients=0");emit status(false,QStringLiteral("已停止"));
}
void ServerWorker::accept(){
    while(server&&server->hasPendingConnections()){
        auto *s=server->nextPendingConnection();s->setReadBufferSize(131072);
        Peer p;p.id=QString::number(++nextId);peers.insert(s,p);
        connect(s,&QTcpSocket::readyRead,this,[this,s]{read(s);});
        connect(s,&QTcpSocket::disconnected,this,[this,s]{remove(s);});
        connect(s,QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),this,[this,s](QAbstractSocket::SocketError){if(peers.contains(s))log("SOCKET "+peers[s].id+" "+s->errorString());});
        log("ACCEPT id="+p.id);
    }
}
void ServerWorker::send(QTcpSocket *s,const QJsonObject &o){
    if(s->state()!=QAbstractSocket::ConnectedState)return;
    if(s->bytesToWrite()>1024*1024){log("ERROR slow-client");s->abort();return;}
    s->write(QJsonDocument(o).toJson(QJsonDocument::Compact)+'\n');
}
void ServerWorker::error(QTcpSocket *s,const QString &code,const QString &text,bool close){
    log("ERROR "+code+" "+text);send(s,{{"type","error"},{"code",code},{"text",text}});if(close)s->disconnectFromHost();
}
void ServerWorker::read(QTcpSocket *s){
    if(!peers.contains(s))return;
    peers[s].buffer+=s->readAll();
    while(peers.contains(s)){
        int n=peers[s].buffer.indexOf('\n');
        if(n<0){if(peers[s].buffer.size()>65536)error(s,"frame_size",QStringLiteral("消息帧过大"),true);break;}
        if(n>65536){error(s,"frame_size",QStringLiteral("消息帧过大"),true);return;}
        QByteArray frame=peers[s].buffer.left(n);peers[s].buffer.remove(0,n+1);
        QJsonParseError parse;auto document=QJsonDocument::fromJson(frame,&parse);
        if(parse.error!=QJsonParseError::NoError||!document.isObject()){error(s,"json",QStringLiteral("无效JSON对象"));continue;}
        handle(s,document.object());
    }
}
void ServerWorker::handle(QTcpSocket *s,const QJsonObject &o){
    if(!peers.contains(s))return;
    const QString type=o.value("type").toString();
    if(type=="hello"){
        if(!peers[s].name.isEmpty()){error(s,"already_joined",QStringLiteral("不能重复登录"));return;}
        const QString name=o.value("name").toString().trimmed();
        if(name.isEmpty()||name.size()>20||name.contains('\n')||name.contains('\r')){error(s,"name",QStringLiteral("昵称须为1至20字符"),true);return;}
        for(const auto &p:peers){if(p.name==name){error(s,"duplicate_name",QStringLiteral("昵称已被使用"),true);return;}}
        peers[s].name=name;log("JOIN id="+peers[s].id+" name="+name);
        send(s,{{"type","welcome"},{"id",peers[s].id},{"name",name}});publishUsers();return;
    }
    if(type=="bye"){s->disconnectFromHost();return;}
    if(peers[s].name.isEmpty()){error(s,"login",QStringLiteral("请先登录"));return;}
    if(type!="chat"){error(s,"type",QStringLiteral("未知消息类型"));return;}
    const QString text=o.value("text").toString();
    if(text.trimmed().isEmpty()||text.size()>2048){error(s,"text",QStringLiteral("消息须为1至2048字符"));return;}
    QString to=o.value("to").toString("*");if(to.isEmpty())to="*";
    auto from=peers.value(s);
    QTcpSocket *target=nullptr;
    if(to!="*"){
        for(auto *candidate:peers.keys())if(peers[candidate].id==to&&!peers[candidate].name.isEmpty())target=candidate;
        if(!target){error(s,"recipient",QStringLiteral("收件人已离线"));return;}
    }
    QJsonObject message{{"type","message"},{"id",from.id},{"from",from.name},{"to",to},{"text",text},{"scope",to=="*"?"broadcast":"private"},{"seq",double(++sequence)}};
    if(to=="*"){
        int count=0;for(auto *p:peers.keys())if(peers.contains(p)&&!peers[p].name.isEmpty()){send(p,message);++count;}
        log(QString("BROADCAST seq=%1 from=%2 recipients=%3 text=%4").arg(sequence).arg(from.name).arg(count).arg(text));
    }else{
        send(s,message);if(target!=s)send(target,message);
        log(QString("PRIVATE seq=%1 from=%2 to=%3 text=%4").arg(sequence).arg(from.name,to,text));
    }
}
void ServerWorker::remove(QTcpSocket *s){
    if(!peers.contains(s))return;
    const Peer p=peers.take(s);log("LEAVE id="+p.id+" name="+p.name);s->deleteLater();if(!p.name.isEmpty())publishUsers();
}
void ServerWorker::publishUsers(){
    QList<Peer> members;for(const auto &p:peers)if(!p.name.isEmpty())members<<p;
    std::sort(members.begin(),members.end(),[](const Peer&a,const Peer&b){return a.id.toULongLong()<b.id.toULongLong();});
    QJsonArray array;QStringList names;for(const auto &p:members){array.append(QJsonObject{{"id",p.id},{"name",p.name}});names<<p.name;}
    QJsonObject o{{"type","users"},{"users",array}};
    for(auto *s:peers.keys())if(peers.contains(s)&&!peers[s].name.isEmpty())send(s,o);
    emit userNames(names);log(QString("USERS count=%1 names=%2").arg(names.size()).arg(names.join(',')));
}
