#ifndef GRAPHE_H
#define GRAPHE_H

#include <QWidget>
#include <QDateTime>

#include "qcustomplot.h"

namespace Ui {
class Graphe;


}

class Graphe : public QWidget
{
    Q_OBJECT

public:
    explicit Graphe(QWidget *parent = nullptr);
    ~Graphe();

    struct stSerie
    {
        QColor couleur;
        QString label;
        QCPCurve *courbe;

    };

protected:
    void resizeEvent(QResizeEvent *event) override;



public slots:

    void setData(QVector<double> TabData,QVector <double> TabPressure);
    void initGraphe(double dMin,double dMax,double pressDebut,double pressFin,QString Serie,int color);
    void setY(double dMin,double dMax);
    void setX(double dMin,double dMax);
    void replot();


private slots:
    void AfficheLabelInfo(QCPAbstractPlottable*curve, int i);
    void gestionBorneZoom (QWheelEvent* event);
    void xMinHasChanged(double oneData);
    void xMaxHasChanged(double oneData);
    void xHasChanged();
    void razEchelle();
    void clickOnPrintscreen();

private:
    Ui::Graphe *ui;
    stSerie mSerie;
    //QList<stSerie> mListSerie;
    QVector<double> convertDateToDouble(QVector<QDateTime> TabDate);
    QList<QVector <double>>convertRowToCol(QList<QVector <double>>TabIn);
    double mPressMin;
    double mPressMax;
    double mRangeMin;
    double mRangeMax;
    QCPItemText *LabelInfo;
    bool mIsInit;
    QString mImagesPath;
};

#endif // GRAPHE_H

