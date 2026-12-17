#include "weatherclient.h"
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonArray>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <QDateTime>
WeatherClient::WeatherClient(QObject *parent):QObject(parent) {
 m_timeout.setSingleShot(true); m_timeout.setInterval(12000);
 connect(&m_timeout,&QTimer::timeout,this,[this]{if(m_reply){m_reply->abort();finishError(QStringLiteral("Истекло время ожидания ответа сервера"));}});
}
void WeatherClient::cancel(){if(m_reply){m_timeout.stop();m_reply->abort();m_reply->deleteLater();m_reply=nullptr;emit status(QStringLiteral("Предыдущий запрос отменён"));}}
void WeatherClient::finishError(const QString &message){if(m_reply){m_reply->deleteLater();m_reply=nullptr;}m_timeout.stop();emit failed(message);}
bool WeatherClient::loadCache(QJsonObject *weather){
 const QString path=QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath("weather-cache.json");
 QFile f(path);if(!f.open(QIODevice::ReadOnly))return false;
 QJsonParseError e{};auto doc=QJsonDocument::fromJson(f.readAll(),&e);if(e.error!=QJsonParseError::NoError||!doc.isObject())return false;
 auto obj=doc.object();const qint64 stamp=obj.value("timestamp").toVariant().toLongLong();
 if(stamp<=0||QDateTime::currentSecsSinceEpoch()-stamp>3600)return false;
 *weather=obj.value("weather").toObject();return !weather->isEmpty();
}
void WeatherClient::saveCache(const QJsonObject &weather){
 const QString dir=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);QDir().mkpath(dir);
 QFile f(QDir(dir).filePath("weather-cache.json"));if(f.open(QIODevice::WriteOnly|QIODevice::Truncate)){
 QJsonObject root{{"timestamp",double(QDateTime::currentSecsSinceEpoch())},{"weather",weather}};
 f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));}
}
void WeatherClient::requestCity(const QString &city){
 cancel();m_city=city.trimmed();if(m_city.isEmpty()){emit failed(QStringLiteral("Введите название города"));return;}
 emit status(QStringLiteral("Поиск координат города…"));
 QUrl url(QStringLiteral("https://geocoding-api.open-meteo.com/v1/search"));QUrlQuery q;q.addQueryItem("name",m_city);q.addQueryItem("count","1");q.addQueryItem("language","ru");q.addQueryItem("format","json");url.setQuery(q);
 QNetworkRequest req(url);req.setHeader(QNetworkRequest::UserAgentHeader,"QtWeatherLab/1.0");
 m_reply=m_manager.get(req);m_reply->setProperty("requestType","geocode");m_timeout.start();
 connect(m_reply,&QNetworkReply::finished,this,[this]{
  if(!m_reply)return;auto *reply=m_reply;m_timeout.stop();m_reply=nullptr;
  const auto error=reply->error();const QByteArray body=reply->readAll();const int status=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();reply->deleteLater();
  if(error!=QNetworkReply::NoError){QJsonObject cached;if(loadCache(&cached) && cached.value("city").toString().compare(m_city,Qt::CaseInsensitive)==0){emit weatherReady(cached,true);emit status(QStringLiteral("Сеть недоступна: показан кэш"));}else finishError(QStringLiteral("Ошибка сети: %1").arg(error));return;}
  if(status<200||status>=300){finishError(QStringLiteral("Сервер вернул HTTP %1").arg(status));return;}
  QJsonParseError pe{};auto doc=QJsonDocument::fromJson(body,&pe);if(pe.error!=QJsonParseError::NoError||!doc.isObject()){finishError(QStringLiteral("Некорректный JSON геокодера: %1").arg(pe.errorString()));return;}
  const auto results=doc.object().value("results").toArray();if(results.isEmpty()){finishError(QStringLiteral("Город «%1» не найден").arg(m_city));return;}
  const auto city=results.first().toObject();requestForecast(city.value("latitude").toDouble(),city.value("longitude").toDouble(),city.value("name").toString());
 });
}
void WeatherClient::requestForecast(double lat,double lon,const QString &city){
 emit status(QStringLiteral("Получение прогноза…"));
 QUrl url(QStringLiteral("https://api.open-meteo.com/v1/forecast"));QUrlQuery q;
 q.addQueryItem("latitude",QString::number(lat,'f',5));q.addQueryItem("longitude",QString::number(lon,'f',5));
 q.addQueryItem("current","temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,wind_speed_10m");q.addQueryItem("timezone","auto");url.setQuery(q);
 QNetworkRequest req(url);req.setHeader(QNetworkRequest::UserAgentHeader,"QtWeatherLab/1.0");m_reply=m_manager.get(req);m_timeout.start();
 connect(m_reply,&QNetworkReply::finished,this,[this,city]{
  if(!m_reply)return;auto *reply=m_reply;m_timeout.stop();m_reply=nullptr;
  const auto error=reply->error();const QByteArray body=reply->readAll();const int status=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();reply->deleteLater();
  if(error!=QNetworkReply::NoError||status<200||status>=300){QJsonObject cache;if(loadCache(&cache) && cache.value("city").toString().compare(city,Qt::CaseInsensitive)==0){emit weatherReady(cache,true);emit status(QStringLiteral("Не удалось обновить погоду; показан кэш"));}else finishError(QStringLiteral("Ошибка запроса прогноза: %1").arg(error));return;}
  QJsonParseError pe{};auto doc=QJsonDocument::fromJson(body,&pe);if(pe.error!=QJsonParseError::NoError||!doc.isObject()){finishError(QStringLiteral("Ошибка разбора JSON: %1").arg(pe.errorString()));return;}
  const auto current=doc.object().value("current").toObject();if(current.isEmpty()){finishError(QStringLiteral("В ответе нет текущей погоды"));return;}
  QJsonObject weather{{"city",city},{"latitude",doc.object().value("latitude")},{"longitude",doc.object().value("longitude")},{"current",current},{"units",doc.object().value("current_units")},{"updated",QDateTime::currentDateTime().toString(Qt::ISODate)}};
  saveCache(weather);emit weatherReady(weather,false);emit status(QStringLiteral("Данные получены из сети"));
 });
}
