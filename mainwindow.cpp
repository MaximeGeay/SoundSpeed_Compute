#include "mainwindow.h"
#include "ui_mainwindow.h"

#define version "Sound Speed Compute - RapidCast to ASVP- version 0.1"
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
    ui->sp_Sampling->setValue(settings.value("sampling").toInt());
    ui->cb_AutoExport->setChecked(settings.value("AutoExport").toBool());

    mTimerExport=new QTimer;

    QObject::connect(ui->btn_BrowseInput,&QToolButton::clicked,this,&MainWindow::clickOnBrowseInput);
    QObject::connect(ui->btn_BrowseOutput,&QToolButton::clicked,this,&MainWindow::clickOnBrowseOutput);
    QObject::connect(ui->btn_Compute,&QPushButton::clicked,this,&MainWindow::clickOnLoad);
    QObject::connect(ui->btn_Export,&QPushButton::clicked,this,&MainWindow::clickOnConvert);
    QObject::connect(ui->btn_Display,&QPushButton::clicked,this,&MainWindow::clickOnDisplay);
    QObject::connect(ui->btn_OpenDir,&QPushButton::clicked,this,&MainWindow::clickOnOpenDirectory);
    QObject::connect(ui->btn_BrowseInputDir,&QPushButton::clicked,this,&MainWindow::clickOnBrowseOutputDir);
    QObject::connect(ui->btn_Start,&QPushButton::clicked,this,&MainWindow::clickOnStart);
    QObject::connect(ui->cb_AutoExport,&QCheckBox::toggled,this,&MainWindow::clickOnAutoExport);
    QObject::connect(mTimerExport,&QTimer::timeout,this,&MainWindow::checkInputFiles);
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
    // QString fileName = QFileDialog::getOpenFileName(this, tr("Open File"),"/home",tr("Images (*.png *.xpm *.jpg)"));
    qDebug()<<"path"<<path;

    if(path.isEmpty())
    {

    }
    else
    {
        mPathOutput=path;

        ui->le_PathOutput->setText(mPathOutput);

        QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
        settings.setValue("output_path",mPathOutput);

    }
}

void MainWindow::clickOnBrowseOutputDir()
{
    QString path=QFileDialog::getExistingDirectory(this,tr("Select an input directory"),mDirPathInput)+"/";
    // QString fileName = QFileDialog::getOpenFileName(this, tr("Open File"),"/home",tr("Images (*.png *.xpm *.jpg)"));
    qDebug()<<"path"<<path;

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

void MainWindow::clickOnLoad()
{
    computeFile(mPathInput);


}

void MainWindow::clickOnConvert()
{
    QDir dir(mPathOutput);


    if (dir.exists())
    {
        QApplication::setOverrideCursor(Qt::WaitCursor);


        QString outputFilePath=mPathOutput+mPathInput.section("/",-1,-1).section(".",0,0)+".asvp";
        qDebug()<<outputFilePath;

        QFile file(outputFilePath);

        // Ouvre le fichier en écriture (écrase le contenu existant)
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qDebug() << "Erreur ouverture fichier";
            return;
        }
        ui->statusbar->showMessage("Copy completed");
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
        ui->statusbar->showMessage("Copy completed");

        file.close();

    } else
    {

        clickOnBrowseOutput();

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
        ui->btn_Start->setText("Stop");
        mFileList=listFilteredFiles(mDirPathInput);
        mTimerExport->setInterval(20000);
        mTimerExport->start();

    }
    else
    {
        ui->btn_Start->setText("Start");
        mTimerExport->stop();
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
    QStringList currentList=listFilteredFiles(mDirPathInput);
    if(currentList.size()!=mFileList.size())
    {
        // Convertir les QStringList en QSet pour faciliter la comparaison
           QSet<QString> set1(currentList.begin(), currentList.end());
           QSet<QString> set2(mFileList.begin(), mFileList.end());
            qDebug()<<"currentList"<<currentList;
            qDebug()<<"mFileList"<<mFileList;
           // Trouver les éléments uniques à list1 (présents dans list1 mais pas dans list2)
           QSet<QString> uniquesList1 = set1 - set2;
           for (const QString &element : uniquesList1) {
               computeFile(mDirPathInput+element);
               clickOnConvert();
           }

           mFileList=currentList;



    }
    ui->l_AutoExportStatus->setText("Last sync : "+QDateTime::currentDateTimeUtc().toString("dd/MM/yyyy hh:mm:ss"));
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

void MainWindow::computeFile(QString sPath)
{
    QFile *file=new QFile(sPath);
    QString sOneLine;
    QString sHeader;
    qDebug()<<"ComputeFile"<<sPath;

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
        qDebug()<<"FileIsOpen";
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
                    qDebug()<<sHeader;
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
                        //  qDebug()<<stSample.pressure<<stSample.temperature<<stSample.conductivity<<stSample.salinity<<stSample.soundSpeed;
                        mTabData.append(oneSample.getDatas());
                    }
                    i++;
                }
                nLineCount++;
            }


            // QCoreApplication::processEvents();
        }
        QApplication::restoreOverrideCursor();
        ui->statusbar->showMessage("Recorded lines : "+QString::number(mTabData.size()));

        ui->btn_Export->setEnabled(true);
        ui->gb_Plots->setEnabled(true);
        ui->btn_Display->setEnabled(true);

    }
    else
    {
        ui->statusbar->showMessage(QString("Unable to open the file : %1").arg(sPath));
        qDebug()<<"Unable to open the file : "+sPath;
        file->close();
        return;
    }
}







