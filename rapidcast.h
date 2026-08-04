#ifndef RAPIDCAST_H
#define RAPIDCAST_H

#include <QWidget>
#include <QDateTime>
#include <QStandardItemModel>
#include <QDir>
#include <QGeoCoordinate>


#include "sensordialog.h"

namespace Ui {
class RapidCast;
}

class RapidCast : public QWidget
{
    Q_OBJECT

    struct parameters{
        QString sName;
        QString sLoggerSerial;
        double dLatitude=0;
        double dLongitude=0;
        QString sBattery;
        QDateTime dtLastFile;
        QString sInstSerial;
        bool bAlive=false;

    };
public:
    explicit RapidCast(QWidget *parent = nullptr);
    ~RapidCast();

public slots:
    void gpsOK();
    void statusMsg(QString sMsg);
    void setVP2Dir(QString sDir);

signals:
    void fileDownloaded(QString sPath);
    void VP2DirHaschanged(QString);

private slots:
    void clickOnConnect();
    void errorMsg(QString sMsg);

    void majInfoIn();
    void clickOnSend();
    void clickOnSleep();
    void clickOnWakeUp();
    void clickOnGetFirmware();
    void clickOnListAllFiles();
    void clickOnTodayFiles();
    void clickOnYesterdayFiles();
    void clickOnDownLoad();
    void clickOnGetSerial();
    void clickOnBrowseDir();
    void clickOnOpenDirectory();

    void readFrame(QString oneFrame);
    void timeoutTrig();
    void sendCommandList();
    void timeoutDir();
    void gpsTimeout();
    void dataSent(QByteArray sMsg);




private:
    Ui::RapidCast *ui;

    void initCOMInput();
    void affConnec(bool bStatus);
    void sendCommand(QString sMsg);
    void affAlive();
    void initListModel();
    void fillListModel();
    void getFileListOnDate(QDate dDate);
    void checkForMonths();
    void checkForDays();


    SensorDialog* mSensorIn;
    SensorDialog::SerialSettings mSerialSettingsIn;
    RapidCast::parameters mParam;
    QStandardItemModel *mFileListModel;
    QList<QStandardItem *> mOneFileItems;
    bool mSleepMode;
    bool mListAll;
    bool mDownloadPending=false;
    bool mDownloadHasStarted=false;
    QTimer* mTimeout;
    QStringList mCommandList;
    QString mLastCommand;
    bool mAnswerReceived=true;
    QFile* mFile;
    QTextStream streamData;
    QString mFilePath;
    QVector<QPair<QString,bool>> mMonthList;
    QVector<QPair<QString,bool>> mDaysList;
    bool mMonthDone=false;
    bool mDaysDone=false;
    bool mReadyToCheckDays=false;
    QTimer* mTimeoutListAll;
    QTimer* mTimeoutSender;
    QTimer* mTimeoutGPS;
    int mFileSize=0;
    QString mLastFrame;
    QDateTime mCastTime;
    QString mDirVP2;


};

#endif // RAPIDCAST_H
