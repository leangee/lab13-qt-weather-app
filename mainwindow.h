#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QWidget>
class QJsonObject; class QLineEdit;class QLabel;class QTextEdit;class WeatherClient;
class MainWindow:public QWidget{Q_OBJECT
public:explicit MainWindow(QWidget *parent=nullptr);
private slots:void search();void showWeather(const QJsonObject &data,bool cache);
private:QLineEdit *m_city=nullptr;QLabel *m_result=nullptr;QLabel *m_status=nullptr;QTextEdit *m_journal=nullptr;WeatherClient *m_client=nullptr;void log(const QString &line);void loadJournal();void saveJournal();
};
#endif
