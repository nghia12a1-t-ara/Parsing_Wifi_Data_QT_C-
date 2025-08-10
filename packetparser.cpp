#include "packetparser.h"
#include <QRegularExpression>

QVector<Frame> PacketParser::parseLogs(const QString& text) const {
    QVector<Frame> out;
    const QStringList lines = text.split(QRegularExpression("\r?\n"), Qt::SkipEmptyParts);
    QRegularExpression re(R"(AA[0-9A-Fa-f]*BB)");

    for (int i = 0; i < lines.size(); ++i) {
        const QString& line = lines[i];
        auto it = re.globalMatch(line);
        while (it.hasNext()) {
            const auto m = it.next();
            QString hex = m.captured().toUpper();

            const QStringList parts = line.split('\t');
            Frame f;
            f.timestamp = parts.value(0);
            f.source    = parts.value(1);
            f.type      = parts.value(2);
            f.deviceId  = parts.value(3);
            f.hexData   = hex;
            f.bytes     = hexToBytes(hex);
            f.lineNumber = i + 1;
            out.push_back(std::move(f));
        }
    }
    return out;
}

QStringList PacketParser::keysForFilter(const Frame& frame) const {
    QStringList keys;
    if (frame.bytes.size() >= 4) {
        const quint8 cmd = static_cast<quint8>(frame.bytes[3]);
        const QString h = toHex2(cmd);
        keys << h.toLower() << ("0x" + h).toLower() << QString::number(cmd);
    }
    if (frame.bytes.size() >= 6) {
        bool ok=false; quint16 dev = readLe16(frame.bytes, 4, &ok);
        if (ok) {
            QString devHex = QString("%1").arg(dev, 4, 16, QLatin1Char('0')).toUpper();
            keys << devHex.toLower() << ("0x" + devHex).toLower() << QString::number(dev);
        }
    }
    if (!frame.deviceId.isEmpty()) keys << frame.deviceId.trimmed().toLower();
    return keys;
}

QString PacketParser::formatHex(const QByteArray& bytes) const {
    QString s; s.reserve(bytes.size()*3);
    for (int i=0;i<bytes.size();++i) { if (i) s.append(' '); s.append(toHex2(static_cast<quint8>(bytes[i]))); }
    return s;
}

QVector<FieldInfo> PacketParser::parseFields(const Frame& frame) const {
    QVector<FieldInfo> fields;
    const auto& b = frame.bytes; const int n = b.size();

    // TODO: Thay khối dưới bằng gọi hàm C của bạn (Receive_FrameData_To_WiFi_Modem)
    if (n < 6) { fields.push_back({"Raw",0,n,"HEX",formatHex(b),"Too short"}); return fields; }

    fields.push_back({"Header",0,2,"HEX",toHex2((quint8)b[0])+" "+toHex2((quint8)b[1]),"Frame header"});
    fields.push_back({"Length",2,1,"UINT8",QString::number((quint8)b[2]),"Payload length"});
    fields.push_back({"Command",3,1,"HEX",toHex2((quint8)b[3]),"Command"});

    bool ok=false; quint16 dev = readLe16(b,4,&ok);
    QString devHex = ok ? QString("%1").arg(dev,4,16,QLatin1Char('0')).toUpper() : "0000";
    fields.push_back({"Device ID",4,2,"UINT16",QString("%1 (0x%2)").arg(dev).arg(devHex),"LE"});

    if (n > 8) {
        int payloadLen = n - 8;
        if (payloadLen > 0) fields.push_back({"Payload",6,payloadLen,"HEX",formatHex(b.mid(6,payloadLen)),"Data"});
    }
    fields.push_back({"Checksum",n-2,2,"HEX",formatHex(b.right(2)),"Checksum"});
    return fields;
}

QByteArray PacketParser::hexToBytes(const QString& hex) {
    QString h = hex; h.remove(QRegularExpression("\\s+"));
    if (h.size()%2!=0) return {};
    QByteArray out; out.resize(h.size()/2);
    for (int i=0;i<out.size();++i) {
        bool ok=false; out[i] = (char)h.mid(2*i,2).toUShort(&ok,16); if (!ok) out[i]=0;
    }
    return out;
}

QString PacketParser::toHex2(quint8 b) { return QString("%1").arg(b,2,16,QLatin1Char('0')).toUpper(); }

quint16 PacketParser::readLe16(const QByteArray& bytes, int off, bool* ok) {
    if (bytes.size() < off+2) { if (ok) *ok=false; return 0; }
    if (ok) *ok=true;
    return (quint8)bytes[off] | ((quint8)bytes[off+1] << 8);
}
