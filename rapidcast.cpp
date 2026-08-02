#include <QSettings>
#include <QSerialPortInfo>
#include <QMessageBox>
#include <QTimer>
#include <QListView>
#include <QStandardItem>
#include <QMessageBox>

#include "positionrecord.h"
#include "rapidcast.h"
#include "ui_rapidcast.h"

RapidCast::RapidCast(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::RapidCast)
{
    ui->setupUi(this);

    mSensorIn=new SensorDialog;

    mTimeout=new QTimer;
    mTimeoutSender=new QTimer;
    mTimeoutSender->setSingleShot(true);
    mTimeoutListAll=new QTimer;
    mTimeoutListAll->setSingleShot(true);
    mTimeoutGPS=new QTimer;
    mTimeoutGPS->setSingleShot(true);
    mFileListModel=new QStandardItemModel(0,3);
    ui->listFiles->setModel(mFileListModel);
    ui->listFiles->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ui->listFiles->horizontalHeader()->setStretchLastSection(true);
    ui->listFiles->horizontalHeader()->setMinimumSectionSize(150);

    initListModel();
    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
    QObject::connect(mSensorIn,&SensorDialog::errorString,this,&RapidCast::errorMsg);
    QObject::connect(mSensorIn,&SensorDialog::statusString,this,&RapidCast::statusMsg);
    QObject::connect(ui->btn_Refresh,&QPushButton::clicked,this,&RapidCast::majInfoIn);
    QObject::connect(ui->btn_Connect,&QPushButton::clicked,this,&RapidCast::clickOnConnect);
    //QObject::connect(mSensorIn,&SensorDialog::dataReceived,this,&RapidCast::readData);
    QObject::connect(ui->btn_Clear,&QPushButton::clicked,ui->te_term,&QPlainTextEdit::clear);
    QObject::connect(ui->btn_send,&QPushButton::clicked,this,&RapidCast::clickOnSend);
    QObject::connect(ui->le_output,&QLineEdit::returnPressed,this,&RapidCast::clickOnSend);
    QObject::connect(ui->btn_sleep,&QPushButton::clicked,this,&RapidCast::clickOnSleep);
    QObject::connect(ui->btn_WakeUp,&QPushButton::clicked,this,&RapidCast::clickOnWakeUp);
    QObject::connect(ui->btn_ListAll,&QPushButton::clicked,this,&RapidCast::clickOnListAllFiles);
    QObject::connect(ui->btn_ListToday,&QPushButton::clicked,this,&RapidCast::clickOnTodayFiles);
    QObject::connect(ui->btn_ListYesterday,&QPushButton::clicked,this,&RapidCast::clickOnYesterdayFiles);
    QObject::connect(mSensorIn,&SensorDialog::frameReceived,this,&RapidCast::readFrame);
    //  QObject::connect(mSensorIn,&SensorDialog::dataSent,this,&RapidCast::sendCommandList);
    QObject::connect(mSensorIn,&SensorDialog::dataSent,this,&RapidCast::dataSent);
    QObject::connect(ui->btn_Download,&QPushButton::clicked,this,&RapidCast::clickOnDownLoad);
    QObject::connect(mTimeout,&QTimer::timeout,this,&RapidCast::affAlive);
    QObject::connect(mTimeoutListAll,&QTimer::timeout,this,&RapidCast::timeoutDir);
    QObject::connect(mTimeoutSender,&QTimer::timeout,this,&RapidCast::sendCommandList);
    QObject::connect(mTimeoutGPS,&QTimer::timeout,this,&RapidCast::gpsTimeout);



    mSerialSettingsIn.portname=settings.value("RapidCast/PortNameIn","").toString();
    mSerialSettingsIn.baudrate=settings.value("RapidCast/BaudRateIn","230400").toString();
    mSerialSettingsIn.parity=settings.value("RapidCast/ParityIn","Aucune").toString();
    mSerialSettingsIn.databits=settings.value("RapidCast/DatabitsIn","8").toString();
    mSerialSettingsIn.stopbits=settings.value("RapidCast/StopbitsIn","1").toString();
    mSleepMode=settings.value("RapidCast/SleepMode",false).toBool();

    majInfoIn();

    ui->cb_Baudrate->setCurrentIndex(ui->cb_Baudrate->findText(mSerialSettingsIn.baudrate));
    ui->cb_Parity->setCurrentIndex(ui->cb_Parity->findText(mSerialSettingsIn.parity));
    ui->cb_Databits->setCurrentIndex(ui->cb_Databits->findText(mSerialSettingsIn.databits));
    ui->cb_Stopbits->setCurrentIndex(ui->cb_Stopbits->findText(mSerialSettingsIn.stopbits));
    ui->progressBar->hide();

    // ui->l_LedSleep->setStyleSheet("QLabel { background-color: grey; border-radius: 10px; }");
    affConnec(true);

    timeoutTrig();
}

RapidCast::~RapidCast()
{
    delete ui;
}

void RapidCast::gpsOK()
{
    mTimeoutGPS->start(200);
    ui->l_LedGPS->setStyleSheet("QLabel { background-color: green; border-radius: 10px; }");
}


void RapidCast::gpsTimeout()
{
    ui->l_LedGPS->setStyleSheet("QLabel { background-color: grey; border-radius: 10px; }");
}
void RapidCast::clickOnConnect()
{

    //affConnec(ui->btn_Connect->isChecked());
    if(ui->btn_Connect->isChecked())
    {
        initCOMInput();
    }
    else
    {
        mSensorIn->setDisconnected();
        ui->btn_Connect->setChecked(false);
        affConnec(true);
        ui->l_Status->setText(QString("%1 déconnecté").arg(mSerialSettingsIn.portname));

    }
}

void RapidCast::errorMsg(QString sMsg)
{
    qDebug()<<sMsg;
    QMessageBox::warning(this,"COM port error",sMsg);
    ui->l_Status->setText(sMsg);

}

void RapidCast::statusMsg(QString sMsg)
{
   // qDebug()<<sMsg;
    ui->l_Status->setText(sMsg);
}

void RapidCast::majInfoIn()
{
    QStringList portList;
    ui->cb_Serial->clear();

    const auto infos = QSerialPortInfo::availablePorts();

    for (const QSerialPortInfo &info : infos)
    {
        portList.append(info.portName());
        this->ui->cb_Serial->addItem(info.portName());
    }

    QStringListIterator it (portList);
    bool bFound=it.findNext(mSerialSettingsIn.portname);
    if(bFound)
    {
        ui->cb_Serial->setCurrentIndex(ui->cb_Serial->findText(mSerialSettingsIn.portname));
    }

}


void RapidCast::clickOnSend()
{
    QString sMsg=ui->le_output->text();
    if(!sMsg.isEmpty())
    {
        sendCommand(sMsg);
    }
}

void RapidCast::clickOnSleep()
{
    sendCommand("$464;1");
}

void RapidCast::clickOnWakeUp()
{
    sendCommand("$028");
}

void RapidCast::clickOnGetFirmware()
{
    sendCommand("$014");
}

void RapidCast::clickOnListAllFiles()
{
    mListAll=true;
    mOneFileItems.clear();
    mCommandList.clear();
    mMonthList.clear();
    mDaysList.clear();
    initListModel();

    mReadyToCheckDays=false;
    mMonthDone=false;
    mDaysDone=false;
    // sendCommand("$421;0");
    QString sMsg = QString("$406;\%1").arg("\\" + mParam.sInstSerial);
    mCommandList.append(sMsg);
    mCommandList.append("$400");
    //mCommandList.append("$028");

    sendCommandList();



    //sendCommand("$400");
}

void RapidCast::clickOnTodayFiles()
{
    mOneFileItems.clear();
    mCommandList.clear();
    initListModel();
    getFileListOnDate(QDate::currentDate());

}

void RapidCast::clickOnYesterdayFiles()
{

    mOneFileItems.clear();
    mCommandList.clear();
    initListModel();
    QDate currentDate=QDate::currentDate();
    currentDate=currentDate.addDays(-1);
    getFileListOnDate(currentDate);
}

void RapidCast::clickOnDownLoad()
{

    // Récupérer les lignes sélectionnées (ici, une seule ligne)
    QModelIndexList selectedRow = ui->listFiles->selectionModel()->selectedRows();
    if (!selectedRow.isEmpty()) {
        QModelIndex selectedRowIndex = selectedRow.first(); // Première (et seule) ligne sélectionnée
        int row = selectedRowIndex.row();

        // Récupérer les données de la ligne
        QString sDate = mFileListModel->item(row, 0)->text();
        QString sSize = mFileListModel->item(row, 1)->text();
        QString sFile = mFileListModel->item(row, 2)->text().section(".",0,0);

        QDate dDate=QDate::fromString(sDate.section("\t",0,0),"yyyy/MM/dd");
        QString sDayPath=dDate.toString("yyyyMM\\dd");
        QString sMsg="$406;\\"+mParam.sInstSerial+"\\"+sDayPath;


        QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
        QString dirPath=settings.value("input_dirpath").toString();
        QDir dir(dirPath);

        if(!dir.exists())
        {

            QMessageBox::warning(this, tr("SoundSpeed_Compute"),
                                 QString("The input directory: %1 doesn't exist.\n"
                                         "Please choose a valid directory").arg(dirPath),
                                 QMessageBox::Ok);
            return;
        }

        mFile=new QFile;
        mFile->setFileName(dirPath+sFile);
        // Ouvre le fichier en écriture (écrase le contenu existant)
        if (!mFile->open(QIODevice::WriteOnly | QIODevice::Text)) {
            QMessageBox::warning(this, tr("SoundSpeed_Compute"),
                                 QString("Unable to create the file : %1").arg(dirPath+sFile),
                                 QMessageBox::Ok);
            return;
        }
        else
        {
            mFilePath=dirPath+sFile;
            streamData.setDevice(mFile);
        }

        mFileSize=0;
        ui->progressBar->setRange(0,sSize.toInt());
        ui->progressBar->setValue(mFileSize);
        ui->progressBar->show();
        ui->btn_Download->hide();
        mCommandList.append(sMsg);
        mCommandList.append("$400");
        mDownloadPending=true;
        mDownloadHasStarted=false;
        sMsg="$402;"+sFile+".vp2";
        mCommandList.append(sMsg);
        mCommandList.append("$028");
        sendCommandList();


    }

}
void RapidCast::clickOnGetSerial()
{
    sendCommand("$010");
}


void RapidCast::readFrame(QString oneFrame)
{
    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");

    mParam.bAlive=true;

    ui->l_Status->setText("Received frame: "+oneFrame);

    // Déplace le curseur à la fin
    QTextCursor cursor = ui->te_term->textCursor();
    cursor.movePosition(QTextCursor::End);
    ui->te_term->setTextCursor(cursor);
    ui->te_term->insertPlainText(oneFrame);
    // Force le défilement pour que le curseur soit visible (en bas)
    ui->te_term->ensureCursorVisible();

    if(mSleepMode)
    {
        mSleepMode=false;
        ui->l_LedSleep->setStyleSheet("QLabel { background-color: green; border-radius: 10px; }");
         ui->l_ProbeStatus->setText("Probe alive");
        settings.setValue("RapidCast/SleepMode",mSleepMode);
    }
    if(oneFrame.contains(".vp2")&&!oneFrame.contains("$402")&&!mDownloadPending)

        {

            QString sPath=oneFrame.section("\t",0,0);
            QString sFile=oneFrame.section("\t",-1);
            QStandardItem *DateItem = new QStandardItem(oneFrame.section("\t",0,1));
            //DateItem->setTextAlignment(Qt::AlignCenter);
            mOneFileItems.append(DateItem);
            QStandardItem *SizeItem = new QStandardItem(oneFrame.section("\t",2,2));
            //SizeItem->setTextAlignment(Qt::AlignCenter);
            mOneFileItems.append(SizeItem);
            QStandardItem *FileItem = new QStandardItem(oneFrame.section("\t",-1).remove("\r\n"));
            //FileItem->setTextAlignment(Qt::AlignCenter);
            mOneFileItems.append(FileItem);

            fillListModel();

        }


    if(mLastCommand.contains("$464"))
    {
        if(oneFrame.contains("LOW POWER MODE"))
        {
            mSleepMode=true;
            ui->l_LedSleep->setStyleSheet("QLabel { background-color: pink; border-radius: 10px; }");
             ui->l_ProbeStatus->setText("Sleep mode");
            settings.setValue("RapidCast/SleepMode",mSleepMode);

            mLastCommand.clear();
            mAnswerReceived=true;
        }

    }

    else if(mDownloadPending)
    {
        oneFrame=oneFrame.remove("\r\n");
        if(!mDownloadHasStarted)
        {
            if(oneFrame.contains("[HEADER]"))
            {
                mDownloadHasStarted=true;
                streamData<<oneFrame+"\n";
                mFileSize+=oneFrame.count();
            }
        }
        else
        {
            if(oneFrame.contains(">$028"))
            {
                ui->progressBar->hide();
                ui->btn_Download->show();
                ui->l_Status->setText("File "+mFilePath.section("/",-1)+" downloaded");
                mDownloadPending=false;
                mFilePath=mFilePath+".vp2";
                if(QFile::exists(mFilePath))
                    QFile::remove(mFilePath);
                mFile->rename(mFilePath);
                mFile->close();
                emit fileDownloaded(mFilePath);

                mLastCommand.clear();
                mAnswerReceived=true;


            }
            else
            {

                streamData<<oneFrame+"\n";
                mFileSize+=oneFrame.count();
            }
        }
        ui->progressBar->setValue(mFileSize);

    }
    else if(mListAll)
    {
        if(!mMonthDone)
        {
            if(oneFrame.contains("<DIR>"))
            {
                oneFrame=oneFrame.remove("\r\n");
                if(oneFrame.section("\t",-1)!="."&&oneFrame.section("\t",-1)!="..")
                {
                    mMonthList.append(qMakePair(oneFrame.section("\t",-1),false));
                    // mTimeoutListAll->start(300);
                }
                mTimeoutListAll->start(300);
            }
        }
        else
        {
            if(!mDaysDone)
            {
                if(oneFrame.contains("<DIR>"))
                {
                    oneFrame=oneFrame.remove("\r\n");
                    if(oneFrame.section("\t",-1)!="."&&oneFrame.section("\t",-1)!="..")
                    {
                        QDate uneDate=QDate::fromString(oneFrame.section("\t",0,0),"yyyy/MM/dd");

                        mDaysList.append(qMakePair(uneDate.toString("yyyyMM\\")+oneFrame.section("\t",-1),false));

                    }
                    mTimeoutListAll->start(200);
                }
            }
        }

    }


    else if(oneFrame.section(",",0,0)=="$PVBC")
    { //$PVBC,00500070,69801,999.0000,999.0000,27.99,260728150959,1,002012060,69836,0000,*08

        if(oneFrame.section(",",1,1)=="00500070")
            mParam.sName="RapidPro CTD";
        else
            mParam.sName="Unknown Model";

        mParam.sLoggerSerial=oneFrame.section(",",2,2);
        mParam.dLatitude=oneFrame.section(",",3,3).toDouble();
        mParam.dLongitude=oneFrame.section(",",4,4).toDouble();
        mParam.sBattery=oneFrame.section(",",5,5).toDouble();

        mParam.dtLastFile=QDateTime::fromString(oneFrame.section(",",6,6),"yyMMddhhmmss");

        if (mParam.dtLastFile.isValid()) {
            int year = mParam.dtLastFile.date().year();
            // Si l'année parsée est 2026 mais que tu veux 1926 :
            if (year <2000) {
                mParam.dtLastFile = mParam.dtLastFile.addYears(100); // Passe à 1926
            }
        }
        mParam.sInstSerial=oneFrame.section(",",9,9);

        ui->l_InstrumentName->setText(mParam.sName);
        ui->l_SerialLogger->setText("Serial: "+mParam.sLoggerSerial);
        if(mParam.dLatitude>90)
            ui->l_Location->setText("Location: No GPS fix");
        else
            ui->l_Location->setText("Location: "+oneFrame.section(",",3,3)+" "+oneFrame.section(",",4,4));

        ui->l_Batteries->setText("Battery: "+oneFrame.section(",",5,5)+" hours");
        ui->l_LastFile->setText("Last file: "+mParam.dtLastFile.toString("dd/MM/yyyy hh:mm:ss"));
        ui->l_SerialInstrument->setText("Serial: "+mParam.sInstSerial);


    }
    mLastFrame=oneFrame;



    timeoutTrig();
}



void RapidCast::timeoutTrig()
{
    if(mParam.sInstSerial.isEmpty())
    {
        ui->gb_ListFiles->setEnabled(false);
        ui->btn_Download->setEnabled(false);
        ui->progressBar->hide();
        ui->btn_Download->show();
    }
    else
    {
        ui->gb_ListFiles->setEnabled(mParam.bAlive);
        ui->btn_Download->setEnabled(mParam.bAlive);

    }

    if(!mParam.bAlive)
    {
        mListAll=false;
        mDownloadPending=false;
        mDownloadHasStarted=false;
        mLastCommand.clear();
        mAnswerReceived=true;

    }

    if(!mSleepMode)
    {
        if(mParam.bAlive)
        {
            ui->l_LedSleep->setStyleSheet("QLabel { background-color: green; border-radius: 10px; }");
            ui->l_ProbeStatus->setText("Probe alive");

        }
        else
        {
            ui->l_LedSleep->setStyleSheet("QLabel { background-color: grey; border-radius: 10px; }");
            ui->l_ProbeStatus->setText("Probe timeout");
        }
    }

    mTimeout->start(30000);

}

void RapidCast::sendCommandList()
{

    if(!mCommandList.isEmpty())
    {
        if(mAnswerReceived)
        {
            sendCommand(mCommandList.first());

            mCommandList.removeFirst();
        }
        //mTimeoutSender->start(200);
    }

}


void RapidCast::initCOMInput()
{
    mSerialSettingsIn.portname=ui->cb_Serial->currentText();
    mSerialSettingsIn.baudrate=ui->cb_Baudrate->currentText();
    mSerialSettingsIn.parity=ui->cb_Parity->currentText();
    mSerialSettingsIn.databits=ui->cb_Databits->currentText();
    mSerialSettingsIn.stopbits=ui->cb_Stopbits->currentText();
    mSensorIn->initCOM(mSerialSettingsIn,SensorDialog::Serie,SensorDialog::Other);

    if(mSensorIn->setConnected())
    {
        ui->l_Status->setText(QString("%1 is connected : waiting for the probe").arg(mSerialSettingsIn.portname));
        affConnec(false);
        QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");

        settings.setValue("RapidCast/PortNameIn",mSerialSettingsIn.portname);
        settings.setValue("RapidCast/BaudRateIn",mSerialSettingsIn.baudrate);
        settings.setValue("RapidCast/ParityIn",mSerialSettingsIn.parity);
        settings.setValue("RapidCast/DatabitsIn",mSerialSettingsIn.databits);
        settings.setValue("RapidCast/StopbitsIn",mSerialSettingsIn.stopbits);
        settings.setValue("RapidCast/TypeInput",SensorDialog::Serie);

    }
    else
    {
        ui->l_Status->setText(QString("%1 disconnected").arg(mSerialSettingsIn.portname));
        affConnec(true);
        majInfoIn();
    }
}

void RapidCast::affConnec(bool bStatus)
{

    if(bStatus)
        ui->btn_Connect->setText("Connect");
    else
        ui->btn_Connect->setText("Disconnect");

    ui->cb_Serial->setEnabled(bStatus);
    ui->cb_Baudrate->setEnabled(bStatus);
    ui->cb_Parity->setEnabled(bStatus);
    ui->cb_Databits->setEnabled(bStatus);
    ui->cb_Stopbits->setEnabled(bStatus);
    ui->btn_Refresh->setEnabled(bStatus);
    ui->le_output->setEnabled(!bStatus);
    ui->btn_send->setEnabled(!bStatus);
    ui->gb_Commands->setEnabled(!bStatus);


}

void RapidCast::sendCommand(QString sMsg)
{
    mLastCommand=sMsg;
    /*if(sMsg.contains("$406")||sMsg.contains("$028"))
        mAnswerReceived=true;
    else
        mAnswerReceived=false;*/

    sMsg=sMsg+"\r\n";
    if(mSensorIn->sendMessage(sMsg))
    {
        mAnswerReceived=false;
        ui->te_term->appendPlainText("<<"+sMsg);
        // Déplace le curseur à la fin
        QTextCursor cursor = ui->te_term->textCursor();
        cursor.movePosition(QTextCursor::End);
        ui->te_term->setTextCursor(cursor);

        // Force le défilement pour que le curseur soit visible (en bas)
        ui->te_term->ensureCursorVisible();

    }

}

void RapidCast::affAlive()
{
    mParam.bAlive=false;
    timeoutTrig();

}

void RapidCast::initListModel()
{
    mFileListModel->clear();
    mFileListModel->setHorizontalHeaderLabels({"Date Time","File Size","File"});
}

void RapidCast::fillListModel()
{


    mFileListModel->appendRow(mOneFileItems);
    int lastRow = mFileListModel->rowCount() - 1;
    QModelIndex lastIndex = mFileListModel->index(lastRow, 0);
    ui->listFiles->scrollTo(lastIndex, QAbstractItemView::PositionAtCenter);

    mOneFileItems.clear();

}

void RapidCast::getFileListOnDate(QDate dDate)
{
    QString sDayPath=dDate.toString("yyyyMM\\dd");
    QString sMsg="$406;\\"+mParam.sInstSerial+"\\"+sDayPath;

    // mCommandList.append("$406;\\");
    // mCommandList.append("$400");
    mCommandList.append(sMsg);
    mCommandList.append("$400");
    mCommandList.append("$028");
    sendCommandList();

}

void RapidCast::checkForMonths()
{
    QString sMsg;

    if(!mMonthList.isEmpty())
    {
        QVectorIterator<QPair<QString,bool>> it(mMonthList);
        QPair<QString,bool> onePair;
        int i=0;
        bool bFinished=true;
        while (it.hasNext())
        {

            onePair=it.next();
            if(onePair.second==false)
            {
                mMonthList[i].second=true;
                break;
            }
            i++;
        }

        QVectorIterator<QPair<QString,bool>> it2(mMonthList);
        while (it2.hasNext())
        {
            if( it2.next().second==false)
            {
                bFinished=false;
            }

        }



        sMsg="$406;\\"+mParam.sInstSerial+"\\"+onePair.first;
        mCommandList.append(sMsg);
        mCommandList.append("$400");
        // mCommandList.append("$028");
        sendCommandList();

        if(bFinished)
        {
            mMonthDone=true;
            mReadyToCheckDays=true;
            mLastCommand.clear();
            mAnswerReceived=true;

        }


    }

}

void RapidCast::checkForDays()
{
    QString sMsg;

    if(!mDaysList.isEmpty())
    {
        QVectorIterator<QPair<QString,bool>> it(mDaysList);
        QPair<QString,bool> onePair;
        int i=0;
        bool bFinished=true;

        while (it.hasNext())
        {
            onePair=it.next();
            if(onePair.second==false)
            {
                mDaysList[i].second=true;

                break;
            }
            i++;
        }

        QVectorIterator<QPair<QString,bool>> it2(mDaysList);
        while (it2.hasNext())
        {
            if(it2.next().second==false)
            {
                bFinished=false;
            }

        }

        sMsg="$406;\\"+mParam.sInstSerial+"\\"+onePair.first;

        mCommandList.append(sMsg);
        mCommandList.append("$400");
        // mCommandList.append("$028");
        sendCommandList();

        if(bFinished)
        {
            mDaysDone=true;
            mListAll=false;

        }


    }
}





void RapidCast::timeoutDir()
{
    if(!mMonthDone&&!mReadyToCheckDays)
    {
        checkForMonths();
    }
    else
    {
        if(!mDaysDone)
        {
            checkForDays();
        }
    }



}




void RapidCast::dataSent(QByteArray sMsg)
{
    QString sSent=sMsg;
    qDebug()<<"CommandSent"<<sSent;
    if(sSent.contains("$406"))
    {
        mAnswerReceived=true;
    }

    if(!mCommandList.isEmpty())
        sendCommandList();
}

