#include <QFileDialog>
#include <QListWidget>

#include "regsettings.h"
#include "ContestApp.h"
#include "LoggerContest.h"
#include "AdifImport.h"
#include "MinosLoggerEvents.h"
#include "contacts.h"
#include "fileutils.h"
#include "tlogcontainer.h"
#include "tsinglelogframe.h"
#include "cutils.h"
#include "BandList.h"
#include "MTrace.h"

#include "WsjtxDecodesModel.hpp"
#include "WsjtxServer.h"

#include "WsjtxFrame.h"
#include "ui_WsjtxFrame.h"
#include "wsjtxhvdecodesmodel.h"

WsjtxFrame::WsjtxFrame(TSingleLogFrame *parent) :
    MinosPanel(parent)
    , ui(new Ui::WsjtxFrame)
    , tslf(parent)
{
    ui->setupUi(this);
    ui->decodesFrame->initialise(this);
    ui->HVFrame->initialise(this);

    ui->splitter->setStretchFactor(1, 1);
    remove_client(QString());    // kill off the ratshit
    TContestApp::getContestApp() ->loggerBundle.getBoolProfile( elpWSJTX1TestEnabled, showTest );
    ui->testButton->setVisible(showTest);
    ui->replayButton->setVisible(showTest);

    connect (WsjtxServer::getWsjtxServer(), &WsjtxServer::do_log_ADIF, this, &WsjtxFrame::log_ADIF);
    connect (WsjtxServer::getWsjtxServer(), &WsjtxServer::do_add_client, this, &WsjtxFrame::add_client);
    connect (WsjtxServer::getWsjtxServer(), &WsjtxServer::do_remove_client, this, &WsjtxFrame::remove_client);
    connect (WsjtxServer::getWsjtxServer(), &WsjtxServer::do_remove_client, this, &WsjtxFrame::decodes_cleared);
    connect (WsjtxServer::getWsjtxServer(), &WsjtxServer::do_decode_added, this, &WsjtxFrame::decode_added, Qt::QueuedConnection);
    connect (WsjtxServer::getWsjtxServer(), &WsjtxServer::do_decodes_cleared, this, &WsjtxFrame::decodes_cleared);//
    connect (WsjtxServer::getWsjtxServer(), &WsjtxServer::do_update_status, this, &WsjtxFrame::update_status);

    restoreSplitters();
    connect(&MinosLoggerEvents::mle, &MinosLoggerEvents::doSplitterChanges, this, &WsjtxFrame::on_doSplitterChanges);

    int ls = 2;
    int cml = 2;
    int cmt = 0;
    int cmr = 2;
    int cmb = 0;

    adjustMargins(ui->decodeTabsFrame->layout(), ls, cml, cmt, cmr, cmb);
    adjustMargins(ui->wframe->layout(), ls, cml, cmt, cmr, cmb);
    removeFrameBoxes(ui->wframe->layout());
    ui->decodeTabs->setCurrentIndex(0);
    TContestApp::getContestApp() ->loggerBundle.getBoolProfile( elpWSJTX1Testing, testMode );
    if (!testMode)
    {
        ui->decodeTabs->setTabVisible(1, false);
    }
}
WsjtxFrame::~WsjtxFrame()
{
    delete ui;
}
void WsjtxFrame::onSetFont()
{
    ui->decodesFrame->onSetFont();
    ui->HVFrame->onSetFont();
}
void WsjtxFrame::on_halt_tx_button__clicked()
{
    trace("WsjtxFrame::on_halt_tx_button__clicked do_halt_tx");
    WsjtxServer::getWsjtxServer()->do_halt_tx(id_, false);
}

void WsjtxFrame::on_auto_off_button__clicked()
{
    trace("WsjtxFrame::on_auto_off_button__clicked disable tx clicked");
    WsjtxServer::getWsjtxServer()->do_halt_tx(id_, true);
}
void WsjtxFrame::on_clearDecodesButton_clicked()
{
    WsjtxServer::getWsjtxServer()->do_clear_decodes(id_, 2);    // 2 is "both windows"
}
void WsjtxFrame::on_clearLocalDecodesButton_clicked()
{
    decodes_cleared(id_);
}
void WsjtxFrame::setContest(BaseContestLog *c)
{
    ct = c;
    ui->decodesFrame->restoreWSJTXTableColumns();
    ui->HVFrame->restoreWSJTXHVTableColumns();
}
//void WsjtxFrame::log_qso (QString const& /*id*/, QDateTime time_off, QString const& dx_call
//                                           , QString const& dx_grid, Frequency dial_frequency, QString const& mode
//                                           , QString const& report_sent, QString const& report_received
//                                           , QString const& tx_power, QString const& comments
//                                           , QString const& name, QDateTime time_on, QString const& operator_call
//                                           , QString const& my_call, QString const& my_grid)
//{
//    BaseContestLog * cc = MinosParameters::getMinosParameters() ->getCurrentContest();
//    if (ct != cc)
//        return;
//  QList<QStandardItem *> row;
//  row << new QStandardItem {time_on.toString ("dd-MMM-yyyy hh:mm:ss")}
//  << new QStandardItem {time_off.toString ("dd-MMM-yyyy hh:mm:ss")}
//  << new QStandardItem {dx_call}
//  << new QStandardItem {dx_grid}
//  << new QStandardItem {name}
//  << new QStandardItem {frequency_MHz_string (dial_frequency)}
//  << new QStandardItem {mode}
//  << new QStandardItem {report_sent}
//  << new QStandardItem {report_received}
//  << new QStandardItem {tx_power}
//  << new QStandardItem {operator_call}
//  << new QStandardItem {my_call}
//  << new QStandardItem {my_grid}
//  << new QStandardItem {comments};
//  log_->appendRow (row);
//  log_table_view_->resizeColumnsToContents ();
//  log_table_view_->horizontalHeader ()->setStretchLastSection (true);
//  log_table_view_->scrollToBottom ();
//}
void WsjtxFrame::log_ADIF(QString const& id, QByteArray const& ADIF)
{
    id_ = id;

    if (!bandOK)
        return;

    if (ct->isReadOnly())
        return;

    trace("WsjtxFrame::log_ADIF " + QString(ADIF));

    int spoint = ct->ctList.count();

    // we will try to log the ADIF to ALL open contests; it will fail if the date/time or requency are wrong
    if (! ADIFImport::doImportADIFString(dynamic_cast<LoggerContestLog *>(ct),  ADIF ))
    {
        // failure may be because frequency or time don't match
        trace( "WsjtxFrame::log_ADIF Failed to append ADIF from " + id );
        return;
    }
    QSharedPointer<BaseContact> bct;
    for ( int i = spoint; i < ct->ctList.count(); i++ )
    {
        // do we ever get multiple QSOs in one ADIF? I don't think so...
        // not at least as sent from WSJT-X et al!
        bct = ct->pcontactAt(i);
        if (bct->loc.getLoc().isEmpty())
        {
            Callsign cs = bct->cs;
            const Locator loc = WsjtGetCallLoc(cs);
            bct->loc = loc;
            trace(QString("WsjtxFrame::log_ADIF loc for %1 is empty; filling in with %2").arg(cs.getFullCall(), loc.getLoc()));
        }
        bct->commonSave(bct);
    }
    ct->commonSave( false );
    ct->scanContest();      // after ADIF logged, could we do a single QSO scan? But this is only every few seconds
    for ( int i = spoint; i != ct->ctList.count(); i++ )
    {
        QSharedPointer<BaseContact> bct = ct->pcontactAt(i);
        MinosLoggerEvents::SendAfterLogContact(ct, bct); // after ADIF logged "last contact"
    }

    TSingleLogFrame * ctslf = LogContainer ->findContest( ct );

    ctslf->updateTrees();    // (log_ADIF complete redraw of QSO model...
    ctslf->startNextEntry();       // log_ADIF
}
void WsjtxFrame::add_client (QString const& id, QString const& /*version*/, QString const& /*revision*/)
{
    id_ = id;
}

void WsjtxFrame::remove_client (QString const& /*id*/)
{
    ui->dx_label_->clear();
    ui->rx_df_label_->clear();
    ui->tx_df_label_->clear();
    ui->report_label_->clear();
    ui->auto_off_button_->setEnabled (false);
    ui->halt_tx_button_->setEnabled (false);
    ui->de_label_->clear();
    ui->frequency_label_->clear();
    ui->specialOpMode->clear();
    ui->mode_label_->clear();
    ui->bandErrorLabel->clear();
    id_.clear();
}
void WsjtxFrame::process_decodes()
{
    if (!bandOK)
    {
        trace(QString("WsjtxFrame::process_decodes band not OK"));
        return;
    }
    ui->decodesFrame->scrollToBottom ();
    ui->HVFrame->scrollToTop ();
}
#ifdef RUBBISH
decodeMessage *WsjtxFrame::parse_tx_message(QString atline, bool fromScrape)
{
    trace("In WsjtxFrame::parse_tx_message");
    // 200425_110345    50.313 Tx FT8      0  0.0 1500 CQ G0GJV IO91

    // 200424_160138     7.048 Rx FT4    -10  0.0  817 CQ YO4NF KN44
    // 200424_160138     7.048 Rx FT4      2 -0.1 1399 AM4WARD <DL9DAJ> 73
    // 200424_160138     7.048 Rx FT4     -8  0.2 2798 CQ R9SDO LO91
    // 200424_160138     7.048 Rx FT4     -9  0.0  292 CQ ON5ZZ JO11                       ? a1
    // 200424_160145     7.048 Rx FT4      1 -0.0  504 R9SDO R2ASY +05

    // "? a1" is about a priori decodes and their possible validity

    // date-time rigfreq txrx mode s/n dt df message

    QString id = "WSJTX";
    QTime time;
    qint32 snr = 0;
    float delta_time = 0;
    quint32 delta_frequency = 0;
    QString mode;
    QString message;
    bool low_confidence = false;    // we sent it, after all

    if (fromScrape)
    {
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
        QStringList sl = atline.trimmed().split(' ', Qt::SkipEmptyParts);
#else
        QStringList sl = atline.trimmed().split(' ', QString::SkipEmptyParts);
#endif
        if (sl[2] != "Tx")
            return nullptr;

        time = QDateTime::fromString(sl[0], "yyMMdd_HHmmss").time();
        //double rigfreq = sl[1].toDouble();
        // sl[2] == Tx
        mode = sl[3];
        snr = 0;    //sl[4]
        delta_time = 0.0;   //sl[5]
        delta_frequency = sl[6].toUInt();

        for (int i = 0; i < 7; i++)
        {
            sl.removeFirst();
        }
        message = sl.join(' ');

    }
    else
    {
        message = atline;
    }
    decodeMessage dc = decoder.decode(id, eTX, time, snr, delta_time
                                    , delta_frequency, mode
                                    , message, low_confidence, true);

    trace(QString("WsjtxFrame::scrapeAllTxt - time %1 stage %2 %3")
          .arg(time.toString("HH:mm:ss"), dc.getMStage(), atline));

    currTxStage = dc.mstage;

    messages.push_back(dc);

    decodeMessage *last =  &messages.last();
    return last;
}
#endif
void WsjtxFrame::update_status (QString const& id, Frequency f, QString const& mode, QString const& dx_call
                                , QString const& report, QString const& tx_mode, bool tx_enabled
                                , bool transmitting, bool decoding, qint32 rx_df, qint32 tx_df
                                , QString const& de_call, QString const& de_grid, QString const& dx_grid
                                , bool watchdog_timeout, QString const& sub_mode, bool fast_mode, quint8 so_mode
                                , quint32 /*frequency_tolerance*/, quint32 /*tr_period*/
                                , QString const& /*configuration_name*/, QString const& tx_message)
{
    // protected contests aren't interesting
    if (!ct || ct->isReadOnly())
    {
        return;
    }

    BandList &blist = BandList::getBandList();
    QSharedPointer<BandInfo>  bi;
    double df = f;
    bandOK = blist.findBand(df, bi);
    if (bandOK)
    {
        QString cb = ct->contestBands.getValue().trimmed();
        if (ct->isHF())
        {
            cb = bi->uk;
            if (bi->getType() == HF_BANDTYPE)
            {
                ct->setCurrentBand(cb);

                MinosLoggerEvents::SendContestBandChanged(ct);
                ui->bandErrorLabel->clear();
            }
            else
            {
                QString mess = tr("<h1><b>Contest band %1 not the same as %2 band %3").arg(ct->currentBand.getValue(), id, bi->uk);
                ui->bandErrorLabel->setText(HtmlFontColour(Qt::red) + mess);
                bandOK = false;
            }
        }
        else
        {
            QSharedPointer<BandInfo>  cbi;
            bool cbandOK = blist.findBand(cb, cbi);
            if (cbandOK)
            {
                cb = cbi->uk;
            }
            if (cb != bi->uk)
            {
                QString mess = tr("<h1><b>Contest band %1 not the same as %2 band %3").arg(cb, id, bi->uk);
                ui->bandErrorLabel->setText(HtmlFontColour(Qt::red) + mess);
                bandOK = false;
            }
            else
            {
                ui->bandErrorLabel->clear();
            }
        }
    }

    // if the band is wrong, then we shouldn't be looking at it; certainly not for auto...
    // it should be going to the contest that IS on the correct band, even if it isn't
    // the current contest

    // there should NEVER be two simultaneous contest on the same band. Although Ken may test it...

    if (!bandOK)
    {
        trace(QString("WsjtxFrame::update_status: band not OK, freq is %1").arg(Frequency(df).traceStr()));
        // don't continue
        return;
    }

    if (de_call != ct->mycall.getFullCall() || de_grid.left(4) != ct->myloc.getLoc().left(4))
    {
        QString mess = tr("Call/grid does not match contest (%1/%2 %3/%4")
                           .arg(de_call, de_grid, ct->mycall.getFullCall(), ct->myloc.getLoc());
        ui->bandErrorLabel->setText(HtmlFontColour(Qt::red) + mess);
        trace(mess);
    }
    trace(QString("WsjtxFrame::update_status dx_call %1 dx_grid %2 transmitting %3 decoding %4 tx_enabled %5 tx_message %6")
              .arg(dx_call, dx_grid).arg(transmitting).arg(decoding).arg(tx_enabled).arg(tx_message));


    id_ = id;
    special_op_mode = so_mode;
    dxCall = dx_call;

    decodeMessage *lastTx = nullptr;
    if (transmitting && !currentlyTransmitting)
    {
        // transition from not transmitting to transmitting
        // so look at the message transmitted, decode it
        // and add it to the message list

        QDateTime ut = QDateTime::currentDateTimeUtc();

        decodeMessage dc = decoder.decode(id, eTX, ut.time(), 0, 0
                                        , 0, mode
                                        , tx_message, false, true);

        trace(QString("WsjtxFrame::update_status, decode TX message - stage %1, %2")
              .arg(dc.getMStage(), tx_message));

        currTxStage = dc.mstage;

        messages.push_back(dc);

        lastTx =  &messages.last();

        ui->HVFrame->setTX(lastTx);
        ui->decodesFrame->decodes_model_->add_decode ();
        ui->HVFrame->HVdecodes_model->add_decode ();
        ui->decodesFrame->scrollToBottom ();
        ui->HVFrame->scrollToTop();

        // IF transmitting (we are)
        // send toCall to logger so it can placeholder it

        tslf->setCallPlaceholder(dc.toCall.getFullCall());
        decodeStartSize++;
    }
    currentlyDecoding = decoding;
    currentlyTransmitting = transmitting;

    if (!transmitting && !tx_enabled)
    {
        currTxStage = emsNone;
        callingCall.clear();
        workingCall.clear();
        lastTx = nullptr;
    }
    else if (lastTx)
    {
        currTxStage = lastTx->mstage;
        callingCall.clear();
        workingCall.clear();
        // we transmitted in the last period
        // set calling call - if we are
        // set working call - if we are
        switch (lastTx->mstage)
        {
        case emsNone:
            // shouldn't happen... maybe from "TUNE"
            break;
        case emsCQ:
            // repliable to "from"
            // CQ K1ABC FN42
            // CQ DX K1ABC FN42
            // CQ TEST G4ABC/P IO91

            trace("WsjtxFrame::update_status Transition to NoQSOCallingCQ");
            break;
        case ems73:
            // after this may still get far end RRR or RR73
            // repliable to "from"
            // K1ABC G0XYZ 73
            // G4ABC/P PA9XYZ 73
            trace("WsjtxFrame::update_status ems73 Transition to NoQSOWaiting");
            break;
        case emsFree:
            // no calls involved
            break;

        case emsGrid:
            // grid is sl[2] is 4 fig loc
            // K1ABC G0XYZ IO91
            // G4ABC/P PA9XYZ JO22
            callingCall = dx_call;
            trace("WsjtxFrame::update_status Transition to NoQSOCallingThem");
            break;

        case emsDb:
            // db is aything else? or it may be a free text message
            // on HF we alwasy miss out grid
            //G0XYZ K1ABC –19
            //PA9XYZ 590003 IO91NP
            //qsoState = NoQSOCallingThem;
            trace("WsjtxFrame::update_status Transition to NoQSOCallingThem");
            workingCall = dx_call;
            break;
        case emsRplusDb:
            // repliable to "from" - but may have to wait for 73
            // K1ABC G0XYZ R-22
            // G4ABC/P R 570007 JO22DB
        case emsRplusGrid:
            // similar to emsRplusDb
        case emsRplusDbGrid:
        case emsDbGrid:
            workingCall = dx_call;
            break;
        case emsRRR:
            // reply-able to "from"
            // G0XYZ K1ABC RR73
            // PA9XYZ G4ABC/P RR73
            workingCall = dx_call;
            trace("WsjtxFrame::update_status emsRRR Transition to NoQSOWaiting");
            break;
        }
        trace(QString("WsjtxFrame::update_status last tx stage %1 calling <%2> working <%3>").arg(lastTx->getMStage(), callingCall, workingCall));
    }

    QColor fcolour = Qt::black;
    if (transmitting)
        fcolour = Qt::red;
    QColor dcolour = Qt::black;
    if (decoding)
        dcolour = Qt::blue;
    QColor tcolour = Qt::black;
    if (watchdog_timeout)
        tcolour = Qt::red;

    // pass to decodes model

    QString special;
    switch (special_op_mode)
    {
    case 0: special = "[Normal]"; break;
    case 1: special = "[NA VHF]"; break;
    case 2: special = "[EU VHF]"; break;
    case 3: special = "[FD]"; break;
    case 4: special = "[RTTY RU]"; break;
    case 5: special = "[WW DIGI]"; break;
    case 6: special = "[Fox]"; break;
    case 7: special = "[Hound]"; break;
    case 8: special = "[ARRL DIGI]"; break;
    default: special = "[Unknown]";
    }

    fast_mode_ = fast_mode;
    decoder.setMyCallGrid(de_call, de_grid);
    ui->decodesFrame->decodes_model_->de_call (de_call);
    ui->HVFrame->HVdecodes_model->de_call (de_call);
    ui->decodesFrame->decodes_model_->rx_df (rx_df);
    ui->HVFrame->HVdecodes_model->rx_df (rx_df);
    ui->de_label_->setText (de_call.size () >= 0 ? QString {"DE: %1%2"}.arg (de_call,
                                                   de_grid.size () ? '(' + de_grid + ')' : QString {}) : QString {});

    ui->specialOpMode->setText(special);
    static QRegularExpression qre1 {R"(ISCAT|MSK144)"};

    ui->mode_label_->setText (HtmlFontColour(dcolour) + QString {"Mode: %1%2%3%4"}
                              .arg (mode
                              ,sub_mode
                              ,fast_mode && !mode.contains (qre1) ? "fast" : ""
                              ,tx_mode.isEmpty () || tx_mode == mode ? QString() : '(' + tx_mode + ')') );


    ui->frequency_label_->setText (HtmlFontColour(fcolour) + "QRG: " + f.pretty_frequency_MHz_string());

    ui->dx_label_->setText (dx_call.size () >= 0 ? QString {"DX: %1%2"}.arg (dx_call
                                                   ,dx_grid.size () ? '(' + dx_grid + ')' : QString {}) : QString {});
    ui->rx_df_label_->setText (rx_df >= 0 ? QString {HtmlFontColour(tcolour) + "Rx: %1"}.arg (rx_df) : "");
    ui->tx_df_label_->setText (tx_df >= 0 ? QString {HtmlFontColour(tcolour) + "Tx: %1"}.arg (tx_df) : "");
    ui->report_label_->setText ("SNR: " + report);
    ui->auto_off_button_->setEnabled (tx_enabled);
    ui->halt_tx_button_->setEnabled (transmitting);

    if (decoding && !inDecode)
    {
        // transition to decoding
        // remember start of decoded messages for this period
        inDecode = true;
        decodeStartSize = messages.size();
    }
    if (inDecode && decoding == false)
    {
        // transition to not decoding
        // so look at what has been decoded

        inDecode = false;

        trace("WsjtxFrame::update_status process_decodes as leaving inDecode");
        process_decodes();
    }
    if (lastTx)
    {
        lastTx->classify(ui->decodesFrame->decodes_model_->base_call_re_);
    }
}

void WsjtxFrame::decode_added (bool is_new, QString const& id, QTime time
                               , qint32 snr, float delta_time
                               , quint32 delta_frequency, QString const& mode
                               , QString const& message, bool low_confidence
                               , bool off_air)
{
    if (!bandOK)    // but we don't know the decode band
        return;
    if (!ct || ct->isReadOnly())
        return;

    id_ = id;

    decodeMessage dc = decoder.decode(id, eRX, time, snr, delta_time
                                      , delta_frequency, mode
                                      , message, low_confidence, off_air);

    dc.classify(ui->decodesFrame->decodes_model_->base_call_re_);
    if (lastTime != dc.time)
    {
        ui->HVFrame->doTimeChange();
        lastcolour++;
        lastcolour %= 4;
        lastTime = dc.time;
    }

    dc.colourOffset = lastcolour;
    dc.oldmsg = !is_new;

    // need to make use of the decode data stack, both here and in ::data
    if (!is_new)
    {
        trace(QString("WsjtxFrame::decode_added - %1 old message %2").arg(time.toString("HH:mm:ss"), message));
        int target_row {-1};
        for (int row = 0; row < messages.size(); ++row)
        {
            decodeMessage &m = messages[row];
            if (m.id == id)
            {
                if (m.time == time
                        && m.snr == snr
                        && almost_equal( m.delta_time, delta_time, 2)
                        && m.delta_frequency == delta_frequency
                        && m.mode == mode
                        && m.low_confidence == low_confidence
                        && m.off_air == off_air
                        && m.message == message)
                {
                    return;   // message already present
                }
                if (time <= m.time)
                {
                    target_row = row; // last row with same time
                }
            }
        }
        if (target_row >= 0)
        {
            messages.insert(target_row + 1, dc);
        }
        else
            messages.push_back(dc);
    }
    else
    {
        trace(QString("WsjtxFrame::decode_added - %1 new message <%2> stage %3 points %4 snr %5").arg(time.toString("HH:mm:ss"), message, dc.getMStage()).arg(dc.points).arg(dc.snr));
        messages.push_back(dc);
    }

    ui->decodesFrame->decodes_model_->add_decode ();
    ui->HVFrame->HVdecodes_model->add_decode ();

    if (!currentlyDecoding && !currentlyTransmitting && !inDecode && is_new)
    {
        // we can get "free standing" decodes, which we should process for best/auto
        trace("WsjtxFrame::update_status process_decodes as free standing decode");
        process_decodes();
    }

}
void WsjtxFrame::decodes_cleared (QString const& client_id)
{
    // don't check for contest - clear is across all contests

    id_ = client_id;
    ui->decodesFrame->decodes_model_->clear();
    ui->HVFrame->HVdecodes_model->clear();
}
void WsjtxFrame::on_testButton_clicked()
{
// A collection of messages that we have at som etime wanted to test

//    void WsjtxServer::update_status (QString const& id, Frequency f, QString const& mode, QString const& dx_call
//                                      , QString const& report, QString const& tx_mode, bool tx_enabled
//                                      , bool transmitting, bool decoding, qint32 rx_df, qint32 tx_df
//                                      , QString const& de_call, QString const& de_grid, QString const& dx_grid
//                                      , bool watchdog_timeout, QString const& sub_mode, bool fast_mode
//                                     , quint8 special_op_mode, quint32 frequency_tolerance, quint32 tr_period
//                                     , QString const& configuration_name, QString const& tx_message)


            // update_status ("test", Frequency(144174000), "FT8", "","0", "FT8", false, false, true, 0, 0
            //                         , "G0GJV", "IO91", "JO01"
            //                         , false, "", false, 0, 0, 0, "", "");


//void WsjtxFrame::decode_added (bool is_new, QString const& id, QTime time
//       , qint32 snr, float delta_time
//       , quint32 delta_frequency, QString const& mode
//       , QString const& message, bool low_confidence
//       , bool off_air)

//19:30:14.516 WsjtxFrame::decode_added - 18:30:00 new message CQ G4FTC IO91 stage CQ points 0 snr 13
//19:30:14.580 WsjtxFrame::decode_added - 18:30:00 new message G0GJV M0GXZ IO92 stage Grid points 112 snr -24
//19:30:14.690 WsjtxFrame::decode_added - 18:30:00 new message G0GJV G8KWX IO91 stage Grid points 50 snr -15
//19:30:14.733 WsjtxFrame::decode_added - 18:30:00 new message G0GJV G3ZPB IO91 stage Grid points 50 snr -15

#ifndef TESTCODE
            QTime now = QTime::currentTime();
//            Frequency freq(144174000);
            Frequency freq(3570000);

            decode_added(true, "test", now, -14, 0, 0, "FT8", "CQ M/ZL1DRI", false, true);

            decode_added(true, "test", now, -14, 0, 0, "FT8", "G1YBB/P K1ABC -19", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "<G4ABC> <PA9XYZ> R 580071 JO22DB", false, true);

            decode_added(true, "test", now, -14, 0, 0, "FT8", "G0GJV G1YBB/P IO92", false, true);
            decode_added(true, "test", now, -2, 0, 0, "FT8", "G0GJV G8KWX -19", false, true);
            decode_added(true, "test", now, -1, 0, 0, "FT8", "G0GJV G3ZPB IO91", false, true);
            decode_added(true, "test", now, -1, 0, 0, "FT8", "G0GJV G3ZPB RR73", false, true);
            decode_added(true, "test", now, -19, 0, 0, "FT8", "<GB1945PJ> SP9DEM JO90", false, true);
            decode_added(true, "test", now, -19, 0, 0, "FT8", "<...> RW3SK KO94", false, true);


//            // Normal
            decode_added(true, "test", now, -14, 0, 0, "FT8", "CQ K1ABC FN42            a1", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "K1ABC G0XYZ IO91", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "G0XYZ K1ABC -19", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "K1ABC G0XYZ R-22", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "G0XYZ K1ABC RR73", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "K1ABC G0XYZ 73", false, true);


//            // EU VHF Contest

            decode_added(true, "test", now, -14, 0, 0, "FT8", "CQ TEST G4ABC/P IO91", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "G4ABC/P PA9XYZ JO22", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "PA9XYZ 590003 IO91NP", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "G4ABC/P R 570007 JO22DB", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "PA9XYZ G4ABC/P RR73", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "G4ABC/P PA9XYZ 73", false, true);

//            //And in 2.2 (both callsigns, hashed)
//            //(Either callsign (or both) may have /P appended.)

            decode_added(true, "test", now, -14, 0, 0, "FT8", "CQ TEST G4ABC IO91", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "G4ABC PA9XYZ JO22", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "<PA9XYZ> <G4ABC> 570123 IO91NP", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "<G4ABC> <PA9XYZ> R 580071 JO22DB", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "PA9XYZ G4ABC RR73", false, true);


//            // NA VHF Contest
//            //(Either callsign (or both) may have /R appended. You can use RR73 in place of RRR, and the final 73 is optional)

            decode_added(true, "test", now, -14, 0, 0, "FT8", "CQ TEST K1ABC FN42", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "K1ABC W9XYZ EN37", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "W9XYZ K1ABC R FN42", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "K1ABC W9XYZ RR73", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "W9XYZ K1ABC 73", false, true);

//            // test for Ken

//            //One thing I did notice was the predicted scores for unworked stations.
//            //It said 17 for IO83, 22 for IO93, and 78 for IO92 - they seem radically wrong.

//            //In my log G3YDY (JO01) is shown as 243Km and G4RRA (IO80) is shown as 297Km.
//            //The robot works out ODX as G3YDY at 351Km

            decode_added(true, "test", now, -14, 0, 0, "FT8", "CQ G3YDY JO01", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "CQ G1FFF IO83", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "CQ G2FFF IO93", false, true);
            decode_added(true, "test", now, -14, 0, 0, "FT8", "CQ G3FFF IO92", false, true);

            update_status ("test", freq, "FT8", "","0", "FT8", false, false, false, 0, 0
                                    , "G0GJV", "IO91", "JO01"
                                    , false, "", false, 0, 0, 0, "", "");
            update_status ("test", freq, "FT8", "","0", "FT8", false, true, false, 0, 0
                          , "G0GJV", "IO91", "JO01"
                          , false, "", false, 0, 0, 0, "", "G4DDN G0GJV +01");
            update_status ("test", freq, "FT8", "","0", "FT8", false, false, false, 0, 0
                          , "G0GJV", "IO91", "JO01"
                          , false, "", false, 0, 0, 0, "", "G4DDN G0GJV +01");
#endif

}

void WsjtxFrame::on_splitter_splitterMoved(int /*pos*/, int /*index*/)
{
    QByteArray state = ui->splitter->saveState();
    RegSettings settings;
    settings.getSettings().setValue("Splitters/WsjtxFrame/state/", state);

    MinosLoggerEvents::SendSplittersChanged();
}

void WsjtxFrame::restoreSplitters()
{
    RegSettings settings;
    QByteArray state;

    state = settings.getSettings().value("Splitters/WsjtxFrame/state/").toByteArray();
    ui->splitter->restoreState(state);
}
void WsjtxFrame::on_doSplitterChanges(BaseContestLog *b)
{
    if (b == ct)
    {
        restoreSplitters();
    }
}
void WsjtxFrame::doReplayTimer()
{
    if ( replayEnabled && fos.isOpen())
    {
        qint64 res = -1;
        if (!fos.atEnd())
        {
            qint16 instance;
            QDateTime tnow;
            QByteArray datagram;

            os >> instance;
            os >> tnow;
            os >> datagram;

            QUdpSocket bc;
            quint16 wsjtxRbPort = 2237;
            QHostAddress wsjtxRbHost(QHostAddress::LocalHost);
            res = bc.writeDatagram(datagram, wsjtxRbHost, wsjtxRbPort);

            if ( res < 0 )
            {
                replayEnabled = false;
                fos.close();
                ui->replayButton->setText("Replay");
                return;
            }
        }
        else
        {
            disconnect(replayTimer, &QTimer::timeout, this, &WsjtxFrame::doReplayTimer);
            replayTimer->deleteLater();
            replayTimer = nullptr;
            fos.close();
        }
    }
}
void WsjtxFrame::on_replayButton_clicked()
{
    if (!fos.isOpen())
    {
        QString dpath = WsjtxServer::getUdpRecPath();

        QString InitialDir = GetCurrentDir() + "/" + dpath;

        QString Filter = tr("WSJT-X recording Files") + " (*.wsjtx);;" +
                         tr("All Files") + " (*.*)" ;

        QString baseFileName = QFileDialog::getOpenFileName( this,
                           tr("WSJT-X recording Files"),
                           InitialDir,                   // opendir
                           Filter );

        if ( !baseFileName.isEmpty() )
        {
            fos.setFileName(baseFileName);
            if (!fos.open(QIODevice::ReadOnly))
               return;

            os.setDevice(&fos);
            os.setVersion (QDataStream::Qt_5_4);

            replayEnabled = true;
            ui->replayButton->setText("Pause Replay");
            replayTimer = new QTimer(this);
            connect(replayTimer, &QTimer::timeout, this, &WsjtxFrame::doReplayTimer);
            replayTimer->start(100);
        }
    }
    else
    {
        replayEnabled = !replayEnabled;
        if (replayEnabled)
        {
            ui->replayButton->setText("Pause Replay");
        }
        else
        {
            ui->replayButton->setText("Restart Replay");
        }
    }

}

