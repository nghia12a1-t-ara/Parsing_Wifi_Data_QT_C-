#pragma once
#include <QString>
#include <QVector>
#include <QByteArray>

struct FieldInfo {
    QString name;
    int offset = 0;
    int length = 0;
    QString type;
    QString value;
    QString description;
};

struct Frame {
    QString timestamp;
    QString source;
    QString type;
    QString deviceId;
    QString hexData;   // AA....BB (chữ hoa, không khoảng trắng)
    QByteArray bytes;  // dữ liệu nhị phân
    int lineNumber = 0;
};

class PacketParser {
public:
    QVector<Frame> parseLogs(const QString& text) const;
    QStringList keysForFilter(const Frame& frame) const;
    QString formatHex(const QByteArray& bytes) const;
    QVector<FieldInfo> parseFields(const Frame& frame) const; // TODO: thay bằng gọi hàm C của bạn

private:
    static QByteArray hexToBytes(const QString& hex);
    static QString toHex2(quint8 b);
    static quint16 readLe16(const QByteArray& bytes, int offset, bool* ok);
};
