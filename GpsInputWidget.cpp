#include "GpsInputWidget.h"

#include <QLineEdit>
#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QIntValidator>
#include <QDoubleValidator>
#include <QtMath>

GpsInputWidget::GpsInputWidget(QWidget *parent)
    : QWidget(parent)
{
    // Latitude
    m_latDeg = new QLineEdit(this);
    m_latMin = new QLineEdit(this);
    m_latDir = new QComboBox(this);
    m_latDir->addItems({"N", "S"});

    m_latDeg->setValidator(new QIntValidator(0, 90, this));
    m_latMin->setValidator(new QDoubleValidator(0.0, 59.999, 3, this));

    // Longitude
    m_lonDeg = new QLineEdit(this);
    m_lonMin = new QLineEdit(this);
    m_lonDir = new QComboBox(this);
    m_lonDir->addItems({"E", "W"});

    m_lonDeg->setValidator(new QIntValidator(0, 180, this));
    m_lonMin->setValidator(new QDoubleValidator(0.0, 59.999, 3, this));

    // Layout
    QGridLayout *grid = new QGridLayout(this);

    grid->addWidget(new QLabel("Latitude"), 0, 0);
    grid->addWidget(m_latDeg, 0, 1);
    grid->addWidget(new QLabel("°"), 0, 2);
    grid->addWidget(m_latMin, 0, 3);
    grid->addWidget(new QLabel("'"), 0, 4);
    grid->addWidget(m_latDir, 0, 5);

    grid->addWidget(new QLabel("Longitude"), 1, 0);
    grid->addWidget(m_lonDeg, 1, 1);
    grid->addWidget(new QLabel("°"), 1, 2);
    grid->addWidget(m_lonMin, 1, 3);
    grid->addWidget(new QLabel("'"), 1, 4);
    grid->addWidget(m_lonDir, 1, 5);

    setLayout(grid);

    // Connexions
    connect(m_latDeg, &QLineEdit::editingFinished, this, &GpsInputWidget::onInputChanged);
    connect(m_latMin, &QLineEdit::editingFinished, this, &GpsInputWidget::onInputChanged);
    connect(m_lonDeg, &QLineEdit::editingFinished, this, &GpsInputWidget::onInputChanged);
    connect(m_lonMin, &QLineEdit::editingFinished, this, &GpsInputWidget::onInputChanged);
    connect(m_latDir, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GpsInputWidget::onInputChanged);
    connect(m_lonDir, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GpsInputWidget::onInputChanged);

    // Valeur par défaut (Paris)
    setLatitude(48.8566);
    setLongitude(2.3522);
}

double GpsInputWidget::degMinToDecimal(int deg, double minutes, bool negative)
{
    double val = deg + minutes / 60.0;
    return negative ? -val : val;
}

void GpsInputWidget::decimalToDegMin(double value, int &deg, double &minutes, bool &negative)
{
    negative = value < 0;
    value = std::abs(value);

    deg = static_cast<int>(value);
    minutes = (value - deg) * 60.0;
}

void GpsInputWidget::setLatitude(double lat)
{
    int d;
    double m;
    bool neg;

    decimalToDegMin(lat, d, m, neg);

    m_latDeg->setText(QString::number(d));
    m_latMin->setText(QString::number(m, 'f', 3));
    m_latDir->setCurrentText(neg ? "S" : "N");
}

void GpsInputWidget::setLongitude(double lon)
{
    int d;
    double m;
    bool neg;

    decimalToDegMin(lon, d, m, neg);

    m_lonDeg->setText(QString::number(d));
    m_lonMin->setText(QString::number(m, 'f', 3));
    m_lonDir->setCurrentText(neg ? "W" : "E");
}

double GpsInputWidget::latitude() const
{
    return degMinToDecimal(
        m_latDeg->text().toInt(),
        m_latMin->text().toDouble(),
        m_latDir->currentText() == "S");
}

double GpsInputWidget::longitude() const
{
    return degMinToDecimal(
        m_lonDeg->text().toInt(),
        m_lonMin->text().toDouble(),
        m_lonDir->currentText() == "W");
}

void GpsInputWidget::onInputChanged()
{
    emit coordinateChanged(latitude(), longitude());
}
