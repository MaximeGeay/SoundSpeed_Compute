#include "graphe.h"
#include "ui_graphe.h"
#include <QtConcurrent>
#include <QStandardPaths>

Graphe::Graphe(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Graphe)
{
    ui->setupUi(this);

    LabelInfo=new QCPItemText(ui->GRF);
    mIsInit=false;
    QSettings settings;
    this->setGeometry(settings.value("grfGeometry",this->geometry()).toRect());
    mImagesPath=settings.value("ImagesPath","").toString();

}

Graphe::~Graphe()
{
    delete ui;
}

void Graphe::resizeEvent(QResizeEvent *event)
{
    QSettings settings;
    settings.setValue("grfGeometry",this->geometry());
}

void Graphe::setData(QVector<double> TabData, QVector<double> TabPressure)
{
   /* QList<QVector <double>> TabDataList;
    QVector<double> vdTabDate;
    QFuture<QVector<double>> futureDate = QtConcurrent::run(this,&Graphe::convertDateToDouble,TabDate);


    QFuture<QList<QVector <double>>> futureData = QtConcurrent::run(this,&Graphe::convertRowToCol,TabData);


    vdTabDate=futureDate.result();
    TabDataList=futureData.result();
     QVector<double>unVecData;
    if(TabDataList.size()==mListSerie.size())
    {
        int n=0;
        QListIterator<QVector<double>>it(TabDataList);
        while(it.hasNext())
        {
            unVecData=it.next();
            mListSerie[n].courbe->setData(vdTabDate,unVecData);
            n++;
        }
    }*/
/*
    mdtDebut=TabDate.first();
    mdtFin=TabDate.last();

    setX(mdtDebut,mdtFin);*/

    mSerie.courbe->setData(TabData,TabPressure);
}



void Graphe::initGraphe(double dMin,double dMax,double pressDebut,double pressFin,QString Serie,int color)
{

    mPressMin=pressDebut;
    mPressMax=pressFin;
    mRangeMin=dMin;
    mRangeMax=dMax;
    QList<QColor> ColorList;
    ColorList.append(Qt::blue);
    ColorList.append(Qt::red);
    ColorList.append(Qt::green);
    ColorList.append(Qt::black);
    ColorList.append(Qt::magenta);
    ColorList.append(Qt::yellow);
    ColorList.append(Qt::cyan);


    ;

        stSerie uneSerie;
        uneSerie.label=Serie;
        uneSerie.courbe=new QCPCurve(ui->GRF->xAxis, ui->GRF->yAxis);
        if(color>6)
            color=0;
        uneSerie.couleur=ColorList.at(color);
        QPen pen;
        pen.setWidth(2);
        pen.setColor(uneSerie.couleur);
        uneSerie.courbe->setPen(pen);
        uneSerie.courbe->setName(uneSerie.label);

        mSerie=uneSerie;



    this->setWindowTitle(mSerie.label);

    ui->GRF->setInteractions(QCP::iRangeDrag|QCP::iRangeZoom|QCP::iSelectPlottables);
    ui->GRF->setSelectionTolerance(20);

    ui->GRF->axisRect()->setRangeZoom(Qt::Vertical);

    ui->GRF->axisRect()->setRangeZoomAxes(ui->GRF->xAxis,ui->GRF->yAxis);
    ui->GRF->axisRect()->setRangeDragAxes(ui->GRF->xAxis,ui->GRF->yAxis);

    setY(mPressMin,mPressMax);

   /* QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
    dateTicker->setDateTimeSpec(Qt::TimeSpec::UTC);
    dateTicker->setDateTimeFormat("HH:mm:ss");
    ui->GRF->xAxis->setTicker(dateTicker);*/

    ui->GRF->yAxis->setLabel("Depth (m)");
    ui->GRF->xAxis->setLabel(mSerie.label);
    ui->GRF->legend->setVisible(true);

    setX(mRangeMin,mRangeMax);

    LabelInfo->setPositionAlignment(Qt::AlignHCenter|Qt::AlignTop);
    LabelInfo->position->setType(QCPItemPosition::ptPlotCoords);
    LabelInfo->setVisible(false);

    QObject::connect(ui->GRF,SIGNAL(plottableDoubleClick(QCPAbstractPlottable*,int,QMouseEvent*)),this,SLOT(AfficheLabelInfo(QCPAbstractPlottable*,int)));

    QObject::connect(ui->btn_RazYAxis,&QPushButton::clicked,this,&Graphe::razEchelle);
    QObject::connect(ui->GRF,&QCustomPlot::mouseWheel,this,&Graphe::gestionBorneZoom);
    QObject::connect(ui->sp_Debut, QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,&Graphe::xMinHasChanged);
    QObject::connect(ui->sp_Fin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,&Graphe::xMaxHasChanged);

    QObject::connect(ui->btn_PrintScreen,&QPushButton::clicked,this,&Graphe::clickOnPrintscreen);

    mIsInit=true;

}



void Graphe::AfficheLabelInfo(QCPAbstractPlottable *curve, int i)
{


    double dDepth=0;
    double dData=0;
    double dPosX=ui->GRF->xAxis->range().upper;
    double dPosY=ui->GRF->yAxis->range().upper;
    QString sSource;

    dDepth=curve->interface1D()->dataMainValue(i);
    dData=curve->interface1D()->dataMainKey(i);
    qDebug()<<dPosX<<dPosY<<dDepth<<dData;
    LabelInfo->position->setCoords(dData,dDepth+10);
    LabelInfo->setText(QString::number(dDepth,'f',1).rightJustified(7,' ')+"m"+"\r\n"+QString::number(dData,'f',1).rightJustified(7,' ')+"\r\n");
    LabelInfo->setVisible(true);

}

void Graphe::gestionBorneZoom(QWheelEvent *event)
{
    QCPRange range=ui->GRF->yAxis->range();
    if(range.upper>mPressMax)
        ui->GRF->yAxis->setRangeUpper(mPressMax);
    if(range.lower<mPressMin)
        ui->GRF->yAxis->setRangeLower(mPressMin);

}

void Graphe::xMinHasChanged(double oneData)
{
    ui->sp_Debut->setValue(oneData);
    xHasChanged();
}

void Graphe::xMaxHasChanged(double oneData)
{
    ui->sp_Fin->setValue(oneData);
    xHasChanged();
}

void Graphe::xHasChanged()
{
    setX(ui->sp_Debut->value(),ui->sp_Fin->value());
    this->replot();
}



void Graphe::razEchelle()
{
    if(mIsInit)
    {
        setY(mPressMin,mPressMax);
        setX(mRangeMin,mRangeMax);

        this->replot();
    }
}

void Graphe::clickOnPrintscreen()
{
    QString dirPath;
    bool bSuccess=false;
    if(mImagesPath.isEmpty())
        dirPath=QStandardPaths::standardLocations(QStandardPaths::PicturesLocation).first();
    else
        dirPath=mImagesPath;

    QString fileName=QString("%1/%2.png").arg(dirPath).arg(this->windowTitle());
    qDebug()<<dirPath;
    qDebug()<<mImagesPath;
    fileName = QFileDialog::getSaveFileName(this,tr("Enregistrer le Snapshot"),fileName, tr("Images (*.png *.jpg *bmp *pdf);;Images(*.png);;Images(*.jpg);;Images(*.bmp);;Document(*.pdf)"));
    if(!fileName.isNull())
    {
       if(fileName.section("/",-1).endsWith(".png",Qt::CaseInsensitive))
           bSuccess=ui->GRF->savePng(fileName);
       if(fileName.section("/",-1).endsWith(".jpg",Qt::CaseInsensitive))
           bSuccess=ui->GRF->saveJpg(fileName);
       if(fileName.section("/",-1).endsWith(".bmp",Qt::CaseInsensitive))
           bSuccess=ui->GRF->saveBmp(fileName);
       if(fileName.section("/",-1).endsWith(".pdf",Qt::CaseInsensitive))
           bSuccess=ui->GRF->savePdf(fileName);

       if(bSuccess)
       {
           mImagesPath=fileName.section("/",0,fileName.count("/")-1);
           QSettings settings;
           settings.setValue("ImagesPath",mImagesPath);

           QDesktopServices::openUrl(mImagesPath);
       }

    }

}


QVector<double> Graphe::convertDateToDouble(QVector<QDateTime> TabDate)
{
    QVector<double>TabNum;
    int n=0;
    QVectorIterator<QDateTime> it(TabDate);
    while(it.hasNext())
    {
        TabNum.append(it.next().toTime_t());
        n++;
    }

    return TabNum;
}

QList<QVector<double> > Graphe::convertRowToCol(QList<QVector<double> > TabIn)
{
    QList<QVector<double>> TabOut;
    QVector<double>uneLigneIn;
    QVector<double>uneLigneOut;
    int nbCol=TabIn.first().count();
    int nbLigne=TabIn.size();
    double dInit=0;
    for(int i=0;i<nbLigne;i++)
    {
        uneLigneOut.append(dInit);
    }
    for(int i=0;i<nbCol;i++)
    {
        TabOut.append(uneLigneOut);
    }

    QListIterator<QVector<double>>it(TabIn);
    for(int i=0;i<nbCol;i++)
    {
        it.toFront();
        int n=0;
        while(it.hasNext())
        {

            uneLigneIn=it.next();
            uneLigneOut[n]=uneLigneIn[i];
            TabOut[i]=uneLigneOut;
            n++;

        }
    }


    return TabOut;

}


void Graphe::setY(double dMin, double dMax)
{
    ui->GRF->yAxis->setRange(dMin,dMax);


}

void Graphe::setX(double dMin, double dMax)
{
    ui->sp_Debut->setValue(dMin);
    ui->sp_Fin->setValue(dMax);

    ui->GRF->xAxis->setRange(dMin,dMax);

}


void Graphe::replot()
{
    ui->GRF->replot();
}

