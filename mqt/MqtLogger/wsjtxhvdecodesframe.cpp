#include "AppStartup.h"
#include "ContestApp.h"
#include "ProfileEnums.h"
#include "MinosLoggerEvents.h"
#include "tlogcontainer.h"
#include "tsinglelogframe.h"
#include "htmldelegate.h"
#include "cutils.h"
#include "MTrace.h"

#include "WsjtxDecodesModel.hpp"
#include "WsjtxServer.h"

#include "wsjtxhvdecodesframe.h"
#include "ui_WSJTXHVDecodesFrame.h"

WSJTXHVDecodesFrame::WSJTXHVDecodesFrame(QWidget *parent)
    : QFrame(parent)
    , decodes_model_ {new DecodesModel()}
    , ui(new Ui::WSJTXHVDecodesFrame)
{
    ui->setupUi(this);
}
void WSJTXHVDecodesFrame::initialise(WsjtxFrame *wf)
{
    wsjtxFrame = wf;
    tslf = dynamic_cast<TSingleLogFrame *>(wsjtxFrame->parent());
    decodes_model_->messages = &wsjtxFrame->messages;

    ui->HVtableView->horizontalHeader()->setContextMenuPolicy( Qt::CustomContextMenu );
    ui->HVtableView->horizontalHeader()->setSectionsMovable(true);
    connect( ui->HVtableView->horizontalHeader(), &QHeaderView::customContextMenuRequested, this, &WSJTXHVDecodesFrame::onHVtableView_customContextMenuRequested );
    int lcf;
    TContestApp::getContestApp() ->getIntDisplayProfile(edpListCompression, lcf);
    delegate = QSharedPointer<HtmlDelegate> (new HtmlDelegate("WsjtxFrame", 1.0, lcf/100.0, this));
    ui->HVtableView->setItemDelegate( delegate.data());


    QSize ms = delegate->docSize("XX");
    ui->HVtableView->verticalHeader()->setDefaultSectionSize(ms.height() *5/4);
    ui->HVtableView->verticalHeader()->setMinimumSectionSize(10);

    ui->HVtableView->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);

    ui->HVtableView->horizontalHeader ()->setStretchLastSection (true);
    ui->HVtableView->verticalHeader()->setMinimumSectionSize(1);

    ui->HVtableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    decodes_model_->delegate = delegate;

    //    enum DecodeColumns
    //    {
    //        dcId,
    //        dcTime, dcSnr, dcDT, dcDF, dcMd, dcConfidence, dcLive,
    //        dcSeq, dcPoints, dcBearing, dcDistance,
    //        dcFromCall, dcFromGrid, dcToCall, dcToGrid,
    //        dcBest,
    //        dcMessage, dcMaxVal
    //    };

    ui->HVtableView->setModel (decodes_model_);
    ui->HVtableView->verticalHeader ()->hide ();

    ui->HVtableView->hideColumn (dcId);
    ui->HVtableView->hideColumn (dcMd);
    ui->HVtableView->hideColumn (dcConfidence);
    ui->HVtableView->hideColumn (dcLive);
    ui->HVtableView->hideColumn (dcSeq);

    // this to change - get the item, and use the message decode data
    connect (ui->HVtableView, &QTableView::doubleClicked, this, &WSJTXHVDecodesFrame::do_reply);


    createColumnsMenu(columnsMenu, decodes_model_, this,
                      [=]{
                          viewColumn();
                      });

    connect( ui->HVtableView->horizontalHeader(), &QHeaderView::sectionMoved,
            this, &WSJTXHVDecodesFrame::onHVtableView_sectionMoved);
    connect( ui->HVtableView->horizontalHeader(), &QHeaderView::sectionResized,
            this, &WSJTXHVDecodesFrame::on_sectionResized);

    connect(&MinosLoggerEvents::mle, &MinosLoggerEvents::doColumnChanges, this, &WSJTXHVDecodesFrame::on_doColumnChanges);

    connect(&MinosLoggerEvents::mle, &MinosLoggerEvents::AfterLogContact, this, &WSJTXHVDecodesFrame::on_AfterLogContact, Qt::QueuedConnection);

}

WSJTXHVDecodesFrame::~WSJTXHVDecodesFrame()
{
    delete ui;
    delete decodes_model_;
}

void WSJTXHVDecodesFrame::scrollToBottom()
{
    ui->HVtableView->scrollToBottom();
}
void WSJTXHVDecodesFrame::on_AfterLogContact(BaseContestLog *c)
{
    if (c && ct == c)
    {
        ui->HVtableView->repaint();
    }
}
void WSJTXHVDecodesFrame::viewColumn()
{
    // a columnsMenu entry has been clicked... action it
    QAction *act = dynamic_cast<QAction *>(sender());
    if (act)
    {
        int col = act->data().toInt();
        if (col >= 0)
        {
            bool check = act->isChecked();
            ui->HVtableView->horizontalHeader()->setSectionHidden(col, !check);
        }
        else
        {
            TSingleLogFrame *tslf = LogContainer->getCurrentLogFrame();
            QString fname(getDirectoryLocation(dlConfiguration) + "/LoggerTableHeaders.ini");
            resetHeaderColumns(fname, "WSJTXDecodesTable", tslf->getCurScreenLayout(), ui->HVtableView->horizontalHeader());
        }
    }
    saveWSJTXTableColumns();
}
void WSJTXHVDecodesFrame::saveWSJTXTableColumns()
{
    if (!inRestoreColumns && firstRestoreDone)
    {
        QString fname(getDirectoryLocation(dlConfiguration) + "/LoggerTableHeaders.ini");
        saveHeaderColumns(fname, "WSJTXDecodesTable", tslf->getCurScreenLayout(), ui->HVtableView->horizontalHeader());
        MinosLoggerEvents::SendColumnsChanged();
    }
}
void WSJTXHVDecodesFrame::restoreWSJTXTableColumns()
{
    inRestoreColumns = true;
    QString fname(getDirectoryLocation(dlConfiguration) + "/LoggerTableHeaders.ini");
    restoreHeaderColumns(fname, "WSJTXDecodesTable", tslf->getCurScreenLayout(), ui->HVtableView->horizontalHeader());
    inRestoreColumns = false;
    firstRestoreDone = true;
}
void WSJTXHVDecodesFrame::on_HVtableView_clicked(const QModelIndex &index)
{
    // Get call to log frame so it gets QRZ

    Callsign call;
    decodeMessage &dc = wsjtxFrame->messages[index.row()];

    if (index.column() == dcMessage)
    {
        switch (dc.mstage)
        {
        case emsNone:
            break;
        case emsFree:
            break;
        default:
            call = dc.fromCall;
            break;
        }
        if (call == wsjtxFrame->decoder.getMyCall())
        {
            call = dc.toCall;
        }
    }
    // BUT we don't show these...
    else if (index.column() == dcFromCall)
    {
        call = dc.fromCall;
    }
    else if (index.column() == dcToCall)
    {
        call = dc.toCall;
    }
    if (!call.getFullCall().isEmpty())
    {
        if (call != wsjtxFrame->decoder.getMyCall())
        {
            TSingleLogFrame *tslf = LogContainer->getCurrentLogFrame();
            tslf->transferFromWSJTX(call.getFullCall());
        }
    }
}

void WSJTXHVDecodesFrame::onHVtableView_customContextMenuRequested(const QPoint &pos)
{
    QPoint globalPos = ui->HVtableView->mapToGlobal( pos );
    popupColumnsMenu(columnsMenu, globalPos, ui->HVtableView->horizontalHeader());
}
void WSJTXHVDecodesFrame::onHVtableView_sectionMoved(int, int, int)
{
    saveWSJTXTableColumns();
}
void WSJTXHVDecodesFrame::on_sectionResized(int, int , int)
{
    saveWSJTXTableColumns();
}
void WSJTXHVDecodesFrame::on_doColumnChanges(BaseContestLog * b)
{
    if (b == ct)
    {
        restoreWSJTXTableColumns();
    }
}

void WSJTXHVDecodesFrame::do_reply (QModelIndex index)
{
    BaseContestLog * cc = MinosParameters::getMinosParameters() ->getCurrentContest();
    if (ct != cc)
        return;

    decodeMessage &dc = wsjtxFrame->messages[index.row()];

    trace(QString("WsjtxFrame::do_reply on %1").arg(dc.message));

    WsjtxServer::getWsjtxServer()->reply(dc.id, dc.time, dc.snr, dc.delta_time, dc.delta_frequency, dc.mode, dc.message, dc.low_confidence,  QApplication::keyboardModifiers () >> 24);


}
