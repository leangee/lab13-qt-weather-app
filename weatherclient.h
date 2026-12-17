#ifndef WEATHERCLIENT_H
#define WEATHERCLIENT_H
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QJsonObject>
class WeatherClient : public QObject {
 Q_OBJECT
public: explicit WeatherClient(QObject *parent=nullptr); void requestCity(const QString &city); void cancel();
signals: void weatherReady(const QJsonObject &weather,bool fromCache); void status(const QString &message); void failed(const QString &message);
private: void requestForecast(double lat,double lon,const QString &city); void finishError(const QString &message); bool loadCache(QJsonObject *weather); void saveCache(const QJsonObject &weather);
 QNetworkAccessManager m_manager; QNetworkReply *m_reply=nullptr; QTimer m_timeout; QString m_city;
};
#endif
