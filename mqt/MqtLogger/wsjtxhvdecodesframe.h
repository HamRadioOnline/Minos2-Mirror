#ifndef WSJTXHVDECODESFRAME_H
#define WSJTXHVDECODESFRAME_H

#include <QFrame>
#include <QMenu>

#include "htmldelegate.h"

class BaseContestLog;
class TSingleLogFrame;
class MinosTableView;
class decodeMessage;
class WsjtxFrame;
class WSJTXHVDecodesModel;
class WSJTXHVDecodesProxyModel;
class WSJTXHVThisPeriodDecodesProxyModel;
class WSJTXHVOtherPeriodDecodesProxyModel;

namespace Ui {
class WSJTXHVDecodesFrame;
}

class WSJTXHVDecodesFrame : public QFrame
{
    Q_OBJECT
    WsjtxFrame *wsjtxFrame = nullptr;
public:
    explicit WSJTXHVDecodesFrame(QWidget *parent = nullptr);
    ~WSJTXHVDecodesFrame();
    void initialise(WsjtxFrame *wsjtxFrame);
    void restoreWSJTXHVTableColumns();
    void saveWSJTXHVTableColumns();
    void scrollToTop();
    void doTimeChange();

    WSJTXHVDecodesModel * HVdecodes_model = nullptr;
    WSJTXHVDecodesProxyModel *HVDecodesProxy_model = nullptr;
    WSJTXHVThisPeriodDecodesProxyModel * thisDecodesProxy_model = nullptr;
    WSJTXHVOtherPeriodDecodesProxyModel * otherDecodesProxy_model = nullptr;

    QMenu columnsMenu;
    bool firstRestoreDone = false;
    bool inRestoreColumns = false;

    void doPeriodTableClicked(const QModelIndex &indx);
    void setTX(decodeMessage *tx);
    void onSetFont();
private:
    Ui::WSJTXHVDecodesFrame *ui;
    TSingleLogFrame *tslf = nullptr;
    QSharedPointer<HtmlDelegate> delegate;
    MinosTableView *lastHeaderRClick = nullptr;

    void doHideHVColumns();
    void doHideThisColumns();
    void doHideOtherColumns();
    void restoreSplitters();
private slots:
    void on_sectionResized(int, int , int);

    void on_HVtableView_clicked(const QModelIndex &index);

    void onHVtableView_customContextMenuRequested(const QPoint &pos);
    void onOtherableView_customContextMenuRequested(const QPoint &pos);
    void onThisTableView_customContextMenuRequested(const QPoint &pos);

    void onHVtableView_sectionMoved(int, int, int);

    void viewColumn();

    void on_doColumnChanges(BaseContestLog *b);
    void on_AfterLogContact(BaseContestLog *c);

    void on_splitter_splitterMoved(int, int);
    void on_doSplitterChanges(BaseContestLog *b);
    void do_reply(QModelIndex index);
    void onThisPeriodTableClicked(const QModelIndex &index);
    void onOtherPeriodTableClicked(const QModelIndex &index);
};

#endif // WSJTXHVDECODESFRAME_H
