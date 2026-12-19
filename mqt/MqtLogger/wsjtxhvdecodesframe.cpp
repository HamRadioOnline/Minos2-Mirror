#include "AppStartup.h"
#include "ContestApp.h"
#include "ProfileEnums.h"
#include "MinosLoggerEvents.h"
#include "regsettings.h"
#include "tlogcontainer.h"
#include "tsinglelogframe.h"
#include "htmldelegate.h"
#include "cutils.h"
#include "MTrace.h"

#include "wsjtxhvdecodesmodel.h"
#include "WsjtxServer.h"

#include "wsjtxhvdecodesframe.h"
#include "ui_wsjtxhvdecodesframe.h"

WSJTXHVDecodesFrame::WSJTXHVDecodesFrame(QWidget *parent)
    : QFrame(parent)
    , HVdecodes_model {new WSJTXHVDecodesModel()}
    , HVDecodesProxy_model {new WSJTXHVDecodesProxyModel()}
    , thisDecodesProxy_model {new WSJTXHVThisPeriodDecodesProxyModel()}
    , otherDecodesProxy_model {new WSJTXHVOtherPeriodDecodesProxyModel()}
    , ui(new Ui::WSJTXHVDecodesFrame)
{
    ui->setupUi(this);
    connect(ui->otherPeriodTable, &QTableView::clicked, this, &WSJTXHVDecodesFrame::onOtherPeriodTableClicked);
    connect(ui->thisPeriodTable, &QTableView::clicked, this, &WSJTXHVDecodesFrame::onThisPeriodTableClicked);
}
void WSJTXHVDecodesFrame::onSetFont()
{
    int lcf;
    TContestApp::getContestApp() ->getIntDisplayProfile(edpListCompression, lcf);
    delegate = QSharedPointer<HtmlDelegate> (new HtmlDelegate("WsjtxFrame", 1.0, lcf/100.0, font()));
    ui->HVtableView->setItemDelegate( delegate.data());

    QSize ms = delegate->docSize("XX");
    ui->HVtableView->verticalHeader()->setDefaultSectionSize(ms.height() *5/4);
    ui->HVtableView->verticalHeader()->setMinimumSectionSize(10);

    ui->thisPeriodTable->setItemDelegate( delegate.data());
    ui->thisPeriodTable->verticalHeader()->setDefaultSectionSize(ms.height() *5/4);
    ui->thisPeriodTable->verticalHeader()->setMinimumSectionSize(10);

    ui->otherPeriodTable->setItemDelegate( delegate.data());
    ui->otherPeriodTable->verticalHeader()->setDefaultSectionSize(ms.height() *5/4);
    ui->otherPeriodTable->verticalHeader()->setMinimumSectionSize(10);
}
void WSJTXHVDecodesFrame::initialise(WsjtxFrame *wf)
{
    wsjtxFrame = wf;
    tslf = dynamic_cast<TSingleLogFrame *>(wsjtxFrame->parent());
    HVdecodes_model->messages = &wsjtxFrame->messages;
    //------------------------------------------------

    ui->HVtableView->horizontalHeader()->setContextMenuPolicy( Qt::CustomContextMenu );
    ui->HVtableView->horizontalHeader()->setSectionsMovable(true);
    connect( ui->HVtableView->horizontalHeader(), &QHeaderView::customContextMenuRequested, this, &WSJTXHVDecodesFrame::onHVtableView_customContextMenuRequested );
    onSetFont();

    ui->HVtableView->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);

    ui->HVtableView->horizontalHeader ()->setStretchLastSection (true);
    ui->HVtableView->verticalHeader()->setMinimumSectionSize(1);

    ui->HVtableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    HVdecodes_model->delegate = delegate;

    HVDecodesProxy_model->setSourceModel(HVdecodes_model);
    ui->HVtableView->setModel (HVDecodesProxy_model);

    ui->HVtableView->verticalHeader ()->hide ();
    ui->HVtableView->horizontalHeader()->show();


    // this to change - get the item, and use the message decode data
    connect (ui->HVtableView, &QTableView::doubleClicked, this, &WSJTXHVDecodesFrame::do_reply);

//------------------------------------------------
    ui->thisPeriodTable->horizontalHeader()->setContextMenuPolicy( Qt::CustomContextMenu );
    ui->thisPeriodTable->horizontalHeader()->setSectionsMovable(true);
    connect( ui->thisPeriodTable->horizontalHeader(), &QHeaderView::customContextMenuRequested, this, &WSJTXHVDecodesFrame::onThisTableView_customContextMenuRequested );

    ui->thisPeriodTable->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);

    ui->thisPeriodTable->horizontalHeader ()->setStretchLastSection (true);
    ui->thisPeriodTable->verticalHeader()->setMinimumSectionSize(1);

    ui->thisPeriodTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    ui->thisPeriodTable->verticalHeader ()->hide ();
    ui->thisPeriodTable->horizontalHeader()->show();

    thisDecodesProxy_model->setSourceModel(HVdecodes_model);
    ui->thisPeriodTable->setModel (thisDecodesProxy_model);

    //------------------------------------------------
    ui->otherPeriodTable->horizontalHeader()->setContextMenuPolicy( Qt::CustomContextMenu );
    ui->otherPeriodTable->horizontalHeader()->setSectionsMovable(true);
    connect( ui->otherPeriodTable->horizontalHeader(), &QHeaderView::customContextMenuRequested, this, &WSJTXHVDecodesFrame::onOtherableView_customContextMenuRequested );

    ui->otherPeriodTable->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);

    ui->otherPeriodTable->horizontalHeader ()->setStretchLastSection (true);
    ui->otherPeriodTable->verticalHeader()->setMinimumSectionSize(1);

    ui->otherPeriodTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    ui->otherPeriodTable->verticalHeader()->hide ();
    ui->otherPeriodTable->horizontalHeader()->show();

    otherDecodesProxy_model->setSourceModel(HVdecodes_model);
    ui->otherPeriodTable->setModel (otherDecodesProxy_model);

    //------------------------------------------------

    createColumnsMenu(columnsMenu, HVdecodes_model, this,
                      [=]{
                          viewColumn();
                      });
    restoreSplitters();
    connect(&MinosLoggerEvents::mle, &MinosLoggerEvents::doSplitterChanges, this, &WSJTXHVDecodesFrame::on_doSplitterChanges);

    connect( ui->HVtableView->horizontalHeader(), &QHeaderView::sectionMoved,
            this, &WSJTXHVDecodesFrame::onHVtableView_sectionMoved);
    connect( ui->HVtableView->horizontalHeader(), &QHeaderView::sectionResized,
            this, &WSJTXHVDecodesFrame::on_sectionResized);

    connect( ui->thisPeriodTable->horizontalHeader(), &QHeaderView::sectionMoved,
            this, &WSJTXHVDecodesFrame::onHVtableView_sectionMoved);
    connect( ui->thisPeriodTable->horizontalHeader(), &QHeaderView::sectionResized,
            this, &WSJTXHVDecodesFrame::on_sectionResized);

    connect( ui->otherPeriodTable->horizontalHeader(), &QHeaderView::sectionMoved,
            this, &WSJTXHVDecodesFrame::onHVtableView_sectionMoved);
    connect( ui->otherPeriodTable->horizontalHeader(), &QHeaderView::sectionResized,
            this, &WSJTXHVDecodesFrame::on_sectionResized);

    connect(&MinosLoggerEvents::mle, &MinosLoggerEvents::doColumnChanges, this, &WSJTXHVDecodesFrame::on_doColumnChanges);

    connect(&MinosLoggerEvents::mle, &MinosLoggerEvents::AfterLogContact, this, &WSJTXHVDecodesFrame::on_AfterLogContact, Qt::QueuedConnection);

}

WSJTXHVDecodesFrame::~WSJTXHVDecodesFrame()
{
    delete ui;
    delete HVdecodes_model;
    delete HVDecodesProxy_model;
    delete thisDecodesProxy_model;
    delete otherDecodesProxy_model;
}

void WSJTXHVDecodesFrame::scrollToTop()
{
    ui->HVtableView->scrollToTop();
    ui->thisPeriodTable->scrollToTop();
    ui->otherPeriodTable->scrollToTop();
}
void WSJTXHVDecodesFrame::setTX(decodeMessage *tx)
{
    QString msg = "<span style=\"background-color:yellow;\"><font color='black'>";
    msg.append(tx->message);
    msg.append("</font>");

    ui->TXLabel->setText(msg);
}
void WSJTXHVDecodesFrame::doTimeChange()
{
    HVdecodes_model->doTimeChange();
}
void WSJTXHVDecodesFrame::on_AfterLogContact(BaseContestLog *c)
{
    if (c && wsjtxFrame->ct == c)
    {
        ui->HVtableView->repaint();
        ui->thisPeriodTable->repaint();
        ui->otherPeriodTable->repaint();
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
            lastHeaderRClick->horizontalHeader()->setSectionHidden(col, !check);
        }
        else
        {
            TSingleLogFrame *tslf = LogContainer->getCurrentLogFrame();
            QString fname(getDirectoryLocation(dlConfiguration) + "/LoggerTableHeaders.ini");
            resetHeaderColumns(fname, "HVtableView", tslf->getCurScreenLayout(), lastHeaderRClick->horizontalHeader());
            if (lastHeaderRClick == ui->HVtableView)
            {
                doHideHVColumns();
            }
            else if (lastHeaderRClick == ui->thisPeriodTable)
            {
                doHideThisColumns();
            }
            else if (lastHeaderRClick == ui->otherPeriodTable)
            {
                doHideOtherColumns();
            }
        }
    }
    saveWSJTXHVTableColumns();
}
void WSJTXHVDecodesFrame::saveWSJTXHVTableColumns()
{
    if (!inRestoreColumns && firstRestoreDone)
    {
        QString fname(getDirectoryLocation(dlConfiguration) + "/LoggerTableHeaders.ini");
        saveHeaderColumns(fname, "HVtableView", tslf->getCurScreenLayout(), ui->HVtableView->horizontalHeader());
        saveHeaderColumns(fname, "thisPeriodTable", tslf->getCurScreenLayout(), ui->thisPeriodTable->horizontalHeader());
        saveHeaderColumns(fname, "otherPeriodTable", tslf->getCurScreenLayout(), ui->otherPeriodTable->horizontalHeader());
        MinosLoggerEvents::SendColumnsChanged();
    }
}
void WSJTXHVDecodesFrame::restoreWSJTXHVTableColumns()
{
    inRestoreColumns = true;
    QString fname(getDirectoryLocation(dlConfiguration) + "/LoggerTableHeaders.ini");
    if (restoreHeaderColumns(fname, "HVtableView", tslf->getCurScreenLayout(), ui->HVtableView->horizontalHeader()))
    {
        doHideHVColumns();
    }
    if (restoreHeaderColumns(fname, "thisPeriodTable", tslf->getCurScreenLayout(), ui->thisPeriodTable->horizontalHeader()))
    {
        doHideThisColumns();
    }
    if (restoreHeaderColumns(fname, "otherPeriodTable", tslf->getCurScreenLayout(), ui->otherPeriodTable->horizontalHeader()))
    {
        doHideOtherColumns();
    }
    inRestoreColumns = false;
    firstRestoreDone = true;
}
void WSJTXHVDecodesFrame::doHideHVColumns()
{
    ui->HVtableView->hideColumn (hvdcTime);
    //ui->HVtableView->hideColumn (hvdcSnr);
    ui->HVtableView->hideColumn (hvdcDT);
    ui->HVtableView->hideColumn (hvdcDF);
    ui->HVtableView->hideColumn (hvdcMd);
    ui->HVtableView->hideColumn (hvdcSeq);
    //ui->HVtableView->hideColumn (hvdcPoints);
    ui->HVtableView->hideColumn (hvdcBearing);
    ui->HVtableView->hideColumn (hvdcFromCall);
    ui->HVtableView->hideColumn (hvdcFromGrid);
    ui->HVtableView->hideColumn (hvdcToCall);
    ui->HVtableView->hideColumn (hvdcToGrid);
    //ui->HVtableView->hideColumn (hvdcMessage);
}
void WSJTXHVDecodesFrame::doHideThisColumns()
{
    ui->thisPeriodTable->hideColumn (hvdcTime);
    ui->thisPeriodTable->hideColumn (hvdcSnr);
    ui->thisPeriodTable->hideColumn (hvdcDT);
    ui->thisPeriodTable->hideColumn (hvdcDF);
    ui->thisPeriodTable->hideColumn (hvdcMd);
    ui->thisPeriodTable->hideColumn (hvdcSeq);
    ui->thisPeriodTable->hideColumn (hvdcPoints);
    ui->thisPeriodTable->hideColumn (hvdcBearing);
    //ui->thisPeriodTable->hideColumn (hvdcFromCall);
    //ui->thisPeriodTable->hideColumn (hvdcFromGrid);
    ui->thisPeriodTable->hideColumn (hvdcToCall);
    ui->thisPeriodTable->hideColumn (hvdcToGrid);
    ui->thisPeriodTable->hideColumn (hvdcMessage);
}
void WSJTXHVDecodesFrame::doHideOtherColumns()
{
    ui->otherPeriodTable->hideColumn (hvdcTime);
    ui->otherPeriodTable->hideColumn (hvdcSnr);
    ui->otherPeriodTable->hideColumn (hvdcDT);
    ui->otherPeriodTable->hideColumn (hvdcDF);
    ui->otherPeriodTable->hideColumn (hvdcMd);
    ui->otherPeriodTable->hideColumn (hvdcSeq);
    ui->otherPeriodTable->hideColumn (hvdcPoints);
    ui->otherPeriodTable->hideColumn (hvdcBearing);
    ui->otherPeriodTable->hideColumn (hvdcFromCall);
    ui->otherPeriodTable->hideColumn (hvdcFromGrid);
    //ui->otherPeriodTable->hideColumn (hvdcToCall);
    //ui->otherPeriodTable->hideColumn (hvdcToGrid);
    ui->otherPeriodTable->hideColumn (hvdcMessage);
}
void WSJTXHVDecodesFrame::on_HVtableView_clicked(const QModelIndex &index)
{
    // Get call to log frame so it gets QRZ

    Callsign call;
    QModelIndex sourceIndex = HVDecodesProxy_model->mapToSource(index);
    decodeMessage &dc = wsjtxFrame->messages[sourceIndex.row() + HVdecodes_model->messageBase];

    if (index.column() == hvdcMessage)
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
    else if (index.column() == hvdcFromCall)
    {
        call = dc.fromCall;
    }
    else if (index.column() == hvdcToCall)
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
    lastHeaderRClick = ui->HVtableView;
    QPoint globalPos = ui->HVtableView->mapToGlobal( pos );
    popupColumnsMenu(columnsMenu, globalPos, ui->HVtableView->horizontalHeader());
}
void WSJTXHVDecodesFrame::onThisTableView_customContextMenuRequested(const QPoint &pos)
{
    lastHeaderRClick = ui->thisPeriodTable;
    QPoint globalPos = ui->thisPeriodTable->mapToGlobal( pos );
    popupColumnsMenu(columnsMenu, globalPos, ui->thisPeriodTable->horizontalHeader());
}
void WSJTXHVDecodesFrame::onOtherableView_customContextMenuRequested(const QPoint &pos)
{
    lastHeaderRClick = ui->otherPeriodTable;
    QPoint globalPos = ui->otherPeriodTable->mapToGlobal( pos );
    popupColumnsMenu(columnsMenu, globalPos, ui->otherPeriodTable->horizontalHeader());
}
void WSJTXHVDecodesFrame::onHVtableView_sectionMoved(int, int, int)
{
    saveWSJTXHVTableColumns();
}
void WSJTXHVDecodesFrame::on_sectionResized(int, int , int)
{
    saveWSJTXHVTableColumns();
}
void WSJTXHVDecodesFrame::on_doColumnChanges(BaseContestLog * b)
{
    if (b == wsjtxFrame->ct)
    {
        restoreWSJTXHVTableColumns();
    }
}

void WSJTXHVDecodesFrame::do_reply (QModelIndex index)
{
    BaseContestLog * cc = MinosParameters::getMinosParameters() ->getCurrentContest();
    if (wsjtxFrame->ct != cc)
        return;

    QModelIndex sourceIndex = HVDecodesProxy_model->mapToSource(index);
    decodeMessage &dc = wsjtxFrame->messages[sourceIndex.row() + HVdecodes_model->messageBase];

    trace(QString("WsjtxFrame::do_reply on %1").arg(dc.message));

    WsjtxServer::getWsjtxServer()->reply(dc.id, dc.time, dc.snr, dc.delta_time, dc.delta_frequency, dc.mode, dc.message, dc.low_confidence,  QApplication::keyboardModifiers () >> 24);


}
void WSJTXHVDecodesFrame::on_splitter_splitterMoved(int /*pos*/, int /*index*/)
{
    QByteArray state = ui->splitter->saveState();
    RegSettings settings;
    settings.getSettings().setValue("Splitters/WSJTXHVDecodesFrame/state/", state);

    MinosLoggerEvents::SendSplittersChanged();
}

void WSJTXHVDecodesFrame::restoreSplitters()
{
    RegSettings settings;
    QByteArray state;

    state = settings.getSettings().value("Splitters/WSJTXHVDecodesFrame/state/").toByteArray();
    ui->splitter->restoreState(state);
}
void WSJTXHVDecodesFrame::on_doSplitterChanges(BaseContestLog *b)
{
    if (b == wsjtxFrame->ct)
    {
        restoreSplitters();
    }
}

void WSJTXHVDecodesFrame::doPeriodTableClicked(const QModelIndex &sourceIndex)
{
    // Get call to log frame so it gets QRZ

    decodeMessage &dc = wsjtxFrame->messages[sourceIndex.row() + HVdecodes_model->messageBase];
    int col = sourceIndex.column();

    Callsign call;
    if (col == hvdcMessage)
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
    else if (col == hvdcFromCall || col == hvdcFromGrid)
    {
        call = dc.fromCall;
    }
    else if (col == hvdcToCall || col == hvdcToGrid)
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
void WSJTXHVDecodesFrame::onThisPeriodTableClicked(const QModelIndex &index)
{
    QModelIndex sourceIndex = thisDecodesProxy_model->mapToSource(index);
    doPeriodTableClicked(sourceIndex);
}

void WSJTXHVDecodesFrame::onOtherPeriodTableClicked(const QModelIndex &index)
{
    QModelIndex sourceIndex = otherDecodesProxy_model->mapToSource(index);
    doPeriodTableClicked(sourceIndex);
}

