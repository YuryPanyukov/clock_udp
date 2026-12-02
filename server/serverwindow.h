#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QMainWindow>
#include <QHostAddress>
#include <QElapsedTimer>
#include <QString>
#include <QTime>

class QUdpSocket;
class QTimer;

QT_BEGIN_NAMESPACE
namespace Ui { class ServerWindow; }
QT_END_NAMESPACE

class ServerWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ServerWindow(QWidget *parent = nullptr);
    ~ServerWindow() override;

private slots:
    void onTick();
    void onReadyRead();
    void onTimeEdited(const QTime &);

private:
    void updateTimeEditProgrammatic();
    void sendTimeToClient();
    void setClientSeen(bool seen);
    void reportProblem(const QString &message);

    Ui::ServerWindow *ui;
    QUdpSocket *m_socket = nullptr;
    QTimer *m_timer = nullptr;

    QTime m_time{12, 0};
    quint32 m_seq = 0;

    QHostAddress m_clientAddress;
    quint16 m_clientPort = 0;
    bool m_hasClient  = false;
    bool m_programmaticUpdate = false;
    bool m_sendErrorReported = false;

    QElapsedTimer m_lastPresence;

    int m_clientTimeoutMs = 3000;
};

#endif // SERVERWINDOW_H