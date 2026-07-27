#include <cmath>
#include "ctddata.h"
#include "ui_ctddata.h"

ctdData::ctdData(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ctdData)
{
    ui->setupUi(this);

    oneSample.pressure=0;
    oneSample.salinity=0;
    oneSample.soundSpeed=0;
    oneSample.temperature=0;
    oneSample.conductivity=0;
    oneSample.dispo=false;
}

ctdData::~ctdData()
{
    delete ui;
}

void ctdData::setDatas(ctdData::stCTD datas)
{
    oneSample=datas;
    oneSample.salinity=computeSalinity(&oneSample);
    oneSample.soundSpeed=computeSoundSpeed(&oneSample);
}

ctdData::stCTD ctdData::getDatas()
{

    return oneSample;
}

void ctdData::computeDatas(ctdData::stCTD *ctd)
{

}

double ctdData::getPressure()
{
    return oneSample.pressure;
}

double ctdData::getSoundSpeed()
{
    return oneSample.soundSpeed;
}

double ctdData::computeSalinity(ctdData::stCTD *data)
{

        double T = data->temperature;     // °C
        double P = data->pressure;        // dbar
        double C = data->conductivity / 10.0; // S/m

        const double C35 = 4.2914;

        // Rapport brut
        double R = C / C35;

        // ---- Correction pression (UNESCO simplifiée) ----
        double d1 = 0.03426;
        double d2 = 0.0004464;
        double d3 = 0.4215;
        double d4 = -0.003107;

        double e1 = 2.070e-5;
        double e2 = -6.370e-10;
        double e3 = 3.989e-15;

        double Rp = 1.0 + (P * (e1 + e2*T + e3*T*T)) /
                          (1.0 + d1*T + d2*T*T + (d3 + d4*T)*R);

        // Conductivité corrigée
        double Rt = R / Rp;

        // ---- Polynôme salinité ----
        double sqrt_Rt = sqrt(Rt);
        double Rt_1_5 = Rt * sqrt_Rt;
        double Rt_2 = Rt * Rt;
        double Rt_2_5 = Rt_2 * sqrt_Rt;

        const double a0 = 0.0080;
        const double a1 = -0.1692;
        const double a2 = 25.3851;
        const double a3 = 14.0941;
        const double a4 = -7.0261;
        const double a5 = 2.7081;

        const double b0 = 0.0005;
        const double b1 = -0.0056;
        const double b2 = -0.0066;
        const double b3 = 0.0375;
        const double b4 = -0.0636;
        const double b5 = 0.0144;

        double salinite = a0
                 + a1 * sqrt_Rt
                 + a2 * Rt
                 + a3 * Rt_1_5
                 + a4 * Rt_2
                 + a5 * Rt_2_5;

        double dT = T - 15.0;

        double deltaS = dT * (b0
                           + b1 * sqrt_Rt
                           + b2 * Rt
                           + b3 * Rt_1_5
                           + b4 * Rt_2
                           + b5 * Rt_2_5);

        return salinite + deltaS;



}

double ctdData::computeSoundSpeed(ctdData::stCTD *data)
{
    //McKenzie Formula
        double T = data->temperature;
        double S = data->salinity;
        double D = data->pressure; //on admet 1dbar=1m

        double c = 1448.96 +
                   4.591 * T -
                   0.05304 * T * T +
                   0.0002374 * T * T * T +
                   1.340 * (S - 35.0) +
                   0.01630 * D +
                   0.0001675 * D * D -
                   0.007139 * T * D -
                   0.000136 * T * (S - 35.0);

        return c;

}


