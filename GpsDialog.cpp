#include "GpsDialog.h"
#include "GpsInputWidget.h"

#include <QVBoxLayout>
#include <QDialogButtonBox>

GpsDialog::GpsDialog(QWidget *parent)
    : QDialog(parent)
{
    m_widget = new GpsInputWidget(this);

    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(m_widget);
    layout->addWidget(buttons);

    setLayout(layout);
}

QGeoCoordinate GpsDialog::coordinate() const
{
    return QGeoCoordinate(m_widget->latitude(),
                          m_widget->longitude());
}

QGeoCoordinate GpsDialog::getCoordinate(bool *ok,
                                        QWidget *parent,
                                        const QGeoCoordinate &initial,
                                        const QString &title)
{
    GpsDialog dialog(parent);
    dialog.setWindowTitle(title);

    if (initial.isValid())
    {
        dialog.m_widget->setLatitude(initial.latitude());
        dialog.m_widget->setLongitude(initial.longitude());
    }

    if (dialog.exec() == QDialog::Accepted)
    {
        if (ok) *ok = true;
        return dialog.coordinate();
    }
    else
    {
        if (ok) *ok = false;
        return QGeoCoordinate(); // invalide
    }
}