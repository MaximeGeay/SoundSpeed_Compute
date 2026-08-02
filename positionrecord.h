#ifndef POSITIONRECORD_H
#define POSITIONRECORD_H

#include <QWidget>
#include <QGeoCoordinate>
#include <QDateTime>
#include <QVector>

#include "sensordialog.h"

namespace Ui {
class PositionRecord;
}

class PositionRecord : public QWidget
{
    Q_OBJECT

public:
    struct stGPSDatas{
        QGeoCoordinate position;
        double SOG=0,COG=0;
        QDateTime dateheure;
        bool dispo=false;
    };

    explicit PositionRecord(QWidget *parent = nullptr);
    ~PositionRecord();
public slots:
      void setGPSOnFile(QString filePath);

signals:
    void gpsReceived(stGPSDatas);
    void gpsOK();
    void infos(QString);

private slots:
    void readData(QString sTrame);
    void clickOnConnect();
    void errorMsg(QString sMsg);
    void statusMsg(QString sMsg);
    void majInfoIn();
    void majIpIn();
    void setInputChoice(bool bChoice);//0=serie,1=udp
    QGeoCoordinate getCoordinatesAt(QDateTime dtTofind);
    void checkOnRelocate();
    void clickOnRelocateFile();


private:
    Ui::PositionRecord *ui;
    void initCOMInput();

    void affConnec(bool bStatus);
    QString checkNMEAType();
    double latMinToDec(QString sLatitude);
    double longMinToDec(QString sLongitude);
    void recordPosition(stGPSDatas uneData);
    QDateTime findDateInFile(QString filePath);
    bool replacePos(QString filePath,QString sTarget,QString sValue);
    SensorDialog::SerialSettings mSerialSettingsIn;


    QString mIpIn;
    int mPortIn=0;
    SensorDialog* mSensorIn;
    SensorDialog::ConnexionType mTypeInput;
    int mNbTrames=0;
    bool mRelocatedFilePressed=false;
    QGeoCoordinate mLastGPS;

    QVector<QPair<QDateTime,QGeoCoordinate>> mTabPosition;
};

#endif // POSITIONRECORD_H
