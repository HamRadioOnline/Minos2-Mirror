#ifndef WSJTXDECODESFRAME_H
#define WSJTXDECODESFRAME_H

#include <QFrame>
#include <QMenu>

#include "htmldelegate.h"

class BaseContestLog;
class TSingleLogFrame;
class MinosTableView;
class WsjtxFrame;
class DecodesModel;

namespace Ui {
class WSJTXDecodesFrame;
}

class WSJTXDecodesFrame : public QFrame
{
    Q_OBJECT
    WsjtxFrame *wsjtxFrame = nullptr;
public:
    explicit WSJTXDecodesFrame(QWidget *parent = nullptr);
    ~WSJTXDecodesFrame();
    void initialise(WsjtxFrame *wsjtxFrame);
    void restoreWSJTXTableColumns();
    void saveWSJTXTableColumns();
    void scrollToBottom();
    void onSetFont();

    DecodesModel * decodes_model_ = nullptr;
    QMenu columnsMenu;
    bool firstRestoreDone = false;
    bool inRestoreColumns = false;

private:
    Ui::WSJTXDecodesFrame *ui;
    TSingleLogFrame *tslf = nullptr;
    QSharedPointer<HtmlDelegate> delegate;

    void doHideColumns();
private slots:
    void on_sectionResized(int, int , int);

    void on_decodes_table_view__clicked(const QModelIndex &index);
    void ondecodes_table_view__customContextMenuRequested(const QPoint &pos);
    void ondecodes_table_view__sectionMoved(int, int, int);

    void viewColumn();

    void on_doColumnChanges(BaseContestLog *b);
    void on_AfterLogContact(BaseContestLog *c);
    void do_reply(QModelIndex index);
};

#endif // WSJTXDECODESFRAME_H
