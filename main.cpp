#include "mainwindow.h"
#include <QApplication>
#include <QCoreApplication>
int main(int argc,char *argv[]){QApplication app(argc,argv);QCoreApplication::setOrganizationName("QtLabs");QCoreApplication::setApplicationName("WeatherApp");MainWindow w;w.show();return app.exec();}
