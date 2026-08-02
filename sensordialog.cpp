#include<QSettings>
#include<QDebug>

#include "sensordialog.h"

SensorDialog::SensorDialog()
{
    mSeriaPort=new QSerialPort;
    mUdpSocket=new QUdpSocket;


    QObject::connect(mSeriaPort,&QSerialPort::readyRead,this,&SensorDialog::readData);
    QObject::connect(mUdpSocket,&QUdpSocket::readyRead,this,&SensorDialog::readData);
}

SensorDialog::~SensorDialog()
{
    delete mSeriaPort;
    delete mUdpSocket;
}

void SensorDialog::setSensorType(SensorDialog::ConnexionType bType)
{
    mTypeConnexion=bType;

}

SensorDialog::ConnexionType SensorDialog::getSensorType()
{
    return mTypeConnexion;
}



bool SensorDialog::setConnected()
{
    bool bRes=false;
    if(mTypeConnexion==Serie)
    {
        mSeriaPort->setPortName(mSerialSettings.portname);
        if(mSerialSettings.baudrate=="4800")
            mSeriaPort->setBaudRate(QSerialPort::Baud4800);
        if(mSerialSettings.baudrate=="9600")
            mSeriaPort->setBaudRate(QSerialPort::Baud9600);
        if(mSerialSettings.baudrate=="19200")
            mSeriaPort->setBaudRate(QSerialPort::Baud19200);
        if(mSerialSettings.baudrate=="38400")
            mSeriaPort->setBaudRate(QSerialPort::Baud38400);
        if(mSerialSettings.baudrate=="115200")
            mSeriaPort->setBaudRate(QSerialPort::Baud115200);
        if(mSerialSettings.baudrate=="230400")
            mSeriaPort->setBaudRate(230400);

        if(mSerialSettings.parity=="None")
            mSeriaPort->setParity(QSerialPort::NoParity);
        if(mSerialSettings.parity=="Even")
            mSeriaPort->setParity(QSerialPort::EvenParity);
        if(mSerialSettings.parity=="None")
            mSeriaPort->setParity(QSerialPort::OddParity);
        if(mSerialSettings.parity=="Mark")
            mSeriaPort->setParity(QSerialPort::MarkParity);
        if(mSerialSettings.parity=="Space")
            mSeriaPort->setParity(QSerialPort::SpaceParity);

        if(mSerialSettings.databits=="5")
            mSeriaPort->setDataBits(QSerialPort::Data5);
        if(mSerialSettings.databits=="6")
            mSeriaPort->setDataBits(QSerialPort::Data6);
        if(mSerialSettings.databits=="7")
            mSeriaPort->setDataBits(QSerialPort::Data7);
        if(mSerialSettings.databits=="8")
            mSeriaPort->setDataBits(QSerialPort::Data8);

        if(mSerialSettings.stopbits=="1")
            mSeriaPort->setStopBits(QSerialPort::OneStop);
        if(mSerialSettings.stopbits=="1.5")
            mSeriaPort->setStopBits(QSerialPort::OneAndHalfStop);
        if(mSerialSettings.stopbits=="2")
            mSeriaPort->setStopBits(QSerialPort::TwoStop);

        bRes=mSeriaPort->open(QIODevice::ReadWrite);
        if(bRes)
        {

            emit statusString(QString("Connected to %1").arg(mSerialSettings.portname));
            mTrameEnCours="";
        }
        else
        {

            if(mSeriaPort->error()==QSerialPort::DeviceNotFoundError)
                emit errorString("Serial port unreachable");
            else {
                if(mSeriaPort->error()==QSerialPort::PermissionError)
                    emit errorString("Serial port access refused");
                else {
                    emit errorString("Unable to open the serial port");
                }
            }
        }
    }

    if(mTypeConnexion==UDP)
    {
        if(mUdpSocket->bind(QHostAddress(mIpIn),mPortUDPin,QAbstractSocket::ReuseAddressHint))
        {
            emit statusString(QString("Connected to UDP port %1").arg(mPortUDPin));
            bRes=true;
        }
        else
        {
            emit errorString(mUdpSocket->errorString());
            bRes=false;
        }
    }



    return bRes;
}

void SensorDialog::setDisconnected()
{
    if(mTypeConnexion==Serie)
        mSeriaPort->close();
    if(mTypeConnexion==UDP)
        mUdpSocket->close();
}

bool SensorDialog::isConnected()
{
    if(mTypeConnexion==Serie)
        return mSeriaPort->isOpen();

    if(mTypeConnexion==UDP)
    {

        if(mUdpSocket->state()==QUdpSocket::BoundState)
            return  true;
    }


    return false;
}

bool SensorDialog::sendMessage(QString sMessage)
{
    bool bRes=false;
    if(mTypeConnexion==Serie)
    {

        if(!isConnected())
        {
            emit errorString(QString ("Sensor not connected"));
            return false;
        }
        if(mTypeConnexion==Serie)
        {
            mDataToSend=sMessage.toLatin1();
            sendNextChar();

        }
    }
    if(mTypeConnexion==UDP)
    {


        QByteArray datagram = sMessage.toLocal8Bit();

        qint64 result=mUdpSocket->writeDatagram(datagram.data(), datagram.size(),QHostAddress(mIpOut),mPortUDPout);

        if (result==-1)
        {
            bRes=false;
            emit errorString(QString("Message not sent : %1").arg(sMessage));
            emit errorString(mUdpSocket->errorString());

        }
        else
        {
            emit errorString(QString("Message sent on the port %1 : %2").arg(mPortUDPout).arg(sMessage));
            bRes=true;

        }

    }

    return bRes;
}

bool SensorDialog::broadcastMessage(QString sMessage)
{
    bool bRes=false;

    if(!isConnected())
    {
        emit errorString(QString ("Sensor not connected"));
        return false;
    }

    if(mTypeConnexion==Serie)
    {
        qint64 result=mSeriaPort->write(sMessage.toLocal8Bit());
        if(result==-1)
        {
            emit errorString(QString("Message not sent : %1").arg(sMessage));
            emit errorString(mSeriaPort->errorString());
            bRes=false;
        }
        else
        {
            emit statusString(QString("Message sent on %1 : %2").arg(mSerialSettings.portname).arg(sMessage));
            bRes=true;
        }


    }

    if(mTypeConnexion==UDP)
    {

        QByteArray datagram = sMessage.toLocal8Bit();

        qint64 result=mUdpSocket->writeDatagram(datagram.data(), datagram.size(),QHostAddress("255.255.255.255"),mPortUDPout);

        if (result==-1)
        {
            bRes=false;
            emit errorString(QString("Message not sent : %1").arg(sMessage));
            emit errorString(mUdpSocket->errorString());

        }
        else
        {
            emit statusString(QString("Message sent on the port %1 : %2").arg(mPortUDPout).arg(sMessage));
            bRes=true;

        }

    }

    return bRes;
}

bool SensorDialog::writeData(QString sIp, int nPort, QString sData)
{
    QByteArray datagram=sData.toLocal8Bit();

    qint64 res=mUdpSocket->writeDatagram(datagram.data(), datagram.size(),QHostAddress(sIp.remove(" ")),nPort);
    if(res==-1)
    {
        emit errorString("Sentence not sent");
        return false;
    }
    else
    {
        emit statusString(QString("Sentence sent %1").arg(sData));
        return true;
    }
}

void SensorDialog::initCOM(SensorDialog::SerialSettings sSettings, SensorDialog::ConnexionType typeConnec, DialogType typeDialog)
{
    setSerialSettings(sSettings);
    mTypeConnexion=typeConnec;
    mTypeDialog =typeDialog;

}

void SensorDialog::initUDPin(QString sIp, int nPortIn, SensorDialog::ConnexionType typeConnec)
{
    mIpIn=sIp;
    mPortUDPin=nPortIn;
    mTypeConnexion=typeConnec;
}

SensorDialog::SerialSettings SensorDialog::serialSettings()
{
    return mSerialSettings;
}

void SensorDialog::setSerialSettings(SensorDialog::SerialSettings sSettings)
{
    mSerialSettings=sSettings;
}

void SensorDialog::sendNextChar()
{
    if (mIndex < mDataToSend.size()) {
        QByteArray byteToSend;
        byteToSend.append(mDataToSend[mIndex]);
        mSeriaPort->write(byteToSend);

        mIndex++;

        // Planifier l'envoi du prochain caractère dans 100 ms
        QTimer::singleShot(100, this, &SensorDialog::sendNextChar);
    } else {
        mIndex=0;
        emit dataSent(mDataToSend);


    }
}


void SensorDialog::readData()
{

    if(mTypeConnexion==Serie)
    {
        if(mTypeDialog==SensorDialog::Other)
        {
        // Lire toutes les données disponibles
        QByteArray data = mSeriaPort->readAll();

        // Ajouter les données au buffer
        mTrameEnCours += QString::fromUtf8(data);

        // Découper le buffer par fin de ligne (\n ou \r\n)
        QStringList lines = mTrameEnCours.split('\n', Qt::SkipEmptyParts);

        // Si le buffer ne se termine pas par \n, garder la dernière partie incomplète
        if (!mTrameEnCours.endsWith('\n')&&!lines.isEmpty()) {
            mTrameEnCours = lines.takeLast(); // Garder la dernière ligne incomplète
        } else {

            mTrameEnCours.clear(); // Vider le buffer si tout est traité
        }

        // Traiter chaque ligne complète
        for (const QString &line : lines) {
            QString cleanLine = line.trimmed(); // Supprimer les espaces et \r résiduels
            if (!cleanLine.isEmpty()) {
               // qDebug() << "Ligne reçue :" << cleanLine;
                emit frameReceived(cleanLine+"\r\n");
                // Traiter la ligne ici (ex: émettre un signal, analyser, etc.)
            }
        }
    }
        if(mTypeDialog==SensorDialog::NMEA)
        {
            QByteArray cBuf;

            for(int i=0;i<mSeriaPort->bytesAvailable();i++)
            {
                cBuf=mSeriaPort->read(1);

                if(cBuf=="$")
                {
                    mTrameEnCours=cBuf;
                }
                else if (cBuf=="\n") {
                    QString sTrame=mTrameEnCours+"\n";
                    emit dataReceived(sTrame);

                    mTrameEnCours="";

                }
                else
                {
                    mTrameEnCours=mTrameEnCours+cBuf;
                }
            }
        }
    }

    if(mTypeConnexion==UDP)
    {
        while (mUdpSocket->hasPendingDatagrams())
        {
            QByteArray datagram;
            datagram.resize(mUdpSocket->pendingDatagramSize());
            mUdpSocket-> readDatagram(datagram.data(),datagram.size()); // datagram.data est un char
            QString sTrame=datagram.data();  // convertion qbytearray en string
            emit dataReceived(sTrame); // transmission du signal avec la trame recu



        }
    }
}


