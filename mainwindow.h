#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QProcess>
#include <QStatusBar>
#include <QMessageBox>
#include <QFileDialog>
#include <QSettings>
#include <QFile>
#include <QVector>
#include <QDateTime>
#include <QDesktopServices>
#include <QUrl>
#include <QTimer>
#include <QFileInfo>


#include <QDebug>
#include "ctddata.h"
#include "graphe.h"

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
    void clickOnBrowseOutputDir();
    bool clickOnLoad();
    bool clickOnConvert();
    void clickOnDisplay();
    void clickOnOpenDirectory();
    void clickOnStart();
    void clickOnAutoExport();
    void checkInputFiles();
    void remainingTime();


private:
    Ui::MainWindow *ui;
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


    QTimer *mTimerExport;
    QTimer *mTimerRemainingTime;
};
#endif // MAINWINDOW_H
