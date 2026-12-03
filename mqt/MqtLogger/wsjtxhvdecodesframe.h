#ifndef WSJTXHVDECODESFRAME_H
#define WSJTXHVDECODESFRAME_H

#include <QFrame>
#include <QMenu>

#include "htmldelegate.h"

class BaseContestLog;
class TSingleLogFrame;
class MinosTableView;
class WsjtxFrame;
class DecodesModel;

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
    void restoreWSJTXTableColumns();
    void saveWSJTXTableColumns();
    void scrollToBottom();

    DecodesModel * decodes_model_ = nullptr;
    QMenu columnsMenu;
    bool firstRestoreDone = false;
    bool inRestoreColumns = false;

private:
    Ui::WSJTXHVDecodesFrame *ui;
    TSingleLogFrame *tslf = nullptr;
    BaseContestLog *ct = nullptr;
    QSharedPointer<HtmlDelegate> delegate;

    void do_reply(QModelIndex index);
private slots:
    void on_sectionResized(int, int , int);

    void on_HVtableView_clicked(const QModelIndex &index);
    void onHVtableView_customContextMenuRequested(const QPoint &pos);
    void onHVtableView_sectionMoved(int, int, int);

    void viewColumn();

    void on_doColumnChanges(BaseContestLog *b);
    void on_AfterLogContact(BaseContestLog *c);

};

#endif // WSJTXHVDECODESFRAME_H
