
#include <QSettings>
#include <QNetworkInterface>
#include <QDebug>
#include <QMessageBox>
#include <QSerialPortInfo>
#include <algorithm>
#include <QFile>
#include <QFileDialog>

#include "GpsDialog.h"
#include "positionrecord.h"
#include "ui_positionrecord.h"

PositionRecord::PositionRecord(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::PositionRecord)
{
    ui->setupUi(this);


    mSensorIn=new SensorDialog;

    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
    QObject::connect(mSensorIn,&SensorDialog::errorString,this,&PositionRecord::errorMsg);
    QObject::connect(mSensorIn,&SensorDialog::statusString,this,&PositionRecord::statusMsg);
    QObject::connect(ui->btn_Refresh,&QPushButton::clicked,this,&PositionRecord::majInfoIn);;
    QObject::connect(ui->btn_RefreshIp,&QPushButton::clicked,this,&PositionRecord::majIpIn);
    QObject::connect(ui->btn_Connect,&QPushButton::clicked,this,&PositionRecord::clickOnConnect);
    QObject::connect(mSensorIn,&SensorDialog::dataReceived,this,&PositionRecord::readData);
    QObject::connect(ui->rb_Serie,&QRadioButton::toggled,this,&PositionRecord::setInputChoice);
    QObject::connect(ui->cb_Relocate,&QCheckBox::toggled,this,&PositionRecord::checkOnRelocate);
    QObject::connect(ui->btn_relocate,&QPushButton::clicked,this,&PositionRecord::clickOnRelocateFile);

    mSerialSettingsIn.portname=settings.value("Position/PortNameIn","").toString();
    mSerialSettingsIn.baudrate=settings.value("Position/BaudRateIn","9600").toString();
    mSerialSettingsIn.parity=settings.value("Position/ParityIn","Aucune").toString();
    mSerialSettingsIn.databits=settings.value("Position/DatabitsIn","8").toString();
    mSerialSettingsIn.stopbits=settings.value("Position/StopbitsIn","1").toString();

    mIpIn=settings.value("Position/IpIn","127.0.0.1").toString();
    mPortIn=settings.value("Position/PortIn",10110).toInt();

    mLastGPS.setLatitude(settings.value("Position/LastLatitude",0).toDouble());
    mLastGPS.setLongitude(settings.value("Position/LastLongitude",0).toDouble());

    if(settings.value("Position/NMEA_Type").toString()=="RMC")
        ui->rb_RMC->setChecked(true);
    else if(settings.value("Position/NMEA_Type").toString()=="GGA")
        ui->rb_GGA->setChecked(true);

    majInfoIn();
    majIpIn();
    bool bChoice=settings.value("Position/TypeInput",0).toBool();

    if(bChoice)
    {
        mTypeInput=SensorDialog::UDP;
        ui->rb_UDP->setChecked(true);
        ui->rb_Serie->setChecked(false);
    }
    else
    {
        mTypeInput=SensorDialog::Serie;
        ui->rb_Serie->setChecked(true);
        ui->rb_UDP->setChecked(false);
    }
    setInputChoice(!bChoice);


    ui->cb_Baudrate->setCurrentIndex(ui->cb_Baudrate->findText(mSerialSettingsIn.baudrate));
    ui->cb_Parity->setCurrentIndex(ui->cb_Parity->findText(mSerialSettingsIn.parity));
    ui->cb_Databits->setCurrentIndex(ui->cb_Databits->findText(mSerialSettingsIn.databits));
    ui->cb_Stopbits->setCurrentIndex(ui->cb_Stopbits->findText(mSerialSettingsIn.stopbits));

    ui->sp_PortIn->setValue(mPortIn);
    ui->sp_Buffer->setValue(settings.value("Position/Buffer",3600).toInt());
    ui->btn_Connect->setChecked(settings.value("Position/Connect",false).toBool());
    ui->cb_Relocate->setChecked(settings.value("Position/Relocate",false).toBool());
    clickOnConnect();



}



PositionRecord::~PositionRecord()
{
    delete ui;
}

void PositionRecord::setGPSOnFile(QString filePath)
{


    if(ui->cb_Relocate->isChecked()||mRelocatedFilePressed)
    {
        QDateTime dtFile=findDateInFile(filePath);
        qDebug()<<dtFile;
        QDateTime firstDate;
        QDateTime lastDate;

        if(!mTabPosition.isEmpty())
        {
            firstDate = mTabPosition.first().first; // Première date
            lastDate = mTabPosition.last().first;  // Dernière date
        }
        else
        {
            firstDate=QDateTime::currentDateTimeUtc();
            lastDate=firstDate;
        }

        QGeoCoordinate posFile;

        if ((dtFile >= firstDate) && (dtFile<= lastDate))
        {

            posFile=getCoordinatesAt(dtFile);

            if(posFile.isValid())
            {

                bool bResLat=replacePos(filePath,"Latitude",QString::number(posFile.latitude(),'f',5));
                bool bResLong=replacePos(filePath,"Longitude",QString::number(posFile.longitude(),'f',5));
                if(bResLat+bResLong!=2)
                    QMessageBox::warning(this,"Cast relocation","Relocation failed");
                else
                    emit infos(QString("Relocation successful on file %1 at the position %2 ")
                                          .arg(filePath.section("/",-1))
                                          .arg(posFile.toString(QGeoCoordinate::DegreesMinutesWithHemisphere)));
            }


        }
        else
        {
            int ans = QMessageBox::warning(this, tr("Cast relocation"),
                                           QString("The position is not available, do you want to set coordinates manually?"),
                                           QMessageBox::Yes | QMessageBox::No);
            if(ans==QMessageBox::Yes)
            {
                bool ok;
                QGeoCoordinate coord = GpsDialog::getCoordinate(&ok,this,mLastGPS);
                if(coord.isValid())
                    posFile=coord;

                bool bResLat=replacePos(filePath,"Latitude",QString::number(posFile.latitude(),'f',5));
                bool bResLong=replacePos(filePath,"Longitude",QString::number(posFile.longitude(),'f',5));

                if(bResLat&&bResLong)
               // if(bResLat&&bResLong)
                    emit infos(QString("Relocation successful on file %1 at the position %2 ")
                                          .arg(filePath.section("/",-1))
                                          .arg(posFile.toString(QGeoCoordinate::DegreesMinutesWithHemisphere)));
                else
                    QMessageBox::warning(this,"Cast relocation","Relocation failed");

            }
            else
            {
                return;
            }

        }

    }

}

QGeoCoordinate PositionRecord::getCoordinatesAt(QDateTime dtTofind)
{

    if (mTabPosition.isEmpty()) {
        return QGeoCoordinate();
    }

    // Vérifier que le vecteur est trié (sinon, cette méthode ne fonctionne pas)
    auto it = std::lower_bound(
                mTabPosition.begin(), mTabPosition.end(), dtTofind,
                [](const QPair<QDateTime, QGeoCoordinate> &entry, const QDateTime &date) {
        return entry.first < date;
    });

    // Cas où la date cible est avant toutes les dates du vecteur
    if (it == mTabPosition.begin()) {
        return it->second;
    }

    // Cas où la date cible est après toutes les dates du vecteur
    if (it == mTabPosition.end()) {
        return (it - 1)->second;
    }

    // Comparer avec l'élément précédent et suivant
    qint64 diffPrev = qAbs((it - 1)->first.msecsTo(dtTofind));
    qint64 diffNext = qAbs(it->first.msecsTo(dtTofind));

    return (diffPrev < diffNext) ? (it - 1)->second : it->second;
}

void PositionRecord::checkOnRelocate()
{
    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
    settings.setValue("Position/Relocate",ui->cb_Relocate->isChecked());
}

void PositionRecord::clickOnRelocateFile()
{
    mRelocatedFilePressed=true;
    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
    QString dirPath=settings.value("input_path").toString();
    dirPath=dirPath.section(dirPath.section("/",-1),0);
    QString path=QFileDialog::getOpenFileName(this,tr("Select a vp2 file"),dirPath,"*.vp2");


    if(!path.isEmpty())
    {
        setGPSOnFile(path);

    }
    mRelocatedFilePressed=false;
}

void PositionRecord::readData(QString sTrame)
{
    stGPSDatas uneData;

    if(sTrame.section(",",0,0).contains("GGA")&&checkNMEAType()=="GGA")
    {
        ui->l_status->setText(sTrame);
        QString sDateHeure=sTrame.section(",",1,1).section(".",0,0)+" "+QDate::currentDate().toString("ddMMyyyy"); //La trame GGA ne contient pas la date, on prend la date du PC
        QString sLat=sTrame.section(",",2,2);
        QString sLatMin=sLat.section(".",0,0).right(2)+"."+sLat.section(".",1,1);
        QString sLatDeg= sLat.remove(sLatMin);
        QString sLatHemi=sTrame.section(",",3,3);
        QString sLatitude=QString("%1,%2,%3").arg(sLatHemi).arg(sLatDeg).arg(sLatMin);
        QString sLong=sTrame.section(",",4,4);
        QString sLongMin=sLong.section(".",0,0).right(2)+"."+sLong.section(".",1,1);
        QString sLongDeg= sLong.remove(sLongMin);
        QString sLongHemi=sTrame.section(",",5,5);
        QString sLongitude=QString("%1,%2,%3").arg(sLongHemi).arg(sLongDeg).arg(sLongMin);
        QString sSOG="0";//Non fourni par GGA
        QString sCOG="0";//Non fourni par GGA

        uneData.dateheure=QDateTime::fromString(sDateHeure,"hhmmss ddMMyyyy");

        uneData.dateheure.setTimeSpec(Qt::UTC);
        uneData.position.setLatitude(latMinToDec(sLatitude));
        uneData.position.setLongitude(longMinToDec(sLongitude));
        uneData.SOG=sSOG.toDouble();
        uneData.COG=sCOG.toDouble();
        uneData.dispo=true;

        ui->l_DateHeureGPS->setText(QString("GPS Time: %1").arg(uneData.dateheure.toString("dd/MM/yyyy hh:mm:ss")));
        ui->l_Position->setText(QString("Position: %1").arg(uneData.position.toString(QGeoCoordinate::DegreesMinutesWithHemisphere)));
        ui->l_COG->setText(QString("COG: not provided"));
        ui->l_SOG->setText(QString("SOG: not provided"));

        mLastGPS=uneData.position;
        QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
        settings.setValue("Position/LastLatitude",mLastGPS.latitude());
        settings.setValue("Position/LastLongitude",mLastGPS.longitude());

        recordPosition(uneData);
        emit gpsOK();
    }


    if(sTrame.section(",",0,0).contains("RMC")&&checkNMEAType()=="RMC")
    {
        ui->l_status->setText(sTrame);
        QString sDateHeure=sTrame.section(",",1,1).section(".",0,0)+" "+sTrame.section(",",9,9);

        QString sLat=sTrame.section(",",3,3);
        QString sLatMin=sLat.section(".",0,0).right(2)+"."+sLat.section(".",1,1);
        QString sLatDeg= sLat.remove(sLatMin);
        QString sLatHemi=sTrame.section(",",4,4);
        QString sLatitude=QString("%1,%2,%3").arg(sLatHemi).arg(sLatDeg).arg(sLatMin);
        QString sLong=sTrame.section(",",5,5);
        QString sLongMin=sLong.section(".",0,0).right(2)+"."+sLong.section(".",1,1);
        QString sLongDeg= sLong.remove(sLongMin);
        QString sLongHemi=sTrame.section(",",6,6);
        QString sLongitude=QString("%1,%2,%3").arg(sLongHemi).arg(sLongDeg).arg(sLongMin);
        QString sSOG=sTrame.section(",",7,7);
        QString sCOG=sTrame.section(",",8,8);
        uneData.dateheure=QDateTime::fromString(sDateHeure,"hhmmss ddMMyy");
        uneData.dateheure=uneData.dateheure.addYears(100);
        uneData.dateheure.setTimeSpec(Qt::UTC);
        uneData.position.setLatitude(latMinToDec(sLatitude));
        uneData.position.setLongitude(longMinToDec(sLongitude));
        uneData.SOG=sSOG.toDouble();
        uneData.COG=sCOG.toDouble();
        uneData.dispo=true;

        ui->l_DateHeureGPS->setText(QString("GPS Time: %1").arg(uneData.dateheure.toString("dd/MM/yyyy hh:mm:ss")));
        ui->l_Position->setText(QString("Position: %1").arg(uneData.position.toString()));
        ui->l_COG->setText(QString("COG: %1°").arg(QString::number(uneData.COG,'f',0)));
        ui->l_SOG->setText(QString("SOG: %1 nds").arg(QString::number(uneData.SOG,'f',1)));

        recordPosition(uneData);
        mLastGPS=uneData.position;
        QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
        settings.setValue("Position/LastLatitude",mLastGPS.latitude());
        settings.setValue("Position/LastLongitude",mLastGPS.longitude());

        emit gpsOK();


    }
}

void PositionRecord::clickOnConnect()
{
    if(ui->btn_Connect->isChecked())
    {
        ui->rb_UDP->setEnabled(false);
        ui->rb_Serie->setEnabled(false);
        ui->groupBox_UDP->setEnabled(false);
        ui->groupBox_Serie->setEnabled(false);
        if(ui->rb_Serie->isChecked())
            mTypeInput=SensorDialog::Serie;
        else
            mTypeInput=SensorDialog::UDP;

        initCOMInput();
    }
    else
    {
        mSensorIn->setDisconnected();
        ui->rb_UDP->setEnabled(true);
        ui->rb_Serie->setEnabled(true);
        ui->groupBox_UDP->setEnabled(true);
        ui->groupBox_Serie->setEnabled(true);
        affConnec(true);

        if(mTypeInput==SensorDialog::Serie)
            ui->l_status->setText(QString("%1 disconnected").arg(mSerialSettingsIn.portname));

        if(mTypeInput==SensorDialog::UDP)
            ui->l_status->setText(QString("%1:%2 disconnected").arg(mIpIn).arg(mPortIn));

    }
}

void PositionRecord::errorMsg(QString sMsg)
{
    qDebug()<<sMsg;
    QMessageBox::warning(this,"Communication error",sMsg);
    ui->l_status->setText(sMsg);
}

void PositionRecord::statusMsg(QString sMsg)
{
    //qDebug()<<sMsg;
    ui->l_status->setText(sMsg);
}

void PositionRecord::majInfoIn()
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

void PositionRecord::majIpIn()
{
    ui->cb_IpIN->clear();

    QList<QHostAddress> hostList = QNetworkInterface::allAddresses();
    QHostAddress address;
    bool bFound=0;
    QStringList sAddressList;

    QListIterator<QHostAddress> it(hostList);
    while (it.hasNext())
    {
        address=it.next();
        if(address.protocol()==QAbstractSocket::IPv4Protocol)
        {
            sAddressList.append(address.toString());
        }
    }

    ui->cb_IpIN->addItems(sAddressList);
    QStringListIterator it2 (sAddressList);
    bFound=it2.findNext(mIpIn);
    if(bFound)
    {
        ui->cb_IpIN->setCurrentIndex(ui->cb_IpIN->findText(mIpIn));
    }
}

void PositionRecord::setInputChoice(bool bChoice)
{
    //0=serie,1=udp
    if(bChoice)
        mTypeInput=SensorDialog::UDP;
    else
        mTypeInput=SensorDialog::Serie;

    ui->groupBox_Serie->setEnabled(bChoice);
    ui->groupBox_UDP->setEnabled(!bChoice);

    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
    settings.setValue("Position/TypeConnec",!bChoice);

}

void PositionRecord::initCOMInput()
{

    mSensorIn->setSensorType(mTypeInput);
    if(mTypeInput==SensorDialog::Serie)
    {
        mSerialSettingsIn.portname=ui->cb_Serial->currentText();
        mSerialSettingsIn.baudrate=ui->cb_Baudrate->currentText();
        mSerialSettingsIn.parity=ui->cb_Parity->currentText();
        mSerialSettingsIn.databits=ui->cb_Databits->currentText();
        mSerialSettingsIn.stopbits=ui->cb_Stopbits->currentText();
        mSensorIn->initCOM(mSerialSettingsIn,mTypeInput,SensorDialog::NMEA);

        if(mSensorIn->setConnected())
        {
            affConnec(false);
            QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
            settings.setValue("Position/PortNameIn",mSerialSettingsIn.portname);
            settings.setValue("Position/BaudRateIn",mSerialSettingsIn.baudrate);
            settings.setValue("Position/ParityIn",mSerialSettingsIn.parity);
            settings.setValue("Position/DatabitsIn",mSerialSettingsIn.databits);
            settings.setValue("Position/StopbitsIn",mSerialSettingsIn.stopbits);
            settings.setValue("Position/TypeInput",mTypeInput);


        }
        else
        {
            //ui->statusbar->showMessage(QString("%1 déconnecté").arg(mSerialSettingsIn.portname));
            affConnec(true);
            majInfoIn();
        }
    }
    if(mTypeInput==SensorDialog::UDP)
    {
        mIpIn=ui->cb_IpIN->currentText();
        mPortIn=ui->sp_PortIn->value();
        mSensorIn->initUDPin(mIpIn,mPortIn,mTypeInput);
        if(mSensorIn->setConnected())
        {
            //ui->statusbar->showMessage(QString("%1:%2 est connecté").arg(mIpIn).arg(mPortIn));
            affConnec(false);
            QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
            settings.setValue("Position/IpIn",mIpIn);
            settings.setValue("Position/PortIn",mPortIn);
            settings.setValue("Position/TypeInput",mTypeInput);

        }
        else
        {
            //ui->statusbar->showMessage(QString("%1:%2 déconnecté").arg(mIpIn).arg(mPortIn));
            affConnec(true);
            majIpIn();
        }

    }
}

void PositionRecord::affConnec(bool bStatus)
{

    if(bStatus)
        ui->btn_Connect->setText("Connect");
    else
        ui->btn_Connect->setText("Disconnect");

    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
    settings.setValue("Position/Connect",!bStatus);

    if(mTypeInput==SensorDialog::Serie)
    {
        ui->cb_Serial->setEnabled(bStatus);
        ui->cb_Baudrate->setEnabled(bStatus);
        ui->cb_Parity->setEnabled(bStatus);
        ui->cb_Databits->setEnabled(bStatus);
        ui->cb_Stopbits->setEnabled(bStatus);
        ui->btn_Refresh->setEnabled(bStatus);
    }

    if(mTypeInput==SensorDialog::UDP)
    {
        ui->cb_IpIN->setEnabled(bStatus);
        ui->sp_PortIn->setEnabled(bStatus);
        ui->btn_RefreshIp->setEnabled(bStatus);
    }
}

QString PositionRecord::checkNMEAType()
{
    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
    if(ui->rb_GGA->isChecked())
    {

        settings.setValue("Position/NMEA_Type","GGA");
        return "GGA";
    }
    else
    {
        settings.setValue("Position/NMEA_Type","RMC");
        return "RMC";
    }
}

double PositionRecord::latMinToDec(QString sLatitude)
{
    //format : H,DD,MM.ddddd,
    //         S,12,30.54443
    int nDeg=sLatitude.section(",",1,1).toInt();
    double dMin=sLatitude.section(",",2,2).toDouble();
    QString cHemi=sLatitude.section(",",0,0);

    double dLatDec=nDeg+(dMin/60);
    if(cHemi=="S")
        dLatDec=-dLatDec;

    return dLatDec;

}

double PositionRecord::longMinToDec(QString sLongitude)
{
    //format :H,DDD,MM.ddddd
    //        E,044,55.20103
    int nDeg=sLongitude.section(",",1,1).toInt();
    double dMin=sLongitude.section(",",2,2).toDouble();
    QString cHemi=sLongitude.section(",",0,0);

    double dLongDec=nDeg+(dMin/60);
    if(cHemi=="W")
        dLongDec=-dLongDec;

    return dLongDec;
}



void PositionRecord::recordPosition(PositionRecord::stGPSDatas uneData)
{

    int nBufferSize=ui->sp_Buffer->value();
    QSettings settings("SoundSpeed_Compute","SoundSpeed_Compute_Config");
    settings.setValue("Position/Buffer",nBufferSize);
    mTabPosition.append(qMakePair(uneData.dateheure,uneData.position));
    while(mTabPosition.size()>nBufferSize)
        mTabPosition.removeFirst();

    if(mTabPosition.size()>1)
        ui->l_currentBuffer->setText(QString("Current size: %1 sentences").arg(mTabPosition.size()));
    else
        ui->l_currentBuffer->setText(QString("Current size: %1 sentence").arg(mTabPosition.size()));
}

QDateTime PositionRecord::findDateInFile(QString filePath)
{
    QDateTime dtFile;
    // 1. Ouvrir le fichier en lecture
    QFile file(filePath);
    if (!file.open(QIODevice::ReadWrite | QIODevice::Text)) {
        qWarning() << "Impossible d'ouvrir le fichier : " << filePath;
        return dtFile;
    }

    // 2. Lire tout le contenu du fichier
    QTextStream in(&file);
    QStringList lines;
    while (!in.atEnd()) {
        lines.append(in.readLine());
    }

    // 3. Fermer le fichier pour le rouvrir en écriture
    file.close();

    // 4. Trouver et modifier la ligne commençant par "DataStartTime"
    bool lineFound = false;
    for (int i = 0; i < lines.size(); ++i) {
        if (lines[i].startsWith("DataStartTime")) {
            dtFile= QDateTime::fromString(lines[i].section("=",1,1),"yyyy/MM/dd hh:mm:ss");
            qDebug()<<QDateTime::fromString(lines[i].section("=",1,1),"yyyy/MM/dd hh:mm:ss");

            lineFound = true;
            break;
        }
    }
    qDebug()<<dtFile;
    if (!lineFound) {
        qDebug() << "Aucune ligne commençant par 'DataStartTime' trouvée.";
        emit infos(QString("Line DataStartTime not found in the file %1").arg(filePath));
        return QDateTime();
    }
    else
    {
        return dtFile;
    }
}

bool PositionRecord::replacePos(QString filePath, QString sTarget, QString sValue)
{
    // 1. Ouvrir le fichier en lecture
    QFile file(filePath);
    if (!file.open(QIODevice::ReadWrite | QIODevice::Text)) {
        qDebug() << "Impossible d'ouvrir le fichier : " << filePath;
        emit infos(QString("File %1 opening failed").arg(filePath));
        return false;
    }

    // 2. Lire tout le contenu du fichier
    QTextStream in(&file);
    QStringList lines;
    while (!in.atEnd()) {
        lines.append(in.readLine());
    }

    // 3. Fermer le fichier pour le rouvrir en écriture
    file.close();

    // 4. Trouver et modifier la ligne commençant par "DataStartTime"
    bool lineFound = false;
    for (int i = 0; i < lines.size(); ++i) {
        if (lines[i].startsWith(sTarget)) {
            lines[i] = QString("%1=%2").arg(sTarget).arg(sValue); // Remplacer par la nouvelle ligne
            lineFound = true;
            break;
        }
    }

    if (!lineFound) {
        qDebug() << "Aucune ligne commençant par 'DataStartTime' trouvée.";
         emit infos(QString("Line DataStartTime not found in the file %1").arg(filePath));
        return false;
    }

    // 5. Réécrire le contenu modifié dans le fichier
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        qDebug() << "Impossible de réécrire le fichier : " << filePath;
         emit infos(QString("File %1 writing failed").arg(filePath));
        return false;
    }

    QTextStream out(&file);
    for (const QString &line : lines) {
        out << line << "\n";
    }


    // 6. Fermer le fichier
    file.close();
    return true;

}
