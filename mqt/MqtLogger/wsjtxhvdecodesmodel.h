#ifndef WSJTXHVDECODESMODEL_H
#define WSJTXHVDECODESMODEL_H

#include <QAbstractItemModel>
#include <QSortFilterProxyModel>
#include "htmldelegate.h"

class decodeMessage;

enum HVDecodeColumns
{
    hvdcTime, hvdcMessage, hvdcSnr, hvdcDT, hvdcDF, hvdcMd,
    hvdcSeq, hvdcPoints, hvdcBearing,
    hvdcFromCall, hvdcFromGrid, hvdcToCall, hvdcToGrid,
    hvdcMaxVal
};
namespace
{
class HVDecodeHeading
{
public:
    const char * text;
    Qt::AlignmentFlag alignment;
};
}
class BaseContestLog;
class WSJTXHVDecodesModel
    : public QAbstractItemModel
{
    Q_OBJECT

private:

    static HVDecodeHeading const headings[hvdcMaxVal];

    QString client_id_;
    QString call_;
    int rx_df_;

public:
    QRegularExpression base_call_re_;
    QSharedPointer<HtmlDelegate> delegate;
    QVector<decodeMessage> *messages = nullptr;
    void classify(int i);
    int messageBase = 0;
    explicit WSJTXHVDecodesModel ();

    void doTimeChange();
    void add_decode ();

    void de_call (QString const&);
    void rx_df (int);
    QVariant data (QModelIndex const& proxy_index, int role = Qt::DisplayRole) const override;
    virtual QVariant headerData (int section, Qt::Orientation orientation,
                                int role = Qt::DisplayRole) const override;
    QModelIndex index( int row, int column,
                      const QModelIndex &parent = QModelIndex() ) const Q_DECL_OVERRIDE;
    QModelIndex parent( const QModelIndex &index ) const Q_DECL_OVERRIDE;

    int rowCount( const QModelIndex &parent = QModelIndex() ) const Q_DECL_OVERRIDE;
    int columnCount( const QModelIndex &parent = QModelIndex() ) const Q_DECL_OVERRIDE;

    void clear();
};

class WSJTXHVDecodesProxyModel:public QSortFilterProxyModel
{

public:
    WSJTXHVDecodesProxyModel();
    ~WSJTXHVDecodesProxyModel();
protected:
    virtual bool filterAcceptsRow(int source_row, const QModelIndex &source_parent) const override;
    virtual bool lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const override;
};
class WSJTXHVThisPeriodDecodesProxyModel:public QSortFilterProxyModel
{

public:
    WSJTXHVThisPeriodDecodesProxyModel();
    ~WSJTXHVThisPeriodDecodesProxyModel();
protected:
    virtual bool filterAcceptsRow(int source_row, const QModelIndex &source_parent) const override;
    virtual bool lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const override;
};
class WSJTXHVOtherPeriodDecodesProxyModel:public QSortFilterProxyModel
{

public:
    WSJTXHVOtherPeriodDecodesProxyModel();
    ~WSJTXHVOtherPeriodDecodesProxyModel();
protected:
    virtual bool filterAcceptsRow(int source_row, const QModelIndex &source_parent) const override;
    virtual bool lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const override;
};

#endif // WSJTXHVDECODESMODEL_H
