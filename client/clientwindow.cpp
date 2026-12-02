#include "clientwindow.h"
#include "ui_clientwindow.h"
#include "clockface.h"
#include "protocol.h"
#include "settings.h"

#include <QButtonGroup>
#include <QPushButton>

#include <QAbstractSocket>
#include <QHostAddress>
#include <QHostInfo>
#include <QStatusBar>
#include <QUdpSocket>

#include <QTime>
#include <QTimer>

#include <QJsonObject>

namespace{

const QJsonObject kClientDefaults = {
    {"serverHost", "127.0.0.1"},
    {"serverPort", protocol::kDefaultServerPort},
    {"presenceIntervalMs", protocol::kTickMs},
    {"serverTimeoutMs", protocol::kTimeoutMs}

};

}


ClientWindow::ClientWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::ClientWindow)
{
    ui->setupUi(this);

    // Вначале загружаем профиль
    const QJsonObject profile = settings::loadProfile("client.json", kClientDefaults);
    m_serverHost = profile.value("serverHost").toString("127.0.0.1");
    m_serverPort = static_cast<quint16>(profile.value("serverPort").toInt(protocol::kDefaultServerPort));
    m_presenceInterval = profile.value("presenceIntervalMs").toInt(protocol::kTickMs);
    m_serverTimeoutMs = profile.value("serverTimeoutMs").toInt(protocol::kTimeoutMs);

    if (m_presenceInterval <= 0) m_presenceInterval = protocol::kTickMs;
    if (m_serverTimeoutMs <= 0) m_serverTimeoutMs  = protocol::kTimeoutMs;

    // Добавляем кнопки
    auto *group = new QButtonGroup(this);
    group->setExclusive(true);
    group->addButton(ui->btnYes);
    group->addButton(ui->btnNo);

    ui->btnYes->setAttribute(Qt::WA_TransparentForMouseEvents);
    ui->btnNo ->setAttribute(Qt::WA_TransparentForMouseEvents);

    ui->btnYes->setStyleSheet("QPushButton:checked { background-color: #4CAF50; color: white;}");
    ui->btnNo->setStyleSheet("QPushButton:checked { background-color: #f44336; color: white;}");

    setActual(false);

    // Подключение по UDP
    m_socket = new QUdpSocket(this);
    if (!m_socket->bind(QHostAddress::AnyIPv4, 0)){
        reportProblem(tr("Не удалось открыть UDP-сокет: %1").arg(m_socket->errorString()));
    }

    connect(m_socket, &QUdpSocket::readyRead, this, &ClientWindow::onReadyRead);

    // Разрешаем адрес сервера (в профиле может быть имя хоста, а не только IP)
    resolveServerHost();

    // Таймер
    m_timer = new QTimer(this);
    m_timer->setInterval(m_presenceInterval);
    m_timer->setTimerType(Qt::PreciseTimer);
    connect(m_timer, &QTimer::timeout, this, &ClientWindow::onTick);
    m_timer->start();

    onTick();
}

ClientWindow::~ClientWindow()
{
    delete ui;
}

void ClientWindow::resolveServerHost()
{
    // Сначала пробуем разобрать строку как IP-адрес — это самый частый случай.
    m_serverAddress = QHostAddress(m_serverHost);
    if (!m_serverAddress.isNull())
        return;

    // Иначе — асинхронное разрешение имени, чтобы не блокировать UI.
    QHostInfo::lookupHost(m_serverHost, this, [this](const QHostInfo &info) {
        if (info.error() != QHostInfo::NoError || info.addresses().isEmpty()) {
            reportProblem(tr("Не удалось разрешить адрес сервера «%1»: %2")
                          .arg(m_serverHost, info.errorString()));
            return;
        }

        // Сервер слушает QHostAddress::AnyIPv4, поэтому предпочитаем IPv4.
        for (const QHostAddress &address : info.addresses()) {
            if (address.protocol() == QAbstractSocket::IPv4Protocol) {
                m_serverAddress = address;
                return;
            }
        }
        m_serverAddress = info.addresses().constFirst();
    });
}

void ClientWindow::onTick()
{
    // Уведомляем сервер о присутствии
    if (!m_serverAddress.isNull()) {
        const qint64 written = m_socket->writeDatagram(protocol::presencePacket(),
                                                       m_serverAddress, m_serverPort);
        if (written < 0 && !m_sendErrorReported) {
            m_sendErrorReported = true;
            reportProblem(tr("Не удалось отправить PRESENCE на %1:%2 — %3")
                          .arg(m_serverAddress.toString())
                          .arg(m_serverPort)
                          .arg(m_socket->errorString()));
        }
    }

    // Обновляем поле актуальности
    const bool actual = m_lastServerPacket.isValid()
                        && m_lastServerPacket.elapsed() <= m_serverTimeoutMs;

    setActual(actual);
}

void ClientWindow::onReadyRead()
{
    while (m_socket->hasPendingDatagrams()){
        QByteArray data;
        data.resize(static_cast<int>(m_socket->pendingDatagramSize()));

        QHostAddress sender;
        m_socket->readDatagram(data.data(), data.size(), &sender);

        // Принимаем TIME только от сервера из профиля.
        if (!m_serverAddress.isNull()
                && sender != m_serverAddress
                && !(sender.isLoopback() && m_serverAddress.isLoopback())) {
            continue;
        }

        // Ожидаем номер
        quint32 seq;
        // Ожидаем время
        QTime time;        
        if (!protocol::parseTimePacket(data, seq, time)){
            continue;
        }

        m_lastServerPacket.restart();
        setActual(true);

        if (m_haveSeq && seq <= m_lastSeq){
            qDebug() << "Ignor current seq: " << seq << ". By out of order.";
            continue;
        }

        m_lastSeq = seq;
        m_haveSeq = true;
        ui->clockWidget->setTime(time);
    }
}

void ClientWindow::setActual(bool actual)
{
    ui->btnYes->setChecked(actual);
    ui->btnNo->setChecked(!actual);
}

void ClientWindow::reportProblem(const QString &message)
{
    qWarning("%s", qPrintable(message));
    statusBar()->showMessage(message);
}
