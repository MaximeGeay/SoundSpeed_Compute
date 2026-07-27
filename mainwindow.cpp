#include "mainwindow.h"
#include "ui_mainwindow.h"

#define version "Sound Speed Compute - RapidCast to ASVP- version 0.2"
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    this->setWindowTitle(version);


    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
    mPathInput=settings.value("input_path").toString();
    mDirPathInput=settings.value("input_dirpath").toString();
    mPathOutput=settings.value("output_path").toString();

    ui->cb_Temperature->setChecked(settings.value("TemperaturePlot",false).toBool());
    ui->cb_Conductivity->setChecked(settings.value("ConductivityPlot",false).toBool());
    ui->cb_Salinity->setChecked(settings.value("SalinityPlot",false).toBool());
    ui->cb_SoundSpeed->setChecked(settings.value("SoundSpeedPlot",false).toBool());
    ui->le_PathInput->setText(mPathInput);
    ui->le_PathInputDir->setText(mDirPathInput);
    ui->le_PathOutput->setText(mPathOutput);
    ui->le_PathOutputSync->setText(mPathOutput);
    ui->sp_Sampling->setValue(settings.value("sampling").toInt());
    ui->cb_AutoExport->setChecked(settings.value("AutoExport").toBool());
    ui->gb_AutoExport->setEnabled(ui->cb_AutoExport->isChecked());

    mTimerExport=new QTimer;
    mTimerRemainingTime=new QTimer;

    QObject::connect(ui->btn_BrowseInput,&QToolButton::clicked,this,&MainWindow::clickOnBrowseInput);
    QObject::connect(ui->btn_BrowseOutput,&QToolButton::clicked,this,&MainWindow::clickOnBrowseOutput); 
    QObject::connect(ui->btn_BrowseOutputSync,&QToolButton::clicked,this,&MainWindow::clickOnBrowseOutput);
    QObject::connect(ui->btn_Compute,&QPushButton::clicked,this,&MainWindow::clickOnLoad);
    QObject::connect(ui->btn_Export,&QPushButton::clicked,this,&MainWindow::clickOnConvert);
    QObject::connect(ui->btn_Display,&QPushButton::clicked,this,&MainWindow::clickOnDisplay);
    QObject::connect(ui->btn_OpenDir,&QPushButton::clicked,this,&MainWindow::clickOnOpenDirectory);
    QObject::connect(ui->btn_BrowseInputDir,&QPushButton::clicked,this,&MainWindow::clickOnBrowseOutputDir);
    QObject::connect(ui->btn_Start,&QPushButton::clicked,this,&MainWindow::clickOnStart);
    QObject::connect(ui->cb_AutoExport,&QCheckBox::toggled,this,&MainWindow::clickOnAutoExport);
    QObject::connect(mTimerExport,&QTimer::timeout,this,&MainWindow::checkInputFiles);
    QObject::connect(mTimerRemainingTime,&QTimer::timeout,this,&MainWindow::remainingTime);

}

MainWindow::~MainWindow()
{
    delete ui;
}


void MainWindow::clickOnBrowseInput()
{

    QString path=QFileDialog::getOpenFileName(this,tr("Sélectionner un fichier vp2"),mPathInput.section(mPathInput.section("/",-1),0),"*.vp2");


    if(path.isEmpty())
    {

    }
    else
    {
        mPathInput=path;
        mDirPathInput=path.section(path.section("/",-1,-1),0,0);
        ui->le_PathInput->setText(mPathInput);
        ui->le_PathInputDir->setText(mDirPathInput);
        QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
        settings.setValue("input_path",mPathInput);
        settings.setValue("input_dirpath",mDirPathInput);

    }

}

void MainWindow::clickOnBrowseOutput()
{

    QString path=QFileDialog::getExistingDirectory(this,tr("Select an export directory"),mPathOutput)+"/";


    if(path=="/")
    {

    }
    else
    {
        mPathOutput=path;

        ui->le_PathOutput->setText(mPathOutput);
        ui->le_PathOutputSync->setText(mPathOutput);

        QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
        settings.setValue("output_path",mPathOutput);

    }
}

void MainWindow::clickOnBrowseOutputDir()
{
    QString path=QFileDialog::getExistingDirectory(this,tr("Select an input directory"),mDirPathInput)+"/";
    if(path.isEmpty())
    {

    }
    else
    {
        mDirPathInput=path;

        ui->le_PathInputDir->setText(mDirPathInput);

        QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
        settings.setValue("input-dirpath",mDirPathInput);

    }

}

bool MainWindow::clickOnLoad()
{
    return computeFile(mPathInput);


}

bool MainWindow::clickOnConvert()
{
    QDir dir(mPathOutput);


    if (dir.exists())
    {
        QApplication::setOverrideCursor(Qt::WaitCursor);


        QString outputFilePath=mPathOutput+mPathInput.section("/",-1,-1).section(".",0,0)+".asvp";

        QFile file(outputFilePath);

        // Ouvre le fichier en écriture (écrase le contenu existant)
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QMessageBox::warning(this, tr("SoundSpeed_Compute"),
                                            QString("Unable to open the file : %1").arg(outputFilePath),
                                            QMessageBox::Ok);
            return false;
        }
        QTextStream out(&file);

        // Écriture dans le fichier
        out << "(Sound Velocity 1.0 0 "<<mFileDate.toString("yyyyMMddhhmmss")<<" "<<mLatitude<<" "<<mLongitude<<")\n";
        QVectorIterator<ctdData::stCTD> it(mTabData);
        ctdData::stCTD currentSample;

        while (it.hasNext()) {
            currentSample=it.next();


            out <<currentSample.pressure;
            out<<" ";
            out<<currentSample.soundSpeed;
            out<<"\n";

        }
        QApplication::restoreOverrideCursor();
        ui->statusbar->showMessage("Export completed",10000);

        file.close();
        return true;

    } else
    {
        QMessageBox::warning(this, tr("SoundSpeed_Compute"),
                                        QString("The output directory: %1 doesn't exist.\n"
                                                "Please choose a valid directory").arg(mPathOutput),
                                        QMessageBox::Ok);
        if(mTimerExport->isActive())
        {
            ui->btn_Start->setChecked(false);
            clickOnStart();
        }

        return false;

    }
}

void MainWindow::clickOnDisplay()
{
    QVector<double> tabPressure;
    QVector<double> tabTemperature;
    QVector<double> tabConductivity;
    QVector<double> tabSalinity;
    QVector<double> tabSoundSpeed;
    dataSet pressData;


    ctdData::stCTD currentData;
    QVectorIterator<ctdData::stCTD> it(mTabData);
    while (it.hasNext())
    {
        currentData=it.next();
        tabPressure.append(-currentData.pressure);
        tabTemperature.append(currentData.temperature);
        tabConductivity.append(currentData.conductivity);
        tabSalinity.append(currentData.salinity);
        tabSoundSpeed.append(currentData.soundSpeed);


    }
    if(!tabPressure.isEmpty())
    {

        pressData=prepareData(tabPressure);

        if(ui->cb_Temperature->isChecked()&&!tabTemperature.isEmpty())
            drawPlot(tabTemperature,pressData,QString("Temperature (°C)"),0);
        if(ui->cb_Conductivity->isChecked()&&!tabTemperature.isEmpty())
            drawPlot(tabConductivity,pressData,QString("Conductivity (mS/cm)"),1);
        if(ui->cb_Salinity->isChecked()&&!tabSalinity.isEmpty())
            drawPlot(tabSalinity,pressData,QString("Salinity (PSU)"),3);
        if(ui->cb_SoundSpeed->isChecked()&&!tabSoundSpeed.isEmpty())
            drawPlot(tabSoundSpeed,pressData,QString("SoundSpeed (m/s)"),4);

        QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
        settings.setValue("TemperaturePlot",ui->cb_Temperature->isChecked());
        settings.setValue("ConductivityPlot",ui->cb_Conductivity->isChecked());
        settings.setValue("SalinityPlot",ui->cb_Salinity->isChecked());
        settings.setValue("SoundSpeedPlot",ui->cb_SoundSpeed->isChecked());
    }

}

void MainWindow::clickOnOpenDirectory()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(mPathOutput));
}

void MainWindow::clickOnStart()
{

    if(ui->btn_Start->isChecked())
    {
        QDir dirInput(mDirPathInput);
        if(!dirInput.exists())
        {
            QMessageBox::warning(this, tr("SoundSpeed_Compute"),
                                            QString("The input directory: %1 doesn't exist.\n"
                                                    "Please choose a valid directory").arg(mPathOutput),
                                            QMessageBox::Ok);
            return;
        }

        QDir dirOutput(mPathOutput);
        if(!dirOutput.exists())
        {
            QMessageBox::warning(this, tr("SoundSpeed_Compute"),
                                            QString("The output directory: %1 doesn't exist.\n"
                                                    "Please choose a valid directory").arg(mPathOutput),
                                            QMessageBox::Ok);

            return;
        }
        ui->btn_Start->setText("Stop");
        mFileList=listFilteredFiles(mDirPathInput);
        mTimerExport->setInterval(10000);
        mTimerExport->start();

        mTimerRemainingTime->start(1000);

    }
    else
    {
        ui->btn_Start->setText("Start");
        ui->l_remainingTime->setText("");
        mTimerExport->stop();
        mTimerRemainingTime->stop();
    }


}

void MainWindow::clickOnAutoExport()
{

    ui->gb_AutoExport->setEnabled(ui->cb_AutoExport->isChecked());
    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
    settings.setValue("AutoExport",ui->cb_AutoExport->isChecked());
}

void MainWindow::checkInputFiles()
{
    QDir dir(mDirPathInput);
    bool bSuccess=false;
    if(!dir.exists())
    {
        ui->btn_Start->setChecked(false);
        clickOnStart();
        QMessageBox::warning(this, tr("SoundSpeed_Compute"),
                                        QString("The input directory: %1 doesn't exist.\n"
                                                "Please choose a valid directory").arg(mDirPathInput),
                                        QMessageBox::Ok);
        return;
    }
    QStringList currentList=listFilteredFiles(mDirPathInput);

    if(currentList.size()!=mFileList.size())
    {
        ui->l_AutoExportStatus->setText("Last sync : "+QDateTime::currentDateTimeUtc().toString("dd/MM/yyyy hh:mm:ss"));

        // Convertir les QStringList en QSet pour faciliter la comparaison
           QSet<QString> set1(currentList.begin(), currentList.end());
           QSet<QString> set2(mFileList.begin(), mFileList.end());

           // Trouver les éléments uniques à list1 (présents dans list1 mais pas dans list2)
           QSet<QString> uniquesList1 = set1 - set2;
           for (const QString &element : uniquesList1) {
               bSuccess=computeFile(mDirPathInput+element);
               if(bSuccess)
               {
                   bSuccess=clickOnConvert();
                   if(bSuccess)
                   {
                       ui->l_AutoExportStatus->setText(ui->l_AutoExportStatus->text()+"\n"+element);
                       mFileList.append(element);
                   }

               }

           }


    }

}

MainWindow::dataSet MainWindow::prepareData(QVector<double> tab)
{
    dataSet oneDataSet;
    oneDataSet.tabData=tab;
    bool bFirst=true;
    double dValue;
    QVectorIterator<double> it(tab);
    while(it.hasNext())
    {
        dValue=it.next();
        if(bFirst)
        {
            bFirst=false;
            oneDataSet.dMin=dValue;
            oneDataSet.dMax=dValue;
        }
        else
        {
            if(dValue>oneDataSet.dMax)
                oneDataSet.dMax=dValue;
            if(dValue<oneDataSet.dMin)
                oneDataSet.dMin=dValue;
        }

    }
    return oneDataSet;
}

void MainWindow::drawPlot(QVector<double> tabX, dataSet dataY, QString labelX, int color)
{
    dataSet tempData=prepareData(tabX);

    Graphe * grf=new Graphe;

    grf->initGraphe(qRound(tempData.dMin)-1,qRound(tempData.dMax)+1,qRound(dataY.dMin)-1,qRound(dataY.dMax)+1,labelX,color);
    grf->setData(tempData.tabData,dataY.tabData);

    grf->show();
    grf->replot();
}

QStringList MainWindow::listFilteredFiles(const QString &path)
{

        QDir dir(path);
        QStringList files;
        if (dir.exists())
        {

        // Filtre pour les fichiers .txt et .png
        QStringList filters;
        filters << "*.vp2";

        // Applique le filtre
        files = dir.entryList(filters, QDir::Files | QDir::NoDotAndDotDot);
        }

        return files;

}

bool MainWindow::computeFile(QString sPath)
{
    QFile *file=new QFile(sPath);
    QString sOneLine;
    QString sHeader;

    bool bDetect=false;
    int nLineCount=0;
    bool bDateCount=true;
    bool bLatCount=false;
    bool bLongCount=true;

    double dPressure=0;
    double dTemperature=0;
    double dConductivity=0;

    int nSampling=ui->sp_Sampling->value();

    ctdData oneSample;
    ctdData::stCTD stSample;

    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
    settings.setValue("sampling",nSampling);

    if(file->open(QIODevice::ReadOnly))
    {
        mTabData.clear();
        mStream=new QTextStream(file);
        mPathInput=sPath;
        ui->statusbar->showMessage("Data processing is pending");
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QCoreApplication::processEvents();
        int i=nSampling;
        while(!mStream->atEnd())
        {
            sOneLine=mStream->readLine();
            if(sOneLine.contains("DataStartTime")&&bDateCount)
            {
                mFileDate=QDateTime::fromString(sOneLine,"yyyy/MM/dd hh:mm:ss");
                bDateCount=false;
            }

            if(sOneLine.contains("Latitude")&&bLatCount)
            {
                mLatitude=sOneLine.section("=",-1,-1);
            }
            else
            {
                bLatCount=true;
            }
            if(sOneLine.contains("Longitude")&&bLongCount)
            {
                mLongitude=sOneLine.section("=",-1,-1);
            }
            else
            {
                bLongCount=true;
            }
            if(!bDetect)
            {
                if(sOneLine.contains("[DATA]"))
                    bDetect=true;
            }
            else
            {
                if(nLineCount==1)
                {
                    sHeader=sOneLine;
                }
                if(nLineCount>1)
                {
                    if(i==nSampling)
                    {
                        i=0;
                        dPressure=sOneLine.section("\t",1,1).toDouble();
                        dTemperature=sOneLine.section("\t",2,2).toDouble();
                        dConductivity=sOneLine.section("\t",-1,-1).toDouble();

                        stSample.pressure=dPressure;
                        stSample.temperature=dTemperature;
                        stSample.conductivity=dConductivity;
                        oneSample.setDatas(stSample);
                        stSample=oneSample.getDatas();

                        mTabData.append(oneSample.getDatas());
                    }
                    i++;
                }
                nLineCount++;
            }


            // QCoreApplication::processEvents();
        }
        QApplication::restoreOverrideCursor();
        ui->statusbar->showMessage("Computed lines : "+QString::number(mTabData.size()),10000);

        ui->btn_Export->setEnabled(true);
        ui->gb_Plots->setEnabled(true);
        ui->btn_Display->setEnabled(true);
        file->close();
        return true;

    }
    else
    {
        ui->statusbar->showMessage(QString("Unable to open the file : %1").arg(sPath),10000);
        QMessageBox::warning(this, tr("SoundSpeed_Compute"),
                                        QString("Unable to open the file : %1").arg(sPath),
                                        QMessageBox::Ok);
        if(mTimerExport->isActive())
        {
            ui->btn_Start->setChecked(false);
            clickOnStart();
        }

        return false;
    }
}

void MainWindow::remainingTime()
{
     int remainingSeconds = mTimerExport->remainingTime() / 1000;
     ui->l_remainingTime->setText(QString("Next sync in : %1s").arg(remainingSeconds));
}







