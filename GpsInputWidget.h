#ifndef GPSINPUTWIDGET_H
#define GPSINPUTWIDGET_H

#include <QWidget>

class QLineEdit;
class QComboBox;

class GpsInputWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GpsInputWidget(QWidget *parent = nullptr);

    double latitude() const;
    double longitude() const;

    void setLatitude(double lat);
    void setLongitude(double lon);

signals:
    void coordinateChanged(double lat, double lon);

private slots:
    void onInputChanged();

private:
    // Latitude
    QLineEdit *m_latDeg;
    QLineEdit *m_latMin;
    QComboBox *m_latDir;

    // Longitude
    QLineEdit *m_lonDeg;
    QLineEdit *m_lonMin;
    QComboBox *m_lonDir;

    static double degMinToDecimal(int deg, double minutes, bool negative);
    static void decimalToDegMin(double value, int &deg, double &minutes, bool &negative);
};

#endif