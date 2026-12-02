#include "mainwindow.h"
#include <QtSerialPort>
#include <QSerialPortInfo>

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.Enumerar();
    w.show();
    return QApplication::exec();
}