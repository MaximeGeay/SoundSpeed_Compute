#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QDateTime>

#include "ctddata.h"
#include "graphe.h"
#include "rapidcast.h"
#include "positionrecord.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

    struct dataSet{
        QVector<double> tabData;
        double dMin;
        double dMax;
    };

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:

    void clickOnBrowseInput();
    void clickOnBrowseOutput();
    void clickOnBrowseInputDir();
    void setInputDir(QString sPath);
    bool clickOnLoad();
    bool clickOnConvert();
    void clickOnDisplay();
    void clickOnOpenDirectory();
    void clickOnStart();
    void clickOnAutoExport();
    void checkInputFiles();
    void clickOnAbout();
    void remainingTime();
    void gpsReceived();



private:
    Ui::MainWindow *ui;
    RapidCast* mRapidCast;
    PositionRecord* mPositionRecord;
    ctdData mCTD;
    QString mPathInput;
    QString mDirPathInput;
    QString mPathOutput;
    QDateTime mFileDate;
    QString mLatitude;
    QString mLongitude;
    QStringList mFileList;
    QTextStream *mStream;
    QVector<ctdData::stCTD> mTabData;
    dataSet prepareData(QVector<double> tab);
    void drawPlot(QVector<double> tabX,dataSet dataY,QString labelX,int color);
    QStringList listFilteredFiles(const QString &path);
    bool computeFile(QString sPath);
    bool mComputing=false;


    QTimer *mTimerExport;
    QTimer *mTimerRemainingTime;

};
#endif // MAINWINDOW_H
