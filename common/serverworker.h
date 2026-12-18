#ifndef SERVERWORKER_H
#define SERVERWORKER_H
#include <QObject>
#include <QHash>
#include <QTcpServer>
#include <QTcpSocket>
#include <QJsonObject>

class ServerWorker : public QObject {
    Q_OBJECT
public:
    explicit ServerWorker(const QString &logPath=QString(), QObject *parent=nullptr);
public slots:
    void start(quint16 port, const QString &host);
    void stop();
signals:
    void logLine(const QString &text);
    void status(bool listening, const QString &text);
    void userNames(const QStringList &names);
private:
    struct Peer { QString id,name; QByteArray buffer; };
    QTcpServer *server=nullptr;
    QHash<QTcpSocket*,Peer> peers;
    QString logPath;
    quint64 nextId=0, sequence=0;
    void accept();
    void read(QTcpSocket *socket);
    void handle(QTcpSocket *socket,const QJsonObject &object);
    void remove(QTcpSocket *socket);
    void publishUsers();
    void send(QTcpSocket *socket,const QJsonObject &object);
    void error(QTcpSocket *socket,const QString &code,const QString &text,bool close=false);
    void log(const QString &text);
};
#endif
