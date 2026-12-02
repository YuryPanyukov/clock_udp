#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QMainWindow>
#include <QElapsedTimer>
#include <QHostAddress>
#include <QString>

class QUdpSocket;
class QTimer;

QT_BEGIN_NAMESPACE
namespace Ui {
class ClientWindow;
}
QT_END_NAMESPACE

class ClientWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ClientWindow(QWidget *parent = nullptr);
    ~ClientWindow() override;

private slots:
    void onTick();
    void onReadyRead();

private:
    void setActual(bool actual);
    void resolveServerHost();
    void reportProblem(const QString &message);

    Ui::ClientWindow *ui;
    QUdpSocket *m_socket = nullptr;
    QTimer *m_timer = nullptr;
    QElapsedTimer m_lastServerPacket;

    quint32 m_lastSeq = 0;
    bool m_haveSeq = false;

    QString m_serverHost = QStringLiteral("127.0.0.1");
    QHostAddress m_serverAddress;
    quint16 m_serverPort = 45454;
    int m_presenceInterval = 1000;
    int m_serverTimeoutMs = 3000;

    bool m_sendErrorReported = false;
};

#endif // CLIENTWINDOW_H
