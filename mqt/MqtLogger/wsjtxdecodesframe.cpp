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

#include "wsjtxdecodesframe.h"
#include "ui_wsjtxdecodesframe.h"

WSJTXDecodesFrame::WSJTXDecodesFrame(QWidget *parent)
    : QFrame(parent)
    , decodes_model_ {new DecodesModel()}
    , ui(new Ui::WSJTXDecodesFrame)
{
    ui->setupUi(this);
}
void WSJTXDecodesFrame::onSetFont()
{
    QString sf = font().toString();
    int lcf;
    TContestApp::getContestApp() ->getIntDisplayProfile(edpListCompression, lcf);
    delegate = QSharedPointer<HtmlDelegate> (new HtmlDelegate("WsjtxFrame", 1.0, lcf/100.0, font()));
    ui->decodes_table_view_->setItemDelegate( delegate.data());

    QSize ms = delegate->docSize("XX");
    ui->decodes_table_view_->verticalHeader()->setDefaultSectionSize(ms.height() *5/4);
    ui->decodes_table_view_->verticalHeader()->setMinimumSectionSize(10);
}
void WSJTXDecodesFrame::initialise(WsjtxFrame *wf)
{
    wsjtxFrame = wf;
    tslf = dynamic_cast<TSingleLogFrame *>(wsjtxFrame->parent());
    decodes_model_->messages = &wsjtxFrame->messages;

    ui->decodes_table_view_->horizontalHeader()->setContextMenuPolicy( Qt::CustomContextMenu );
    ui->decodes_table_view_->horizontalHeader()->setSectionsMovable(true);
    connect( ui->decodes_table_view_->horizontalHeader(), &QHeaderView::customContextMenuRequested, this, &WSJTXDecodesFrame::ondecodes_table_view__customContextMenuRequested );
    onSetFont();
    ui->decodes_table_view_->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);

    ui->decodes_table_view_->horizontalHeader ()->setStretchLastSection (true);
    ui->decodes_table_view_->verticalHeader()->setMinimumSectionSize(1);

    ui->decodes_table_view_->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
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

    ui->decodes_table_view_->setModel (decodes_model_);
    ui->decodes_table_view_->verticalHeader ()->hide ();

    // this to change - get the item, and use the message decode data
    connect (ui->decodes_table_view_, &QTableView::doubleClicked, this, &WSJTXDecodesFrame::do_reply);


    createColumnsMenu(columnsMenu, decodes_model_, this,
                      [=]{
                          viewColumn();
                      });

    connect( ui->decodes_table_view_->horizontalHeader(), &QHeaderView::sectionMoved,
            this, &WSJTXDecodesFrame::ondecodes_table_view__sectionMoved);
    connect( ui->decodes_table_view_->horizontalHeader(), &QHeaderView::sectionResized,
            this, &WSJTXDecodesFrame::on_sectionResized);

    connect(&MinosLoggerEvents::mle, &MinosLoggerEvents::doColumnChanges, this, &WSJTXDecodesFrame::on_doColumnChanges);

    connect(&MinosLoggerEvents::mle, &MinosLoggerEvents::AfterLogContact, this, &WSJTXDecodesFrame::on_AfterLogContact, Qt::QueuedConnection);

}

WSJTXDecodesFrame::~WSJTXDecodesFrame()
{
    delete ui;
    delete decodes_model_;
}

void WSJTXDecodesFrame::scrollToBottom()
{
    ui->decodes_table_view_->scrollToBottom();
}
void WSJTXDecodesFrame::on_AfterLogContact(BaseContestLog *c)
{
    if (c && wsjtxFrame->ct == c)
    {
        ui->decodes_table_view_->repaint();
    }
}
void WSJTXDecodesFrame::viewColumn()
{
    // a columnsMenu entry has been clicked... action it
    QAction *act = dynamic_cast<QAction *>(sender());
    if (act)
    {
        int col = act->data().toInt();
        if (col >= 0)
        {
            bool check = act->isChecked();
            ui->decodes_table_view_->horizontalHeader()->setSectionHidden(col, !check);
        }
        else
        {
            TSingleLogFrame *tslf = LogContainer->getCurrentLogFrame();
            QString fname(getDirectoryLocation(dlConfiguration) + "/LoggerTableHeaders.ini");
            resetHeaderColumns(fname, "WSJTXDecodesTable", tslf->getCurScreenLayout(), ui->decodes_table_view_->horizontalHeader());
            doHideColumns();
        }
    }
    saveWSJTXTableColumns();
}
void WSJTXDecodesFrame::saveWSJTXTableColumns()
{
    if (!inRestoreColumns && firstRestoreDone)
    {
        QString fname(getDirectoryLocation(dlConfiguration) + "/LoggerTableHeaders.ini");
        saveHeaderColumns(fname, "WSJTXDecodesTable", tslf->getCurScreenLayout(), ui->decodes_table_view_->horizontalHeader());
        MinosLoggerEvents::SendColumnsChanged();
    }
}
void WSJTXDecodesFrame::doHideColumns()
{
    // settings defaulted
    ui->decodes_table_view_->hideColumn (dcId);
    ui->decodes_table_view_->hideColumn (dcMd);
    ui->decodes_table_view_->hideColumn (dcConfidence);
    ui->decodes_table_view_->hideColumn (dcLive);
    ui->decodes_table_view_->hideColumn (dcSeq);
}
void WSJTXDecodesFrame::restoreWSJTXTableColumns()
{
    inRestoreColumns = true;
    QString fname(getDirectoryLocation(dlConfiguration) + "/LoggerTableHeaders.ini");
    if (restoreHeaderColumns(fname, "WSJTXDecodesTable", tslf->getCurScreenLayout(), ui->decodes_table_view_->horizontalHeader()))
    {
        doHideColumns();
    }
    inRestoreColumns = false;
    firstRestoreDone = true;
}
void WSJTXDecodesFrame::on_decodes_table_view__clicked(const QModelIndex &index)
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

void WSJTXDecodesFrame::ondecodes_table_view__customContextMenuRequested(const QPoint &pos)
{
    QPoint globalPos = ui->decodes_table_view_->mapToGlobal( pos );
    popupColumnsMenu(columnsMenu, globalPos, ui->decodes_table_view_->horizontalHeader());
}
void WSJTXDecodesFrame::ondecodes_table_view__sectionMoved(int, int, int)
{
    saveWSJTXTableColumns();
}
void WSJTXDecodesFrame::on_sectionResized(int, int , int)
{
    saveWSJTXTableColumns();
}
void WSJTXDecodesFrame::on_doColumnChanges(BaseContestLog * b)
{
    if (b == wsjtxFrame->ct)
    {
        restoreWSJTXTableColumns();
    }
}

void WSJTXDecodesFrame::do_reply (QModelIndex index)
{
    BaseContestLog * cc = MinosParameters::getMinosParameters() ->getCurrentContest();
    if (wsjtxFrame->ct != cc)
        return;

    decodeMessage &dc = wsjtxFrame->messages[index.row()];

    trace(QString("WsjtxFrame::do_reply on %1").arg(dc.message));

    WsjtxServer::getWsjtxServer()->reply(dc.id, dc.time, dc.snr, dc.delta_time, dc.delta_frequency, dc.mode, dc.message, dc.low_confidence,  QApplication::keyboardModifiers () >> 24);


}
