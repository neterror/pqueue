#include <QtCore>
#include <qcoreapplication.h>
#include "pqueue.h"

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);

    PQueue queue("1.bin", 200000, 2000);

    QTimer mTimer;
    mTimer.setInterval(10);
    mTimer.setSingleShot(false);

    QObject::connect(&mTimer, &QTimer::timeout, [&mTimer, &queue, count=0] ()mutable {
        if (++count >= 900) {
            mTimer.stop();
            QTimer::singleShot(2000, [&queue]{
                auto statistics = queue.statistics();
                qDebug().noquote() << "total messages in the RAM queue: " << statistics.ramQueueSize << ", messages in the disk queue:" << statistics.diskQueueSize;
                QCoreApplication::quit();
            });
        }

        auto num = count / 20;
        qDebug() << "num = " << num << ", count = " << count;
        auto topic = QString("topic%1").arg(num);
        auto payload = QString("payload%1").arg(num).toUtf8();
        queue.append(topic, "key1", payload);
    });

    mTimer.start();

    return app.exec();
}




