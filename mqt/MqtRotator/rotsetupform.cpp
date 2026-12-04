/////////////////////////////////////////////////////////////////////////////
// $Id$
//
// PROJECT NAME 		Minos Amateur Radio Control and Logging System
//                      Rig Control
// Copyright        (c) D. G. Balharrie M0DGB/G8FKH 2018 - 2025
//
//
//
//
/////////////////////////////////////////////////////////////////////////////

#include <QLineEdit>
#include <QCheckBox>
#include <QtSerialPort/QSerialPort>
#include <QtSerialPort/QSerialPortInfo>
#include <QMessageBox>
#include <QHostAddress>

#include "minosNetUtils.h"
#include "rotatorfactory.h"
#include "serialCommonData.h"

#include "rotsetupform.h"
#include "ui_rotsetupform.h"


static const char blankString[] = QT_TRANSLATE_NOOP("SettingsDialog", "N/A");



rotSetupForm::rotSetupForm(RotatorFactory* rotFactory_, srotParams* _antennaData, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::rotSetupForm),
    antennaValueChanged(false),
    antennaNameChanged(false)
    //antennaChanged(false)
{
    ui->setupUi(this);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    ui->netAddressBox->setVisible(false);
    ui->netAddressLbl->setVisible(false);
    ui->netPortBox->setVisible(false);
    ui->portLbl->setVisible(false);


    rotFactory = rotFactory_;
    antennaData = _antennaData;     // we don't use this here, it just has default settings



    fillRotatorModelInfo();
    //fillPortsInfo();
    fillPollInterValInfo();
    fillSpeedInfo();
    fillDataBitsInfo();
    fillStopBitsInfo();
    fillParityBitsInfo();
    fillHandShakeInfo();
    fillForceLinesInfo();


    networkDataEntryVisible(false);

    setKst4UdpItemsVisible(false);
    onReceiveKST4RotateToBearingsCheckBoxChecked(true);
    checkSendKST4BearingsChkBox(true);
    checkReceiveKST4RotateToBearingsChkBox(true);

    connect(ui->rotatorModelBox, QOverload<int>::of(&QComboBox::activated), this, &rotSetupForm::rotatorModelSelected);
    connect(ui->comPortBox, QOverload<int>::of(&QComboBox::activated), this, &rotSetupForm::comportSelected);
    connect(ui->comSpeedBox, QOverload<int>::of(&QComboBox::activated), this, &rotSetupForm::comDataSpeedSelected);
    connect(ui->comDataBitsBox, QOverload<int>::of(&QComboBox::activated), this, &rotSetupForm::comDataBitsSelected);
    connect(ui->comStopBitsBox, QOverload<int>::of(&QComboBox::activated), this, &rotSetupForm::comStopBitsSelected);
    connect(ui->comParityBox, QOverload<int>::of(&QComboBox::activated), this, &rotSetupForm::comParityBitsSelected);
    connect(ui->comHandShakeBox, QOverload<int>::of(&QComboBox::activated), this, &rotSetupForm::comHandshakeSelected);
    connect(ui->advancedCommsChkBox, &QCheckBox::clicked,this, &rotSetupForm::onAdvancedCommsSelected);
    connect(ui->netAddressBox, &QLineEdit::editingFinished, this, &rotSetupForm::comNetAddressSelected);
    connect(ui->netPortBox, &QLineEdit::editingFinished, this, &rotSetupForm::comNetPortNumSelected);
    connect(ui->pollInterval, QOverload<int>::of(&QComboBox::activated), this, &rotSetupForm::pollIntervalSelected);
    connect(ui->sStopOffBut, &QRadioButton::clicked, this, &rotSetupForm::sStopOffButSelected);
    connect(ui->rotInvertBut, &QRadioButton::clicked, this, &rotSetupForm::rotInvertButSelected);
    connect(ui->compassBut, &QRadioButton::clicked, this, &rotSetupForm::compassButSelected);
    connect(ui->chkOverLap, &QCheckBox::stateChanged, this, &rotSetupForm::overlapSelected);
    connect(ui->antOffset, &QLineEdit::editingFinished, this, &rotSetupForm::antennaOffSetSelected);
    connect(ui->simCW_CCWcmd, &QCheckBox::clicked, this, &rotSetupForm::simCWCCWCmdSelected);
    connect(ui->showCompDialChkBox, &QCheckBox::clicked, this, &rotSetupForm::onCompasDialVisibleChecked);
    connect(ui->enableKST4Checkbox, &QCheckBox::clicked, this, &rotSetupForm::onEnableKST4CheckboxChecked);
    connect(ui->kst4UdpNetworkAddress, &QLineEdit::editingFinished, this, &rotSetupForm::onKst4UdpNetworkAddressEdited);
    connect(ui->kst4UdpPortAddress, &QLineEdit::editingFinished, this, &rotSetupForm::onKst4UdpPortAddressEdited);


    //connect(ui->sendKST4BearingsCheckBox, &QCheckBox::clicked, this, &rotSetupForm::onSendKST4BearingsCheckBoxChecked);
    connect(ui->receiveKST4RotateToBearingsCheckBox, &QCheckBox::clicked, this, &rotSetupForm::onReceiveKST4RotateToBearingsCheckBoxChecked);
    connect(ui->showSkyScanChkBox, &QCheckBox::clicked, this, &rotSetupForm::onSkyScanTabVisibleChecked);
}


rotSetupForm::~rotSetupForm()
{
    delete ui;
}



/***************************** Rotator Models *************************/



void rotSetupForm::rotatorModelSelected()
{
    setupRotatorModel(ui->rotatorModelBox->currentText());
}



void rotSetupForm::setupRotatorModel(QString rotatorModel)
{


    int maxRot;
    int minRot;



    if (!rotatorModel.isEmpty())
    {
        antennaData->rotatorModel = rotatorModel;
        ui->rotatorModelBox->setCurrentText(antennaData->rotatorModel);
        //RotatorFactory::Rotators *rList = rotatorsList;
        RotCapabilities rotCap = rotFactory->supported_rotators()->value(antennaData->rotatorModel);
        antennaData->rotatorModelNumber = rotCap.getModelNumber();
        antennaData->rotatorManufacturer = rotCap.getRotatorManufacturer();
        antennaData->rotatorModelName = rotCap.getRotatorModelName();
        maxRot = rotCap.getMaxRot();
        minRot = rotCap.getMinRot();
        antennaData->rotatorCWEndStop = rotCap.getMaxRot();
        antennaData->rotatorCCWEndStop = rotCap.getMinRot();
        antennaData->supportCwCcwCmd = rotCap.getSupportCwCCwCmd();
        antennaData->portType = rotCap.getPortType();

        pollIntervalVisible(true);

        antennaOffSetVisible(true);

        getRotatorType(antennaData, minRot, maxRot);

        if (setEndStopType(antennaData, minRot, maxRot))
        {

            // set ui according to rotator

            //if (antennaData->endStopType == ROT_0_360)
            if (antennaData->rotType == ROT_0_360)
            {

                ui->chkOverLap->setVisible(false);
                ui->chkOverLap->setChecked(false);
                if (rotCap.getAllowSouthStopConfig())
                {
                    sStopButtonsVisible(true);
                    setCompassButVisible(false);    // can't support -180_180
                    setSStopOffButChecked(true);
                }
                else
                {
                    sStopButtonsVisible(false);
                    setSStopOffButChecked(true);
                }
            }
            else if (antennaData->rotType == ROT_0_450)
            {

                ui->chkOverLap->setVisible(true);
                ui->chkOverLap->setChecked(true);
                sStopButtonsVisible(false);
                setSStopOffButChecked(true);
            }
            else if (antennaData->rotType == ROT_NEG180_450)
            {

                ui->chkOverLap->setVisible(true);
                ui->chkOverLap->setChecked(true);
                sStopButtonsVisible(false);
                setSStopOffButChecked(true);
            }
            else if (antennaData->rotType == ROT_NEG180_540)
            {
                ui->chkOverLap->setVisible(true);
                ui->chkOverLap->setChecked(true);
                sStopButtonsVisible(false);
                setSStopOffButChecked(true);
            }

            if (antennaData->portType == RotCapConstants::PortType::network)
            {
               serialDataEntryVisible(false);
               advancedSerialDataEntryVisible(false);
               setAdvancedCommsChkBoxVisible(false);
               checkAdvancedCommsCheckBox(false);
               networkDataEntryVisible(true);
            }
            else if (antennaData->portType == RotCapConstants::PortType::serial)
            {
                serialDataEntryVisible(true);
                advancedSerialDataEntryVisible(false);
                setAdvancedCommsChkBoxVisible(true);
                checkAdvancedCommsCheckBox(false);
                networkDataEntryVisible(false);
            }
            else if (antennaData->portType == RotCapConstants::PortType::none)
            {
                serialDataEntryVisible(false);
                advancedSerialDataEntryVisible(false);
                setAdvancedCommsChkBoxVisible(false);
                checkAdvancedCommsCheckBox(false);
                networkDataEntryVisible(false);
            }


            if (antennaData->supportCwCcwCmd)
            {
                setSimCW_CCWcmdVisible(false);
                //setSimCW_CCWcmdChecked(false);
                antennaData->simCwCcwCmd = false;
            }
            else
            {
                setSimCW_CCWcmdVisible(true);
                setSimCW_CCWcmdChecked(true);
                antennaData->simCwCcwCmd = true;
            }

           if (!rotCap.getSupportStopCommand())
           {

                setSimCW_CCWcmdVisible(false);

           }



            if (rotCap.getEnableSelectDisplayDial())
            {
                setCompassDialChkBoxVisible(true);
                checkCompassDialChkBox(true);

            }
            else
            {
                setCompassDialChkBoxVisible(false);
            }

            antennaValueChanged = true;

        }


    }



}

// This gets the installed type of rotator based on max/min Rotatotion provided by the model in the library

bool rotSetupForm::getRotatorType(srotParams* antennaData, int minRot, int maxRot)
{
    if ((maxRot == COMPASS_MAX360 || maxRot == COMPASS_MAX359) && minRot == COMPASS_MIN0)
    {
        antennaData->rotType = ROT_0_360;
    }
    else if (maxRot == COMPASS_MAX450 && minRot <= COMPASS_MIN0)
    {
        antennaData->rotType = ROT_NEG180_450;
    }
    else if (maxRot == COMPASS_HALF && minRot == COMPASS_NEG_HALF)
    {
        antennaData->rotType = ROT_NEG179_180;
    }
    else if (maxRot == COMPASS_MAX540 && minRot < COMPASS_MIN0)
    {
        antennaData->rotType = ROT_NEG180_540;
    }
    else
    {
        return false;
    }

    return true;
}


// dependent upon settings this sets the rotator endStop type and max/min azimuth

bool rotSetupForm::setEndStopType(srotParams* antennaData, int minRot, int maxRot)
{
    if (antennaData->rotType == ROT_0_360)
    {

        setCompassButVisible(false);        // ROT_0_360 can't support -180_0_180

        //if (antennaData->southStopType ==  S_STOP_COMPASS_SENSOR)
        //{
        //    antennaData->max_azimuth = COMPASS_HALF;  // use a negative azimuth to help calculations
        //    antennaData->min_azimuth = -COMPASS_HALF;
        //    antennaData->endStopType = ROT_NEG179_180;
       // }
        if (antennaData->southStopType ==  S_STOPINV)
        {
            antennaData->max_azimuth = maxRot;      // for Green Heron which isn't 360
            antennaData->min_azimuth = COMPASS_MIN0;
            antennaData->endStopType = ROT_0_360;
        }
        else if (antennaData->southStopType == S_STOPOFF)
        {
            antennaData->max_azimuth = maxRot;
            antennaData->min_azimuth = minRot;
            antennaData->endStopType = ROT_0_360;
        }
    }
    else if (antennaData->rotType == ROT_NEG180_450)
    {
        if (antennaData->overLapFlag)
        {
            antennaData->max_azimuth = maxRot;
            antennaData->min_azimuth = COMPASS_MIN0;    // this overrides the -180 in Yaesu
            antennaData->southStopType = S_STOPOFF;
            antennaData->endStopType = ROT_0_450;
        }
        else
        {
            if (antennaData->southStopType ==  S_STOP_COMPASS_SENSOR)
            {
                antennaData->max_azimuth = COMPASS_HALF;
                antennaData->min_azimuth = COMPASS_NEG_179;
                antennaData->endStopType = ROT_NEG179_180;
            }
            else if (antennaData->southStopType ==  S_STOPINV)
            {
                antennaData->max_azimuth = COMPASS_MAX360;
                antennaData->min_azimuth = COMPASS_MIN0;
                antennaData->endStopType = ROT_0_360;
            }
            else if (antennaData->southStopType ==  S_STOPOFF)
            {
                antennaData->max_azimuth = COMPASS_MAX360;
                antennaData->min_azimuth = COMPASS_MIN0;
                antennaData->endStopType = ROT_0_360;
            }
        }
    }
    else if (antennaData->rotType == ROT_NEG180_450 )
    {

        antennaData->max_azimuth = maxRot;
        antennaData->min_azimuth = minRot;
        antennaData->rotType = ROT_NEG180_540;
        antennaData->endStopType = ROT_NEG180_540;
        antennaData->overLapFlag = true;
        antennaData->southStopType = S_STOPOFF;
    }
    else
    {
        return false;
    }

    return true;

}



QString rotSetupForm::getRotatorModel()
{
    return ui->rotatorModelBox->currentText();
}


void rotSetupForm::setRotatorModel(QString m)
{
    ui->rotatorModelBox->setCurrentIndex(ui->rotatorModelBox->findText(m));

}

/***************************** Comports *************************/



void rotSetupForm::comportSelected()
{
    if (ui->comPortBox->currentText() != antennaData->comport)
    {
        antennaData->comport = ui->comPortBox->currentText();
        antennaValueChanged = true;

    }
}

QString rotSetupForm::getComport()
{
    return ui->comPortBox->currentText();
}

void rotSetupForm::setComport(QString p)
{
    ui->comPortBox->setCurrentIndex(ui->comPortBox->findText(p));
}

/***************************** Data Speed *************************/

void rotSetupForm::comDataSpeedSelected()
{
    if (antennaData->baudrate != ui->comSpeedBox->currentText().toInt())
    {
        antennaData->baudrate = ui->comSpeedBox->currentText().toInt();
        antennaValueChanged = true;

    }
}

QString rotSetupForm::getDataSpeed()
{
    return ui->comSpeedBox->currentText();
}

void rotSetupForm::setDataSpeed(QString d)
{
    ui->comSpeedBox->setCurrentIndex(ui->comSpeedBox->findText(d));
}

/***************************** Data Bits *************************/



void rotSetupForm::comDataBitsSelected()
{
    if (ui->comDataBitsBox->currentText().toInt() !=antennaData->databits)
    {
        antennaData->databits = ui->comDataBitsBox->currentText().toInt();
        antennaValueChanged = true;
    }
}

QString rotSetupForm::getDataBits()
{
    return ui->comDataBitsBox->currentText();
}

void rotSetupForm::setDataBits(QString d)
{
    ui->comDataBitsBox->setCurrentIndex(ui->comDataBitsBox->findText(d));
}

/***************************** Stop Bits *************************/

void rotSetupForm::comStopBitsSelected()
{
    if (antennaData->stopbits != ui->comStopBitsBox->currentText().toInt())
    {
        antennaData->stopbits = ui->comStopBitsBox->currentText().toInt();
        antennaValueChanged = true;

    }
}

QString rotSetupForm::getStopBits()
{
    return ui->comStopBitsBox->currentText();
}

void rotSetupForm::setStopBits(QString stop)
{
    ui->comStopBitsBox->setCurrentIndex(ui->comStopBitsBox->findText(stop));
}

/***************************** Parity Bits *************************/

void rotSetupForm::comParityBitsSelected()
{
/*
    if (antennaData->parity != rotator->getSerialParityCode(ui->comParityBox->currentIndex()))
    {
        antennaData->parity = rotator->getSerialParityCode(ui->comParityBox->currentIndex());
        antennaValueChanged = true;

    }
   */
}

void rotSetupForm::setParityBits(int b)
{
    ui->comParityBox->setCurrentIndex(b);
}

/***************************** Handshake *************************/

void rotSetupForm::comHandshakeSelected()
{
/*
    if (antennaData->handshake != rotator->getSerialHandshakeCode(ui->comHandShakeBox->currentIndex()))
    {
        antennaData->handshake = rotator->getSerialHandshakeCode(ui->comHandShakeBox->currentIndex());
        antennaValueChanged = true;

    }
    */
}

QString rotSetupForm::getHandshake()
{
    return ui->comHandShakeBox->currentText();
}

void rotSetupForm::setHandshake(int h)
{
    ui->comHandShakeBox->setCurrentIndex(h);
}


/***************************** Network Address *************************/

void rotSetupForm::comNetAddressSelected()
{


    QString savedAddress = antennaData->networkAdd;
    bool addressChanged = false;

    bool addressOk = processNetAddress(ui->netAddressBox, savedAddress, addressChanged, true);

    if (addressChanged)
    {
        if (addressOk)
        {
            antennaData->networkAdd = ui->netAddressBox->text().trimmed();
            antennaValueChanged = true;
        }
        else
        {
            QMessageBox messageBox;
            QString msg = tr("Invalid Network Address %1").arg( ui->netAddressBox->text());
            messageBox.critical(this, tr("Network Address Entry Error"), msg);
            ui->netAddressBox->setFocus();
        }
    }


}

QString rotSetupForm::getNetAddress()
{
    return ui->netAddressBox->text();
}

void rotSetupForm::setNetAddress(QString netAdd)
{
    ui->netAddressBox->setText(netAdd);
}
/***************************** Network Port *************************/

void rotSetupForm::comNetPortNumSelected()
{
    if (antennaData->networkPort != ui->netPortBox->text())
    {
        if (ui->netPortBox->text().toInt() >= 1 && ui->netPortBox->text().toInt() <= 65535)
        {
            antennaData->networkPort = ui->netPortBox->text();
            antennaValueChanged = true;
        }
        else
        {
            QMessageBox messageBox;
            QString msg = tr("Invalid Network Port Number %1").arg( ui->netPortBox->text());
            messageBox.critical(this, tr("Network Port Number out of range"), msg);
            ui->netPortBox->setFocus();
        }

    }

}

QString rotSetupForm::getNetPortNum()
{
    return ui->netPortBox->text();
}

void rotSetupForm::setNetPortNum(QString p)
{
    ui->netPortBox->setText(p);
}



/***************************** Poll Interval *************************/

void rotSetupForm::pollIntervalSelected()
{
    if (antennaData->pollInterval != ui->pollInterval->currentText())
    {
        antennaData->pollInterval = ui->pollInterval->currentText();
        antennaValueChanged = true;

    }
}

QString rotSetupForm:: getPollInterval()
{
    return ui->pollInterval->currentText();
}

void rotSetupForm::setPollInterval(QString i)
{
    ui->pollInterval->setCurrentIndex(ui->pollInterval->findText(i));
}

void rotSetupForm::pollIntervalVisible(bool s)
{
    ui->pollInterval->setVisible(s);
    ui->intervallbl->setVisible(s);
}

/***************************** South Stop Off Selected *************************/

void rotSetupForm::sStopOffButSelected()
{


    antennaData->southStopType = S_STOPOFF;
    antennaData->max_azimuth = COMPASS_MAX360;
    antennaData->min_azimuth = COMPASS_MIN0;
    antennaData->endStopType = ROT_0_360;

    antennaValueChanged = true;


}


bool rotSetupForm::getsStopOffBut()
{
    return ui->sStopOffBut->isChecked();
}

void rotSetupForm::setSStopOffButChecked(bool s)
{
    ui->sStopOffBut->setChecked(s);
}

void rotSetupForm::setSStopOffButVisible(bool s)
{
    ui->sStopOffBut->setVisible(s);

}


void rotSetupForm::sStopButtonsVisible(bool visible)
{
    ui->sStopFrame->setVisible(visible);
    setCompassButVisible(visible);
    setRotInvertButVisible(visible);
    setCompassButVisible(visible);

}

void rotSetupForm::setSStopButtons(southStop stopType)
{
    if (stopType == S_STOPOFF)
    {
        setSStopOffButChecked(true);
    }
    else if (stopType == S_STOPINV)
    {
        setRotInvertButChecked(true);
    }
    else if (stopType == S_STOP_COMPASS_SENSOR)
    {
        setCompassButChecked(true);
    }

}


/***************************** rotator inverted button Selected *************************/

void rotSetupForm::rotInvertButSelected()
{
//    if (!chkloadflg)
//    {

    antennaData->southStopType = S_STOPINV;
    antennaData->max_azimuth = COMPASS_MAX360;
    antennaData->min_azimuth = COMPASS_MIN0;
    antennaData->endStopType = ROT_0_360;

    antennaValueChanged = true;


//    }
}

bool rotSetupForm::getRotInvertBut()
{
    return ui->rotInvertBut->isChecked();
}

void rotSetupForm::setRotInvertButChecked(bool s)
{
    ui->rotInvertBut->setChecked(s);
}

void rotSetupForm::setRotInvertButVisible(bool s)
{
    ui->rotInvertBut->setVisible(s);

}
/***************************** compass button Selected *************************/

void rotSetupForm::compassButSelected()
{

    antennaData->southStopType = S_STOP_COMPASS_SENSOR;
    antennaData->max_azimuth = COMPASS_HALF;
    antennaData->min_azimuth = COMPASS_NEG_179;
    antennaData->endStopType = ROT_NEG179_180;

    antennaValueChanged = true;


}



bool rotSetupForm::getCompassBut()
{
    return ui->compassBut->isChecked();
}

void rotSetupForm::setCompassButChecked(bool s)
{
    ui->compassBut->setChecked(s);
}

void rotSetupForm::setCompassButVisible(bool s)
{
    ui->compassBut->setVisible(s);

}

/***************************** Check Overrun *************************/

void rotSetupForm::overlapSelected()
{

        antennaData->overLapFlag = ui->chkOverLap->isChecked();

        setOverlapEndStop(antennaData, antennaData->overLapFlag);

        antennaValueChanged = true;


}


void rotSetupForm::setOverlapEndStop(srotParams* antennaData, bool overLapState)
{


    if (overLapState)
    {
        if (antennaData->rotType == ROT_NEG180_450)
        {
            antennaData->max_azimuth = antennaData->rotatorCWEndStop;
            antennaData->min_azimuth = COMPASS_MIN0;
            antennaData->endStopType = ROT_0_450;
            sStopButtonsVisible(false);
            setSStopOffButChecked(true);
            antennaData->southStopType = S_STOPOFF;
        }
        else if (antennaData->rotType == ROT_NEG180_540)
        {
            antennaData->max_azimuth = antennaData->rotatorCWEndStop;
            antennaData->min_azimuth =antennaData->rotatorCCWEndStop;
            antennaData->endStopType = ROT_NEG180_540;
            sStopButtonsVisible(false);
            setSStopOffButChecked(true);
            antennaData->southStopType = S_STOPOFF;

        }
        else
        {
            antennaData->max_azimuth = COMPASS_MAX360;
            antennaData->min_azimuth = COMPASS_MIN0;
            antennaData->endStopType = ROT_0_360;
            sStopButtonsVisible(false);
            setSStopOffButChecked(true);
            antennaData->southStopType = S_STOPOFF;
        }
    }
    else
    {
        if (antennaData->rotType == ROT_NEG180_450
            || antennaData->rotType == ROT_0_360
            || antennaData->rotType == ROT_NEG180_540)
        {
            antennaData->max_azimuth = COMPASS_MAX360;
            antennaData->min_azimuth = COMPASS_MIN0;
            antennaData->endStopType = ROT_0_360;

            if (antennaData->rotType == ROT_NEG180_540)
            {
               sStopButtonsVisible(false);
            }
            else
            {
                sStopButtonsVisible(true);
            }

            setSStopOffButChecked(true);
            antennaData->southStopType = S_STOPOFF;
        }
        else if (antennaData->rotType == ROT_NEG179_180)
        {
            antennaData->max_azimuth = COMPASS_HALF;
            antennaData->min_azimuth = COMPASS_NEG_HALF;
            antennaData->endStopType = ROT_NEG179_180;
            sStopButtonsVisible(true);
            setSStopOffButChecked(true);
            antennaData->southStopType = S_STOPOFF;
        }


    }
}




bool rotSetupForm::getCheckOverLap()
{
    return ui->chkOverLap->checkState();
}

void rotSetupForm::setCheckOverLap(bool s)
{
    ui->chkOverLap->setChecked(s);
}

void rotSetupForm::setOverLapFlagVisible(bool s)
{
    ui->chkOverLap->setVisible(s);

}


/*************************** Simulate CW CCW Command Check *************/


void rotSetupForm::simCWCCWCmdSelected()
{
    if (ui->simCW_CCWcmd->isChecked() != antennaData->simCwCcwCmd)
    {
        antennaData->simCwCcwCmd = ui->simCW_CCWcmd->isChecked();
    }
    antennaValueChanged = true;
}

void rotSetupForm::setSimCW_CCWcmdVisible(bool visible)
{
    ui->simCW_CCWcmd->setVisible(visible);
}

void rotSetupForm::setSimCW_CCWcmdChecked(bool checked)
{
    ui->simCW_CCWcmd->setChecked(checked);
}



/***************************** Antenna Offset *************************/

void rotSetupForm::antennaOffSetSelected()
{
    QMessageBox messageBox;

    if (ui->antOffset->text() == "")
    {
        ui->antOffset->setText("0");
    }

    int offset = ui->antOffset->text().toInt();
    if (offset < minOffset || offset > maxOffset)
    {
        ui->antOffset->setText("0");
        QString msg = tr("Value must be between %1 and %2").arg(minOffset).arg(maxOffset);
        messageBox.critical(this, tr("Antenna Offset Error"), msg);

    }
    else
    {

        if (offset  != antennaData->antennaOffset)
        {
            antennaData->antennaOffset = offset;
            antennaValueChanged = true;

        }

    }
}

QString rotSetupForm::getAntennaOffset()
{
    return ui->antOffset->text();
}

void rotSetupForm::setAntennaOffset(QString o)
{
    ui->antOffset->setText(o);
}

void rotSetupForm::antennaOffSetVisible(bool s)
{
    ui->offSetLbl->setVisible(s);
    ui->antOffset->setVisible(s);
}


/********************** KST4Contest  UDP Server **************************/


void rotSetupForm::onEnableKST4CheckboxChecked(bool selected)
{
    Q_UNUSED(selected)
    bool checked = ui->enableKST4Checkbox->isChecked();

    setKst4UdpItemsVisible(checked);

    if (antennaData->enableKST4UdpRotatorFlag != checked)
    {
        antennaData->enableKST4UdpRotatorFlag = checked;
        checkKST4ChkBox(checked);
        antennaValueChanged = true;

    }
}

void rotSetupForm::checkKST4ChkBox(bool checked)
{
    ui->enableKST4Checkbox->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}


void rotSetupForm::onSendKST4BearingsCheckBoxChecked(bool selected)
{
    Q_UNUSED(selected)
    bool checked = ui->sendKST4BearingsCheckBox->isChecked();
    if (antennaData->sendKST4UdpBearingsFlag != checked)
    {
        antennaData->sendKST4UdpBearingsFlag = checked;
        checkSendKST4BearingsChkBox(checked);
        antennaValueChanged = true;

    }
}

void rotSetupForm::checkSendKST4BearingsChkBox(bool checked)
{
    ui->sendKST4BearingsCheckBox->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}


void rotSetupForm::onReceiveKST4RotateToBearingsCheckBoxChecked(bool selected)
{
    Q_UNUSED(selected)
    bool checked = ui->receiveKST4RotateToBearingsCheckBox->isChecked();
    if (antennaData->receiveKST4UdpRotateToBearingsFlag != checked)
    {
        antennaData->sendKST4UdpBearingsFlag = checked;
        checkReceiveKST4RotateToBearingsChkBox(checked);
        antennaValueChanged = true;

    }
}

void rotSetupForm::checkReceiveKST4RotateToBearingsChkBox(bool checked)
{
    ui->receiveKST4RotateToBearingsCheckBox->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}


void rotSetupForm::onKst4UdpNetworkAddressEdited()
{


    QString savedAddress = antennaData->kst4UdpNetworkAddress;
    bool addressChanged = false;

    bool addressOk = processNetAddress(ui->kst4UdpNetworkAddress, savedAddress, addressChanged, true);

    if (addressChanged)
    {
        if (addressOk)
        {
            antennaData->kst4UdpNetworkAddress = ui->kst4UdpNetworkAddress->text().trimmed();
            antennaValueChanged = true;
        }
        else
        {
            QMessageBox messageBox;
            QString msg = tr("Invalid KST4 Network Address %1").arg( ui->kst4UdpNetworkAddress->text());
            messageBox.critical(this, tr("KST4 Network Address Entry Error"), msg);
            ui->kst4UdpNetworkAddress->setFocus();
        }
    }


}

QString rotSetupForm::getKST4UpdNetAddress()
{
    return ui->kst4UdpNetworkAddress->text();
}

void rotSetupForm::setKST4UpdNetAddress(QString netAdd)
{
    ui->kst4UdpNetworkAddress->setText(netAdd);
}


void rotSetupForm::onKst4UdpPortAddressEdited()
{
    if (antennaData->kst4UdpPortNumber != ui->kst4UdpPortAddress->text())
    {
        if (ui->kst4UdpPortAddress->text().toInt() >= 1 && ui->kst4UdpPortAddress->text().toInt() <= 65535)
        {
            antennaData->kst4UdpPortNumber = ui->kst4UdpPortAddress->text();
            antennaValueChanged = true;
        }
        else
        {
            QMessageBox messageBox;
            QString msg = tr("Invalid KST4 Network Port Number %1").arg( ui->kst4UdpPortAddress->text());
            messageBox.critical(this, tr("KST4 Network Port Number out of range"), msg);
            ui->kst4UdpPortAddress->setFocus();
        }

    }

}

QString rotSetupForm::getKST4NetPortNum()
{
    return ui->kst4UdpPortAddress->text();
}

void rotSetupForm::setKST4NetPortNum(QString p)
{
    ui->kst4UdpPortAddress->setText(p);
}










void rotSetupForm::setKst4UdpItemsVisible(bool visible)
{
    ui->kst4UdpNetworkAddress->setVisible(visible);
    ui->kst4UdpNetworkAddressLabel->setVisible(visible);
    ui->kst4UdpPortAddress->setVisible(visible);
    ui->kst4UdpPortAddressLabel->setVisible(visible);
    ui->sendKST4BearingsCheckBox->setVisible(false);        // probably dont need this switch but will leave for now
    ui->receiveKST4RotateToBearingsCheckBox->setVisible(visible);

}



/*********************** Compass Dial Visible *************************/


void rotSetupForm::onCompasDialVisibleChecked(bool selected)
{
    Q_UNUSED(selected)
    bool checked = ui->showCompDialChkBox->isChecked();
    if (antennaData->showCompassDialFlag != checked)
    {
        antennaData->showCompassDialFlag = checked;
        checkCompassDialChkBox(checked);
        antennaValueChanged = true;

    }
}


void rotSetupForm::setCompassDialChkBoxVisible(bool s)
{
    ui->showCompDialChkBox->setVisible(s);
}

void rotSetupForm::checkCompassDialChkBox(bool checked)
{
    ui->showCompDialChkBox->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}

/*********************** SkyScan Tab Visible *************************/

void rotSetupForm::onSkyScanTabVisibleChecked(bool selected)
{
    Q_UNUSED(selected)
    bool checked = ui->showSkyScanChkBox->isChecked();
    if (antennaData->showSkyScanFlag != checked)
    {
        antennaData->showSkyScanFlag = checked;
        checkSkyScanChkBox(checked);
        antennaValueChanged = true;

    }
}


void rotSetupForm::setSkyScanTabChkBoxVisible(bool s)
{
    ui->showSkyScanChkBox->setVisible(s);
}

void rotSetupForm::checkSkyScanChkBox(bool checked)
{
    ui->showSkyScanChkBox->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}


/*************************** Serial Data Entry Visible ***************/

void rotSetupForm::serialDataEntryVisible(bool v)
{
    ui->comPortBox->setVisible(v);
    ui->comportLbl->setVisible(v);
    ui->comSpeedBox->setVisible(v);
    ui->speedLbl->setVisible(v);

}


/********************* Advanced Comms CheckBox *******************/

void rotSetupForm::onAdvancedCommsSelected(bool selected)
{
    Q_UNUSED(selected)
    bool checked = ui->advancedCommsChkBox->isChecked();
    if (antennaData->advancedCommsFlag != checked)
    {
        antennaData->advancedCommsFlag = checked;
        advancedSerialDataEntryVisible(checked);
        antennaValueChanged = true;

    }
}

void rotSetupForm::setAdvancedCommsFlag(bool state)
{
    antennaData->advancedCommsFlag = state;
}

void rotSetupForm::setAdvancedCommsChkBoxVisible(bool visible)
{
    ui->advancedCommsChkBox->setVisible(visible);
}


void rotSetupForm::advancedSerialDataEntryVisible(bool v)
{
    ui->comDataBitsBox->setVisible(v);
    ui->dBitsLbl->setVisible(v);
    ui->comStopBitsBox->setVisible(v);
    ui->stopLbl->setVisible(v);
    ui->comParityBox->setVisible(v);
    ui->parityLbl->setVisible(v);
    ui->comHandShakeBox->setVisible(v);
    ui->handLbl->setVisible(v);
    ui->forceDtrBox->setVisible(v);
    ui->forceDtrLbl->setVisible(v);
    ui->forceRtsBox->setVisible(v);
    ui->forceRtsLbl->setVisible(v);
}

void rotSetupForm::checkAdvancedCommsCheckBox(bool checked)
{
    ui->advancedCommsChkBox->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}



/*************************** Network Data Entry Visible ***************/

void rotSetupForm::networkDataEntryVisible(bool v)
{
    ui->netAddressBox->setVisible(v);
    ui->netAddressLbl->setVisible(v);
    ui->netPortBox->setVisible(v);
    ui->portLbl->setVisible(v);
}





void rotSetupForm::fillRotatorModelInfo()
{
    ui->rotatorModelBox->clear();
    ui->rotatorModelBox->addItem("");   // add blank at begining
    for (auto r = rotFactory->supported_rotators()->cbegin(); r != rotFactory->supported_rotators()->cend(); ++r)
    {
        QString rotText = r.key();
        if (!rotText.contains("rotctl"))
        {
            ui->rotatorModelBox->addItem(rotText);
        }

    }


}


void rotSetupForm::fillPollInterValInfo()
{

    ui->pollInterval->clear();
    ui->pollInterval->addItems(serialCommonData::pollTimeStr);
}



void rotSetupForm::fillPortsInfo()
{
    ui->comPortBox->clear();


    QString description;
    QString manufacturer;
    QString serialNumber;

    ui->comPortBox->addItem("");

    for(auto &info: QSerialPortInfo::availablePorts())
    {
        QStringList list;
        description = info.description();
        manufacturer = info.manufacturer();
#if QT_VERSION > QT_VERSION_CHECK(5, 3, 0)
        serialNumber = info.serialNumber();
#endif
        list << info.portName()
             << (!description.isEmpty() ? description : blankString)
             << (!manufacturer.isEmpty() ? manufacturer : blankString)
             << (!serialNumber.isEmpty() ? serialNumber : blankString)
             << info.systemLocation()
             << (info.vendorIdentifier() ? QString::number(info.vendorIdentifier(), 16) : blankString)
             << (info.productIdentifier() ? QString::number(info.productIdentifier(), 16) : blankString);


        ui->comPortBox->addItem(list.first(), list);
    }
}




void rotSetupForm::fillSpeedInfo()
{


    ui->comSpeedBox->clear();
    ui->comSpeedBox->addItems(serialCommonData::baudrateStr);

}

void rotSetupForm::fillDataBitsInfo()
{

    ui->comDataBitsBox->clear();
    ui->comDataBitsBox->addItems(serialCommonData::databitsStr);

}

void rotSetupForm::fillStopBitsInfo()
{

    ui->comStopBitsBox->clear();
    ui->comStopBitsBox->addItems(serialCommonData::stopbitsStr);

}



void rotSetupForm::fillParityBitsInfo()
{

    ui->comParityBox->clear();
    ui->comParityBox->addItems(serialCommonData::parityStr);


}



void rotSetupForm::fillHandShakeInfo()
{

    ui->comHandShakeBox->clear();
    ui->comHandShakeBox->addItems(serialCommonData::handshakeStr);


}

void rotSetupForm::fillForceLinesInfo()
{
    ui->forceDtrBox->clear();
    ui->forceDtrBox->addItems(serialCommonData::forceLinesStr);
    ui->forceRtsBox->clear();
    ui->forceRtsBox->addItems(serialCommonData::forceLinesStr);
}

// returns -1 if no text found
int rotSetupForm::comportAvial(QString comport)
{
    return ui->comPortBox->findText(comport);
}


/**************** Force DTR Line *************************************/

void rotSetupForm::on_forceDTRSelected()
{
    if (serialCommonData::forceLinesCodesList[ui->forceDtrBox->currentIndex()] != antennaData->forceDtr)
    {
        antennaData->forceDtr = serialCommonData::forceLinesCodesList[ui->forceDtrBox->currentIndex()];
        antennaValueChanged = true;
    }
}

void rotSetupForm::setForceDTR(int n)
{
    ui->forceDtrBox->setCurrentIndex(n);
}
/**************** Force RTS Line *************************************/

void rotSetupForm::on_forceRTSSelected()
{
    if (serialCommonData::forceLinesCodesList[ui->forceRtsBox->currentIndex()] != antennaData->forceRts)
    {
        antennaData->forceRts = serialCommonData::forceLinesCodesList[ui->forceRtsBox->currentIndex()];
        antennaValueChanged = true;
    }
}

void rotSetupForm::setForceRTSDisabled(bool state)
{
    ui->forceRtsBox->setDisabled(state);
    ui->forceRtsLbl->setDisabled(state);
}

void rotSetupForm::setForceRTS(int n)
{
    ui->forceRtsBox->setCurrentIndex(n);
}

