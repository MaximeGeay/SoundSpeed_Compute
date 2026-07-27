#ifndef CTDDATA_H
#define CTDDATA_H

#include <QWidget>
#include <QDebug>

namespace Ui {
class ctdData;
}

class ctdData : public QWidget
{
    Q_OBJECT

public:
    explicit ctdData(QWidget *parent = nullptr);
    ~ctdData();
    struct stCTD{
        double temperature=0;
        double salinity=0;
        double conductivity=0;
        double soundSpeed=0;
        double pressure=0;
        bool dispo=false;

    };
    stCTD getDatas();
    void setDatas(stCTD datas);
    void computeDatas(stCTD *ctd);
    double getPressure();
    double getSoundSpeed();


private:
    Ui::ctdData *ui;

    double computeSalinity(stCTD *data);
    double computeSoundSpeed(stCTD *data);

    stCTD oneSample;



};

#endif // CTDDATA_H
