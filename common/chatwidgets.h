#ifndef CHATWIDGETS_H
#define CHATWIDGETS_H
#include <QWidget>
#include <QThread>
#include <QTcpSocket>
#include <QTimer>
#include <QJsonObject>
class ServerWorker;class QSpinBox;class QLineEdit;class QLabel;class QPushButton;class QListWidget;class QPlainTextEdit;class QComboBox;
class ChatServerWindow:public QWidget {
    Q_OBJECT
public:
    explicit ChatServerWindow(const QString &logFile=QString(),QWidget *parent=nullptr);
    ~ChatServerWindow();
    void setPort(int port);
public slots:
    void startServer();void stopServer();
signals:
    void startRequested(quint16 port,const QString &host);void stopRequested();
private:
    QThread networkThread;ServerWorker *worker;
    QSpinBox *port;QLineEdit *host;QPushButton *toggle;QLabel *status;QListWidget *users;QPlainTextEdit *logView;
    bool listening=false;
};
class ChatClientWindow:public QWidget {
    Q_OBJECT
public:
    explicit ChatClientWindow(QWidget *parent=nullptr);
    ~ChatClientWindow() override;
    void setConnection(const QString &host,int port,const QString &name);
public slots:
    void connectToServer();void disconnectFromServer();
    void sendText(const QString &text,const QString &to="*");
private:
    QTcpSocket *socket;QTimer timeout;QByteArray buffer;QString selfId;bool joined=false;
    QLineEdit *host,*name,*message;QSpinBox *port;QPushButton *connectBtn,*disconnectBtn,*sendBtn;
    QLabel *status;QPlainTextEdit *history;QListWidget *users;QComboBox *recipient;
    void write(const QJsonObject &o);void read();void apply(const QJsonObject &o);void disconnected();void setState(const QString &text);
};
QString labStyle();
#endif
