#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QCoreApplication::setApplicationName("RapidCast Utility");
    QCoreApplication::setApplicationVersion("1.3");
    MainWindow w;
    w.show();
    return a.exec();
}
