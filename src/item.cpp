#include "item.h"


QDataStream& operator<< (QDataStream& out, const Item& item) {
    out << item.timestamp << item.topic << item.key << item.payload;
    return out;
}


QDataStream& operator>> (QDataStream& out, Item& item) {
    out >> item.timestamp >> item.topic >> item.key >> item.payload;
    return out;
}

QDebug operator<<(QDebug out, const Item& item) {
    out.noquote() << "timestamp" << item.timestamp << "topic" << item.topic << "key" << item.key << "payload" << item.payload.toHex(' ').toUpper();
    return out;
}
