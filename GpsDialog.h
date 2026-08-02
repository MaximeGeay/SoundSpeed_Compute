#ifndef GPSDIALOG_H
#define GPSDIALOG_H

#include <QDialog>
#include <QGeoCoordinate>

class GpsInputWidget;

class GpsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit GpsDialog(QWidget *parent = nullptr);

    QGeoCoordinate coordinate() const;

    static QGeoCoordinate getCoordinate(bool *ok,
                                        QWidget *parent = nullptr,
                                        const QGeoCoordinate &initial = QGeoCoordinate(),
                                        const QString &title = "Entrer position GPS");

private:
    GpsInputWidget *m_widget;
};

#endif