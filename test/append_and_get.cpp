#include <QtCore>
#include <qcoreapplication.h>
#include "pqueue.h"

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);

    PQueue queue("2.bin", 200000, 1000);

    QTimer mAppendTimer;
    mAppendTimer.setInterval(100);
    mAppendTimer.setSingleShot(false);


    QTimer mGetTimer;
    mGetTimer.setInterval(1500);
    mGetTimer.setSingleShot(false);
    
    
    QObject::connect(&mAppendTimer, &QTimer::timeout, [&mAppendTimer, &queue, count=0] () mutable {
        count++;
        //        auto topic = QString("topic%1").arg(count);
        auto topic = QString("topic");

        auto p = (const char*)&count;
        auto payload = QByteArray(p, sizeof(count));
        queue.append(topic, "_", payload);
    });

    QObject::connect(&mGetTimer, &QTimer::timeout, [&queue, lastItem=0] () mutable {
        auto group = queue.next();
        if (group.size()) {
            queue.confirm();

            qDebug() << "retrieved data for" << group[0].topic;
            for (const auto& item: group) {
                auto counter = *(const quint32*)item.payload.data();
                qDebug() << "received counter:"  << counter;
#if 0
                if (lastItem != 0) {
                    if ((lastItem + 1) == counter) {
                        qDebug() << "good. expected: " << lastItem + 1 << ", received" << counter;
                    } else {
                        qWarning() << "Unexpected data retrieved. Expected" << lastItem + 1 << "but got " << counter;
                        QCoreApplication::quit();
                    }
                }
#endif
                lastItem = counter;
            }
        }
    });

    mAppendTimer.start();
    mGetTimer.start();
    return app.exec();
}




