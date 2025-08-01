#pragma once
#include <QtCore>
#include <qflags.h>

struct Item {
    using InSameGroup = std::function<bool(const Item& item1, const Item& item2)>;

    quint64 timestamp;
    QString topic;
    QString key;
    QByteArray payload;
};

QDataStream &operator<<(QDataStream &out, const Item &item);
QDataStream& operator>> (QDataStream& out, Item& item);


QDebug operator<<(QDebug out, const Item& item);
