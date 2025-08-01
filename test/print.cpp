#include <QtCore>
#include <qcoreapplication.h>
#include "pqueue.h"

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);

    if (argc < 2) {
        qWarning() << QString("expected %1 <fileName>").arg(argv[0]);
        return -1;
    }

    PQueue queue(argv[1], 200000, 2000);
    for (auto group = queue.next(); group.size(); group = queue.next()) {
        for (const auto& item: group) {
            qDebug().noquote() << item;
        }
    }
}




