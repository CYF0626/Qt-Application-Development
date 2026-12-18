#include "chatwidgets.h"
#include "serverworker.h"
#include <QtWidgets>
#include <QJsonDocument>
#include <QJsonArray>

QString labStyle(){return QStringLiteral("QWidget{font-family:'Microsoft YaHei';font-size:10pt;background:#f4f7fb;color:#16283e;} QGroupBox{font-weight:bold;border:1px solid #c8d4e3;border-radius:7px;margin-top:12px;padding:8px;} QGroupBox::title{subcontrol-origin:margin;left:12px;} QLineEdit,QSpinBox,QComboBox,QPlainTextEdit,QListWidget{background:white;border:1px solid #c8d4e3;border-radius:4px;padding:4px;} QPushButton{background:#1868ad;color:white;border:0;border-radius:4px;padding:7px 12px;} QPushButton:disabled{background:#aebdce;color:#f4f7fb;} QLabel#serverStatus,QLabel#statusLabel{font-weight:bold;color:#185b8c;} ");}
ChatServerWindow::ChatServerWindow(const QString &logFile,QWidget *parent):QWidget(parent){
    setWindowTitle(QStringLiteral("实验4 · 聊天室服务器"));setStyleSheet(labStyle());resize(760,580);
    auto *v=new QVBoxLayout(this);auto *title=new QLabel(QStringLiteral("CHAT SERVER  多线程聊天室"));title->setStyleSheet("font-size:15pt;font-weight:bold;");v->addWidget(title);
    auto *row=new QHBoxLayout;host=new QLineEdit("127.0.0.1");host->setMaximumWidth(130);port=new QSpinBox;port->setRange(1024,65535);port->setValue(45454);port->setObjectName("serverPort");
    toggle=new QPushButton(QStringLiteral("启动服务器"));toggle->setObjectName("startStop");row->addWidget(new QLabel(QStringLiteral("监听地址")));row->addWidget(host);row->addWidget(new QLabel(QStringLiteral("端口")));row->addWidget(port);row->addWidget(toggle);v->addLayout(row);
    status=new QLabel(QStringLiteral("已停止"));status->setObjectName("serverStatus");v->addWidget(status);
    auto *body=new QHBoxLayout;logView=new QPlainTextEdit;logView->setObjectName("serverLog");logView->setReadOnly(true);logView->setMaximumBlockCount(2000);users=new QListWidget;users->setObjectName("onlineUsers");users->setMaximumWidth(150);body->addWidget(logView,4);body->addWidget(users,1);v->addLayout(body,1);
    v->addWidget(new QLabel(QStringLiteral("界面主线程 + 独立网络线程  JSON行协议  广播 / 私聊")));
    worker=new ServerWorker(logFile);worker->moveToThread(&networkThread);
    connect(&networkThread,&QThread::finished,worker,&QObject::deleteLater);
    connect(this,&ChatServerWindow::startRequested,worker,&ServerWorker::start,Qt::QueuedConnection);connect(this,&ChatServerWindow::stopRequested,worker,&ServerWorker::stop,Qt::QueuedConnection);
    connect(worker,&ServerWorker::logLine,logView,&QPlainTextEdit::appendPlainText,Qt::QueuedConnection);
    connect(worker,&ServerWorker::status,this,[this](bool running,const QString &text){listening=running;toggle->setEnabled(true);toggle->setText(running?QStringLiteral("停止服务器"):QStringLiteral("启动服务器"));status->setText(text);port->setEnabled(!running);host->setEnabled(!running);});
    connect(worker,&ServerWorker::userNames,this,[this](const QStringList &names){users->clear();users->addItems(names);});
    connect(toggle,&QPushButton::clicked,this,[this]{if(listening)stopServer();else startServer();});networkThread.start();
}
ChatServerWindow::~ChatServerWindow(){if(networkThread.isRunning()){QMetaObject::invokeMethod(worker,"stop",Qt::BlockingQueuedConnection);networkThread.quit();networkThread.wait();}}
void ChatServerWindow::setPort(int p){port->setValue(p);}
void ChatServerWindow::startServer(){toggle->setEnabled(false);emit startRequested(quint16(port->value()),host->text().trimmed());}
void ChatServerWindow::stopServer(){toggle->setEnabled(false);emit stopRequested();}
ChatClientWindow::ChatClientWindow(QWidget *parent):QWidget(parent){
    setWindowTitle(QStringLiteral("实验4 · 聊天室客户端"));setStyleSheet(labStyle());resize(760,580);
    auto *v=new QVBoxLayout(this);auto *title=new QLabel(QStringLiteral("CHAT CLIENT  聊天室客户端"));title->setStyleSheet("font-size:14pt;font-weight:bold;");v->addWidget(title);
    auto *row=new QHBoxLayout;host=new QLineEdit("127.0.0.1");host->setObjectName("hostEdit");host->setMaximumWidth(115);port=new QSpinBox;port->setObjectName("portEdit");port->setRange(1,65535);port->setValue(45454);name=new QLineEdit(QStringLiteral("陈奕锋"));name->setObjectName("nameEdit");name->setMaxLength(20);name->setMaximumWidth(115);
    connectBtn=new QPushButton(QStringLiteral("连接"));connectBtn->setObjectName("connectButton");disconnectBtn=new QPushButton(QStringLiteral("退出"));disconnectBtn->setObjectName("disconnectButton");disconnectBtn->setEnabled(false);
    row->addWidget(host);row->addWidget(port);row->addWidget(name);row->addWidget(connectBtn);row->addWidget(disconnectBtn);v->addLayout(row);
    status=new QLabel(QStringLiteral("未连接"));status->setObjectName("statusLabel");v->addWidget(status);
    auto *body=new QHBoxLayout;history=new QPlainTextEdit;history->setObjectName("chatLog");history->setReadOnly(true);history->setMaximumBlockCount(1500);users=new QListWidget;users->setObjectName("usersList");users->setMaximumWidth(130);body->addWidget(history,4);body->addWidget(users,1);v->addLayout(body,1);
    auto *sendRow=new QHBoxLayout;recipient=new QComboBox;recipient->setObjectName("recipientCombo");recipient->addItem(QStringLiteral("所有成员（广播）"),"*");recipient->setMaximumWidth(180);message=new QLineEdit;message->setObjectName("messageEdit");message->setPlaceholderText(QStringLiteral("输入消息，按回车发送"));message->setMaxLength(2048);sendBtn=new QPushButton(QStringLiteral("发送"));sendBtn->setObjectName("sendButton");sendBtn->setEnabled(false);sendRow->addWidget(recipient);sendRow->addWidget(message,1);sendRow->addWidget(sendBtn);v->addLayout(sendRow);
    socket=new QTcpSocket(this);socket->setReadBufferSize(131072);timeout.setSingleShot(true);timeout.setInterval(5000);
    connect(connectBtn,&QPushButton::clicked,this,&ChatClientWindow::connectToServer);connect(disconnectBtn,&QPushButton::clicked,this,&ChatClientWindow::disconnectFromServer);
    auto sendAction=[this]{sendText(message->text(),recipient->currentData().toString());message->clear();};connect(sendBtn,&QPushButton::clicked,this,sendAction);connect(message,&QLineEdit::returnPressed,this,sendAction);
    connect(socket,&QTcpSocket::connected,this,[this]{write({{"type","hello"},{"name",name->text().trimmed()}});setState(QStringLiteral("已连接，正在登录…"));});
    connect(socket,&QTcpSocket::readyRead,this,&ChatClientWindow::read);connect(socket,&QTcpSocket::disconnected,this,&ChatClientWindow::disconnected);
    connect(socket,QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),this,[this](QAbstractSocket::SocketError){history->appendPlainText(QStringLiteral("[连接提示] ")+socket->errorString());timeout.stop();socket->abort();disconnected();});
    connect(&timeout,&QTimer::timeout,this,[this]{history->appendPlainText(QStringLiteral("[提示] 连接或登录超时"));socket->abort();disconnected();});
}
void ChatClientWindow::setConnection(const QString &h,int p,const QString &n){host->setText(h);port->setValue(p);name->setText(n);setWindowTitle(QStringLiteral("聊天室客户端 · ")+n);}
ChatClientWindow::~ChatClientWindow(){
    // QWidget deletes child sockets after derived members have been destroyed.
    // Disable callbacks while the buffer, timer and UI pointers are still valid.
    timeout.stop();QObject::disconnect(socket,nullptr,this,nullptr);socket->abort();
}
void ChatClientWindow::setState(const QString &text){status->setText(text);}
void ChatClientWindow::connectToServer(){
    if(socket->state()!=QAbstractSocket::UnconnectedState)return;
    if(name->text().trimmed().isEmpty()){history->appendPlainText(QStringLiteral("[提示] 请填写昵称"));return;}
    buffer.clear();selfId.clear();joined=false;users->clear();recipient->clear();recipient->addItem(QStringLiteral("所有成员（广播）"),"*");
    connectBtn->setEnabled(false);disconnectBtn->setEnabled(true);sendBtn->setEnabled(false);host->setEnabled(false);port->setEnabled(false);name->setEnabled(false);setState(QStringLiteral("连接中…"));timeout.start();socket->connectToHost(host->text().trimmed(),quint16(port->value()));
}
void ChatClientWindow::disconnectFromServer(){timeout.stop();write({{"type","bye"}});socket->disconnectFromHost();if(socket->state()==QAbstractSocket::UnconnectedState)disconnected();}
void ChatClientWindow::disconnected(){timeout.stop();joined=false;selfId.clear();buffer.clear();users->clear();recipient->clear();recipient->addItem(QStringLiteral("所有成员（广播）"),"*");sendBtn->setEnabled(false);connectBtn->setEnabled(true);disconnectBtn->setEnabled(false);host->setEnabled(true);port->setEnabled(true);name->setEnabled(true);setState(QStringLiteral("已断开，可重新连接"));}
void ChatClientWindow::write(const QJsonObject &o){if(socket->state()==QAbstractSocket::ConnectedState)socket->write(QJsonDocument(o).toJson(QJsonDocument::Compact)+'\n');}
void ChatClientWindow::sendText(const QString &text,const QString &to){if(joined&&!text.trimmed().isEmpty())write({{"type","chat"},{"text",text},{"to",to}});}
void ChatClientWindow::read(){
    buffer+=socket->readAll();
    // Limit each frame, not the sum of multiple valid coalesced frames.
    int n;while((n=buffer.indexOf('\n'))>=0){if(n>65536){history->appendPlainText(QStringLiteral("[协议错误] 消息帧过大"));socket->abort();return;}QByteArray line=buffer.left(n);buffer.remove(0,n+1);QJsonParseError error;auto doc=QJsonDocument::fromJson(line,&error);if(error.error==QJsonParseError::NoError&&doc.isObject())apply(doc.object());else history->appendPlainText(QStringLiteral("[协议错误] 无效JSON"));}
    if(buffer.size()>65536){history->appendPlainText(QStringLiteral("[协议错误] 未结束的消息帧过大"));socket->abort();}
}
void ChatClientWindow::apply(const QJsonObject &o){
    const QString type=o.value("type").toString();
    if(type=="welcome"){selfId=o.value("id").toString();joined=true;timeout.stop();sendBtn->setEnabled(true);setState(QStringLiteral("已登录：")+o.value("name").toString());history->appendPlainText(QStringLiteral("[系统] 成功加入聊天室"));}
    else if(type=="users"){
        QString selected=recipient->currentData().toString();users->clear();recipient->clear();recipient->addItem(QStringLiteral("所有成员（广播）"),"*");
        for(const auto &v:o.value("users").toArray()){auto u=v.toObject();QString id=u.value("id").toString(),n=u.value("name").toString();auto *item=new QListWidgetItem(n+(id==selfId?QStringLiteral("（我）"):QString()),users);item->setData(Qt::UserRole,id);if(id!=selfId)recipient->addItem(QStringLiteral("私聊：")+n,id);}
        int i=recipient->findData(selected);recipient->setCurrentIndex(i<0?0:i);status->setText(QStringLiteral("在线 %1 人  我的ID：%2").arg(users->count()).arg(selfId));
    }else if(type=="message")history->appendPlainText(QString("[#%1][%2][%3] %4").arg(o.value("seq").toVariant().toString(),o.value("from").toString(),o.value("scope").toString()=="private"?QStringLiteral("私聊"):QStringLiteral("广播"),o.value("text").toString()));
    else if(type=="error")history->appendPlainText(QStringLiteral("[服务器提示] ")+o.value("text").toString());
}
