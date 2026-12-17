QT += core gui widgets network
CONFIG += c++17
CONFIG -= app_bundle
TEMPLATE = app
TARGET = WeatherApp
SOURCES += main.cpp mainwindow.cpp weatherclient.cpp
HEADERS += mainwindow.h weatherclient.h
