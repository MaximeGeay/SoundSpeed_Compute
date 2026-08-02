#ifndef SENSORDIALOG_H
#define SENSORDIALOG_H


#include <QUdpSocket>
#include <QSerialPort>
#include <QTimer>
#include <windows.h>

class SensorDialog :public QObject
{
    Q_OBJECT
public:
    enum ConnexionType{
        Serie=0x00,UDP=0x01
    };
    enum DialogType{
        NMEA=0x00,Other=0x01
    };

    struct SerialSettings{
        QString portname;
        QString baudrate;
        QString parity;
        QString databits;
        QString stopbits;

    };

    SensorDialog();
    ~SensorDialog();
    void setSensorType(ConnexionType bType);
    ConnexionType getSensorType();

    bool setConnected();
    void setDisconnected();
    bool isConnected();
    bool sendMessage(QString sMessage);
    bool broadcastMessage(QString sMessage);
    bool writeData(QString sIp,int nPort,QString sData);
    void initCOM(SensorDialog::SerialSettings sSettings, SensorDialog::ConnexionType typeConnec,SensorDialog::DialogType typeDialog);
    void initUDPin(QString sIp,int nPortIn,SensorDialog::ConnexionType typeConnec);
    SensorDialog::SerialSettings serialSettings();
    void setSerialSettings(SensorDialog::SerialSettings sSettings);
    void sendNextChar();

signals:
    void dataReceived(QString);
    void frameReceived(QString);
    void errorString(QString);
    void statusString(QString);
   // void dataSent();
    void dataSent(QByteArray);

private slots:
     void readData();
private:

    ConnexionType mTypeConnexion;
    DialogType mTypeDialog;
    QSerialPort* mSeriaPort;
    QUdpSocket* mUdpSocket;
    SensorDialog::SerialSettings mSerialSettings;
    QString mIpIn;
    QString mIpOut;
    QString mTrameEnCours;
    QString mTrameEntiere;

    QTimer mTimerNextChar;
    QByteArray mDataToSend;
    int mIndex=0;

    int mPortUDPin=0;
    int mPortUDPout=0;

};

#endif // SENSORDIALOG_H
