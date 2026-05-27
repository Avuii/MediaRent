#include "mediarent.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    MediaRent w;
    w.showMaximized();

    return a.exec();
}