#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QByteArray>
#include <QString>
#include <QTime>

namespace protocol {

constexpr quint16 kDefaultServerPort = 45454;
constexpr int     kTimeoutMs         = 3000;
constexpr int     kTickMs            = 1000;

inline QByteArray presencePacket() {
    return QByteArrayLiteral("PRESENCE\n");
}

inline QByteArray makeTimePacket(quint32 seq, const QTime &t) {
    return "TIME " + QByteArray::number(seq) + " " + t.toString("HH:mm").toUtf8() + "\n";
}

inline bool parseTimePacket(const QByteArray &line, quint32& outSeq, QTime &outTime) {
    const QByteArray trimmed = line.trimmed();
    if (!trimmed.startsWith("TIME "))
        return false;

    const int spacePos = trimmed.indexOf(' ', 5);
    if (spacePos < 0)
        return false;

    bool itsNumber = false;
    const quint32 seq = trimmed.mid(5, spacePos - 5).toUInt(&itsNumber);
    if (itsNumber == false)
        return false;

    const QTime time = QTime::fromString(QString::fromLatin1(trimmed.mid(spacePos + 1)), "HH:mm");

    if(time.isValid() == false)
        return false;

    outSeq = seq;
    outTime = time;

    return true;
}

} // namespace protocol

#endif // PROTOCOL_H