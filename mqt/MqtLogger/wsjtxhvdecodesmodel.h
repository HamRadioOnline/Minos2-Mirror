#ifndef WSJTXHVDECODESMODEL_H
#define WSJTXHVDECODESMODEL_H

#include <QAbstractItemModel>
#include <QRegularExpression>
#include "htmldelegate.h"

class decodeMessage;

enum HVDecodeColumns
{
    hvdcId,
    hvdcTime, hvdcSnr, hvdcDT, hvdcDF, hvdcMd, hvdcConfidence, hvdcLive,
    hvdcSeq, hvdcPoints, hvdcBearing,
    hvdcFromCall, hvdcFromGrid, hvdcToCall, hvdcToGrid,
    hvdcMessage, hvdcMaxVal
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
    QString confidence_string (bool low_confidence) const;
    QString live_string (bool off_air) const;

    QString client_id_;
    QString call_;
    QRegularExpression base_call_re_;
    int rx_df_;

public:
    QSharedPointer<HtmlDelegate> delegate;
    QVector<decodeMessage> *messages = nullptr;
    explicit WSJTXHVDecodesModel ();

    Q_SLOT void add_decode ();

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

#endif // WSJTXHVDECODESMODEL_H
