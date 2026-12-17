#include "mainwindow.h"
#include "weatherclient.h"
#include <QLineEdit>
#include <QLabel>
#include <QTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSettings>
#include <QStandardPaths>
#include <QFile>
#include <QDir>
#include <QJsonObject>
#include <QJsonArray>
MainWindow::MainWindow(QWidget *parent):QWidget(parent){
 setWindowTitle(QStringLiteral("Погода — HTTP и JSON"));resize(650,520);auto *root=new QVBoxLayout(this);
 auto *row=new QHBoxLayout;m_city=new QLineEdit(this);m_city->setPlaceholderText(QStringLiteral("Город"));auto *go=new QPushButton(QStringLiteral("Узнать погоду"),this);auto *cancel=new QPushButton(QStringLiteral("Отмена"),this);row->addWidget(m_city,1);row->addWidget(go);row->addWidget(cancel);root->addLayout(row);
 m_status=new QLabel(QStringLiteral("Введите город"),this);root->addWidget(m_status);m_result=new QLabel(this);m_result->setWordWrap(true);root->addWidget(m_result);m_journal=new QTextEdit(this);m_journal->setReadOnly(true);root->addWidget(m_journal,1);
 m_client=new WeatherClient(this);connect(go,&QPushButton::clicked,this,&MainWindow::search);connect(m_city,&QLineEdit::returnPressed,this,&MainWindow::search);connect(cancel,&QPushButton::clicked,m_client,&WeatherClient::cancel);connect(m_client,&WeatherClient::status,m_status,&QLabel::setText);connect(m_client,&WeatherClient::failed,this,[this](const QString &e){m_status->setText(e);log(QStringLiteral("[ERROR] %1").arg(e));});connect(m_client,&WeatherClient::weatherReady,this,&MainWindow::showWeather);
 QSettings settings;m_city->setText(settings.value("lastCity","Tallinn").toString());loadJournal();search();
}
void MainWindow::log(const QString &line){m_journal->append(line);saveJournal();}
void MainWindow::loadJournal(){const QString path=QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath("weather-journal.txt");QFile f(path);if(f.open(QIODevice::ReadOnly|QIODevice::Text))m_journal->setPlainText(QString::fromUtf8(f.readAll()));}
void MainWindow::saveJournal(){const QString dir=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);QDir().mkpath(dir);QFile f(QDir(dir).filePath("weather-journal.txt"));if(f.open(QIODevice::WriteOnly|QIODevice::Text|QIODevice::Truncate))f.write(m_journal->toPlainText().toUtf8());}
void MainWindow::search(){QSettings settings;settings.setValue("lastCity",m_city->text().trimmed());m_result->clear();m_client->requestCity(m_city->text());}
void MainWindow::showWeather(const QJsonObject &data,bool cache){
 const auto c=data.value("current").toObject();const auto u=data.value("units").toObject();
 QString text=QStringLiteral("%1\nТемпература: %2 %3\nОщущается как: %4 %5\nВлажность: %6 %7\nВетер: %8 %9\nКод погоды: %10\nОбновлено: %11\nИсточник: %12")
 .arg(data.value("city").toString()).arg(c.value("temperature_2m").toDouble()).arg(u.value("temperature_2m").toString())
 .arg(c.value("apparent_temperature").toDouble()).arg(u.value("apparent_temperature").toString())
 .arg(c.value("relative_humidity_2m").toInt()).arg(u.value("relative_humidity_2m").toString())
 .arg(c.value("wind_speed_10m").toDouble()).arg(u.value("wind_speed_10m").toString())
 .arg(c.value("weather_code").toInt()).arg(data.value("updated").toString()).arg(cache?QStringLiteral("кэш"):QStringLiteral("сеть"));
 const int code=c.value("weather_code").toInt();
 QString description=QStringLiteral("Неизвестное состояние");
 if(code==0) description=QStringLiteral("Ясно"); else if(code<=3) description=QStringLiteral("Переменная облачность"); else if(code==45||code==48) description=QStringLiteral("Туман"); else if(code>=51&&code<=67) description=QStringLiteral("Морось или дождь"); else if(code>=71&&code<=77) description=QStringLiteral("Снег"); else if(code>=80&&code<=82) description=QStringLiteral("Ливень"); else if(code>=95) description=QStringLiteral("Гроза");
 text += QStringLiteral("\\nОписание: %1").arg(description);
 m_result->setText(text);log(QStringLiteral("[WEATHER] %1").arg(text.replace('\n'," | ")));
}
