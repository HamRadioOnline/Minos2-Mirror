#include "cutils.h"
#include "WsjtxDecode.h"
//#include "MTrace.h"
#include "wsjtxhvdecodesmodel.h"

/*
  We want:

  Message
  "Answerable" - i.e. CQ or call to me
  potential points difference
  distance
  bearing



  click to populate rotator
  double click to reply

  set "auto" to reply to the "best available" over the minimum distance


  reply to CQ (who can be working someone)
           Tail ender (calls me while I'm working someone else) - pref at 73 or RR73 stage
           one of several responses to my CQ

  Then let WSJT-X "auto seq" manage the QSO

  Just because I am CQing doesn't mean I have to take replies - I can respond to a CQer instead

  All this has to happen after decode transitions true to false, at which point we have all the decodes

  Do we need a whitelist(work if available)/blacklist(ignore)?

  What about EU contest mode? Can  we tell? and so ignore/not ignore as appropriate.

  We need to "age" decodes ?? no more than 10 decode periods?

  What about the other modes?

  */
HVDecodeHeading const WSJTXHVDecodesModel::headings[hvdcMaxVal] = {

    {QT_TR_NOOP ("Start Time"), Qt::AlignLeft},
    {QT_TR_NOOP ("Message"), Qt::AlignLeft},
    {QT_TR_NOOP ("Snr"), Qt::AlignLeft},
    {QT_TR_NOOP ("DT"), Qt::AlignLeft},
    {QT_TR_NOOP ("DF"), Qt::AlignLeft},
    {QT_TR_NOOP ("Mode"),Qt::AlignLeft},

    {QT_TR_NOOP ("Seq"),Qt::AlignLeft},
    {QT_TR_NOOP ("points"),Qt::AlignLeft},
    {QT_TR_NOOP ("brg"),Qt::AlignLeft},

    {QT_TR_NOOP ("Call"), Qt::AlignLeft},
    {QT_TR_NOOP ("Grid"), Qt::AlignLeft},
    {QT_TR_NOOP ("To Call"), Qt::AlignLeft},
    {QT_TR_NOOP ("To Grid"), Qt::AlignLeft},

};

void WSJTXHVDecodesModel::classify(int i)
{
    (*messages)[i].classify(base_call_re_);
}

WSJTXHVDecodesModel::WSJTXHVDecodesModel ()
    : QAbstractItemModel (), rx_df_ (-1)
{
    int column {0};
    for (auto const& heading : headings)
    {
        bool res = setHeaderData (column++, Qt::Horizontal, tr(heading.text));
        Q_UNUSED(res)
    }
}

void WSJTXHVDecodesModel::doTimeChange()
{
    messageBase = messages->size();
}

void WSJTXHVDecodesModel::add_decode ()
{
    beginResetModel();
    endResetModel();
}

// split on first '/' and return the larger portion or the whole if
// there is no '/'
static QString base_callsign (QString callsign)
{
    auto slash_pos = callsign.indexOf ('/');
    if (slash_pos >= 0)
    {
        auto right_size = callsign.size () - slash_pos - 1;
        if (right_size>= slash_pos)
        {
            callsign = callsign.mid (slash_pos + 1);
        }
        else
        {
            callsign = callsign.left (slash_pos);
        }
    }
    return callsign.toUpper ();
}


void WSJTXHVDecodesModel::de_call (QString const& call)
{
    // sets up my call
    if (call != call_)
    {
        beginResetModel ();
        if (call.size ())
        {
            base_call_re_.setPattern ("[^A-Z0-9]*" + base_callsign (call) + "[^A-Z0-9]*");
        }
        else
        {
            base_call_re_.setPattern (QString {});
        }
        call_ = call;
        endResetModel ();
    }
}

void WSJTXHVDecodesModel::rx_df (int df)
{
    // sets up my delta frequency
    if (df != rx_df_)
    {
        beginResetModel ();
        rx_df_ = df;
        endResetModel ();
    }
}

// WSJT-X highlighting for decodes
//struct HighlightInfo final
//{
//  Highlight type_;
//  bool enabled_;
//  QBrush foreground_;
//  QBrush background_;
//};
// colours are #AARRGGBB
//case Highlight::CQ: return "CQ in message";
//case Highlight::MyCall: return "My Call in message";
//case Highlight::Tx: return "Transmitted message";
//case Highlight::DXCC: return "New DXCC";
//case Highlight::DXCCBand: return "New DXCC on Band";
//case Highlight::Grid: return "New Grid";
//case Highlight::GridBand: return "New Grid on Band";
//case Highlight::Call: return "New Call";
//case Highlight::CallBand: return "New Call on Band";
//case Highlight::Continent: return "New Continent";
//case Highlight::ContinentBand: return "New Continent on Band";
//case Highlight::CQZone: return "New CQ Zone";
//case Highlight::CQZoneBand: return "New CQ Zone on Band";
//case Highlight::ITUZone: return "New ITU Zone";
//case Highlight::ITUZoneBand: return "New ITU Zone on Band";
//case Highlight::LotW: return "LotW User";

//QList<DecodeHighlightingModel::HighlightInfo> const DecodeHighlightingModel::impl::defaults_ = {
//  {Highlight::MyCall, true, {}, {{0xff, 0x66, 0x66}}}
//  , {Highlight::Continent, true, {}, {{0xff, 0x00, 0x63}}}
//  , {Highlight::ContinentBand, true, {}, {{0xff, 0x99, 0xc2}}}
//  , {Highlight::CQZone, true, {}, {{0xff, 0xbf, 0x00}}}
//  , {Highlight::CQZoneBand, true, {}, {{0xff, 0xe4, 0x99}}}
//  , {Highlight::ITUZone, false, {}, {{0xa6, 0xff, 0x00}}}
//  , {Highlight::ITUZoneBand, false, {}, {{0xdd, 0xff, 0x99}}}
//  , {Highlight::DXCC, true, {}, {{0xff, 0x00, 0xff}}}
//  , {Highlight::DXCCBand, true, {}, {{0xff, 0xaa, 0xff}}}
//  , {Highlight::Grid, false, {}, {{0xff, 0x80, 0x00}}}
//  , {Highlight::GridBand, false, {}, {{0xff, 0xcc, 0x99}}}
//  , {Highlight::Call, false, {}, {{0x00, 0xff, 0xff}}}
//  , {Highlight::CallBand, false, {}, {{0x99, 0xff, 0xff}}}
//  , {Highlight::LotW, false, {{0x99, 0x00, 0x00}}, {}}
//  , {Highlight::CQ, true, {}, {{0x66, 0xff, 0x66}}}
//  , {Highlight::Tx, true, {}, {{Qt::yellow}}}
//};

QVariant WSJTXHVDecodesModel::data (QModelIndex const& pindex, int role) const
{
    if (!messages)
    {
        return QVariant();
    }
    const decodeMessage &msg = messages->at(messageBase + pindex.row());
    if (role == Qt::BackgroundRole)
    {
        QColor c ( 0, 0, 0);
        switch (pindex.column ())
        {
        case hvdcPoints:
        case hvdcBearing:
        case hvdcFromCall:
        case hvdcFromGrid:
        case hvdcToCall:
        case hvdcToGrid:
        case hvdcDT:
        case hvdcDF:
        case hvdcSnr:
        case hvdcMessage:
        {
            if (msg.txrx == eTX)
            {
                c = QColor(Qt::yellow);
            }
            else if (base_call_re_.pattern ().size ()
                     && msg.message.contains (base_call_re_))
            {
                // my call in message - colour red(ish)
                c = QColor(0x00FF80C0).lighter(115);
            }
            else if (msg.mstage == emsCQ)
            {
                if (msg.points > 0)
                {
                    if (msg.bonus || msg.mults)
                    {
                        // brown(ish) - new multiplier/bonus
                        c = (QColor (0xff, 0xcc, 0x99).lighter(115));
                    }
                    else
                    {
                        // blue(ish) - new call on band
                        c = (QColor (0x99, 0xff, 0xff));
                    }
                }
                else
                {
                    // CQ call in message - colour green(ish)
                    c = (QColor (0x66, 0xff, 0x66));
                }
            }
        }
        break;

        case hvdcTime:
            break;

        default:
            break;
        }
        if (c != (QColor (0, 0, 0)))
            return c;

        return QVariant();
    }
    if (role == Qt::DisplayRole)
    {
        QString line;
        QColor fcolor;
        if (base_call_re_.pattern ().size ()
            && msg.message.contains (base_call_re_))
        {
            fcolor = Qt::white;
        }
        switch (pindex.column())
        {
        case hvdcTime:
            line = msg.time.toString ("hh:mm:ss");
            break;
        case hvdcSnr:
            line =  QString::number(msg.snr);
            break;
        case hvdcDT:
            line =  QString::number (static_cast<double>( msg.delta_time));
            break;
        case hvdcDF:
            line =  QString::number(msg.delta_frequency);
            break;
        case hvdcMd:
            line =  msg.mode;
            break;
        case hvdcSeq:
            line =  msg.getMStage();
            break;

        case hvdcPoints:
        {
            if (msg.txrx == eTX)
            {
                line = "";
                break;
            }
            bool highlight = false;

            if (msg.mstage != emsCQ && msg.mstage != emsGrid && msg.mstage != ems73 && msg.mstage != emsRRR )
            {
                line = "";
                break;
            }

            if (msg.fromCsret == ERR_DUPCS)
            {
                line = "(wkd)";
                break;
            }
            if ((msg.mstage == ems73 || msg.mstage == emsRRR))
            {
                if (msg.toCall.getFullCall() == call_ )
                {
                    line = "";
                    break;
                }
            }
            if (msg.points <= 0)
            {
                line = "";
                break;
            }
            QString points = QString::number(msg.points);

            if (msg.bonus)
            {
                highlight = true;
                points += " (b+" + QString::number(msg.bonus) + ")";
            }
            if (msg.mults)
            {
                highlight = true;
                points += " (m*" + QString::number(msg.mults) + ")";
            }
            line = points;
            if (highlight && fcolor != Qt::white)
            {
                fcolor = Qt::red;
            }
            return  line;
        }
        case hvdcBearing:
            if (msg.txrx == eTX)
            {
                line = "";
                break;
            }

            if (msg.mstage != emsCQ && msg.mstage != emsGrid && msg.mstage != ems73 && msg.mstage != emsRRR)
            {
                line = "";
                break;
            }
            if (msg.points <= 0)
            {
                line = "";
                break;
            }
            if (msg.fromCsret == ERR_DUPCS)
            {
                line = "";
                break;
            }
            line = QString::number(msg.bearing);
            break;

        case hvdcFromCall:
        {
            if (msg.txrx == eTX)
            {
                line = "";
                break;
            }

            QString call = msg.fromCall.getFullCall();

            bool worked = msg.fromCsret == ERR_DUPCS;
            QString col;
            if (worked)
            {
                col = HtmlFontColour(Qt::gray);
                call = col + call + HtmlFontColour(Qt::black);
            }
            line = call;
        }
        break;

        case hvdcFromGrid:
            if (msg.txrx == eTX)
            {
                line = "";
                break;
            }
            line = msg.fromGrid.getLoc();
            break;
        case hvdcToCall:
        {
            if (msg.txrx == eTX)
            {
                line = "";
                break;
            }

            QString call = msg.toCall.getFullCall();
            bool worked = msg.toCsret == ERR_DUPCS;
            QString col;
            if (worked)
            {
                col = HtmlFontColour(Qt::gray);
                call = col + call + HtmlFontColour(Qt::black);
            }
            line = call;
            break;
        }
        case hvdcToGrid:
            if (msg.txrx == eTX)
            {
                line = "";
                break;
            }
            line = msg.toGrid.getLoc();
            break;

        case hvdcMessage:
            line = escapeXML( msg.message );
            break;

        }
        if (!line.isEmpty() && fcolor != QColor(0, 0, 0, 0))
        {
            line = HtmlFontColour(fcolor) + "<b>" + line;
        }
        return line;
    }

    return QVariant();
}

QVariant WSJTXHVDecodesModel::headerData (int section, Qt::Orientation orientation,
                                  int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole)
    {
        QString h = tr(headings[ section ].text);
        return h;
    }
    else if (role == Qt::TextAlignmentRole)
    {
        return headings[ section ].alignment;
    }
    else if (orientation == Qt::Vertical && role == Qt::SizeHintRole)
    {
        if (delegate)
        {
            QString s = data(index(section, 0), Qt::DisplayRole).toString();
            QSize r = delegate->docSize(s);
            r.setWidth(0);
            return r;
        }
    }
    return QVariant();

}
QModelIndex WSJTXHVDecodesModel::index( int row, int column, const QModelIndex &parent) const
{
    if ( row < 0 || row >= rowCount() || ( parent.isValid() && parent.column() != 0 ) )
        return QModelIndex();

    return createIndex( row, column );
}

QModelIndex WSJTXHVDecodesModel::parent( const QModelIndex &/*index*/ ) const
{
    return QModelIndex();
}

int WSJTXHVDecodesModel::rowCount( const QModelIndex &/*parent*/ ) const
{
    return messages->size() - messageBase;
}

int WSJTXHVDecodesModel::columnCount( const QModelIndex &/*parent*/ ) const
{
    return  hvdcMaxVal;
}
void WSJTXHVDecodesModel::clear()
{
    beginResetModel();
    messageBase = 0;
    messages->clear();
    endResetModel();
}
//============================================================================================
WSJTXHVDecodesProxyModel::WSJTXHVDecodesProxyModel()
{}

WSJTXHVDecodesProxyModel::~WSJTXHVDecodesProxyModel()
{}

bool WSJTXHVDecodesProxyModel::filterAcceptsRow(int source_row, const QModelIndex &/*source_parent*/) const
{
    QAbstractItemModel *aim = sourceModel();
    WSJTXHVDecodesModel *dm = dynamic_cast<WSJTXHVDecodesModel *>(aim);

    auto dc = &(*(dm->messages))[dm->messageBase + source_row];

    if (dc->txrx == eTX) // show our own TX messages
    {
        // BUT they won't appear?
        return true;
    }
    else if (dc->myCallIncluded)
    {
        // message to us
        return true;
    }

    if (dc->fromWorked)
    {
        return false;
    }
    if (dc->canReply)
    {
        return true;
    }
    return false;
}

bool WSJTXHVDecodesProxyModel::lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const
{
    //Model Indices are to the SOURCE model

    QAbstractItemModel *aim = sourceModel();
    WSJTXHVDecodesModel *dm = dynamic_cast<WSJTXHVDecodesModel *>(aim);

    const decodeMessage &dcl = dm->messages->at(dm->messageBase + source_left.row());
    const decodeMessage &dcr = dm->messages->at(dm->messageBase + source_right.row());

    // we want left < right
    // worked from calls and so on should have already gone
    /*
     ordering
            contains my call
            new mult/bonus
            the rest in points order
     */

    if (dcl.txrx == eTX && dcr.txrx != eTX)
    {
        return true;
    }
    if (dcl.txrx != eTX && dcr.txrx == eTX)
    {
        return false;
    }

    if (dcl.myCallIncluded && !dcr.myCallIncluded)
    {
        //trace ("mycall " + dcl.message + "|" + dcr.message + " true");
        // our call appears in the left message only
        return true;
    }
    if (!dcl.myCallIncluded && dcr.myCallIncluded)
    {
        //trace ("mycall2 " + dcl.message + "|" + dcr.message + " true");
        // our call appears in the left message only
        return false;
    }
    if (dcl.mstage == emsCQ && dcr.mstage != emsCQ)
    {
        return true;
    }
    if (dcl.mstage != emsCQ && dcr.mstage == emsCQ)
    {
        return false;
    }
    if ((dcl.bonus || dcl.mults) != (dcr.bonus || dcr.mults))
    {
        //trace ("bonus1 " + dcl.message + "|" + dcr.message + " " + makeStr(dcl.bonus || dcl.mults));
        return (dcl.bonus || dcl.mults);   // mults/bonuses always first
    }
    if ((dcl.bonus || dcl.mults) == (dcr.bonus || dcr.mults))
    {
        //trace ("bonus2 " + dcl.message + "|" + dcr.message + " " + makeStr(dcl.points > dcr.points));
        return dcl.points > dcr.points;
    }

    //trace ("at end " + dcl.message + "|" + dcr.message + " " + makeStr(false));
    return false;
}

//============================================================================================
WSJTXHVThisPeriodDecodesProxyModel::WSJTXHVThisPeriodDecodesProxyModel()
{}

WSJTXHVThisPeriodDecodesProxyModel::~WSJTXHVThisPeriodDecodesProxyModel()
{}

bool WSJTXHVThisPeriodDecodesProxyModel::filterAcceptsRow(int source_row, const QModelIndex &/*source_parent*/) const
{
    QAbstractItemModel *aim = sourceModel();
    WSJTXHVDecodesModel *dm = dynamic_cast<WSJTXHVDecodesModel *>(aim);
    const decodeMessage &dc = dm->messages->at(dm->messageBase + source_row);

    if (dc.txrx == eTX)
    {
        return false;
    }
    if (dc.myCallIncluded)
    {
        // message to us
        return false;
    }

    if (dc.fromWorked)
    {
        //return false;
    }
    if (dc.canReply)
    {
        return false;
    }
    return true;
}

bool WSJTXHVThisPeriodDecodesProxyModel::lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const
{
    //Model Indices are to the SOURCE model
    // looking at "frpm" calls

    QAbstractItemModel *aim = sourceModel();
    WSJTXHVDecodesModel *dm = dynamic_cast<WSJTXHVDecodesModel *>(aim);

    const decodeMessage &dcl = dm->messages->at(dm->messageBase + source_left.row());
    const decodeMessage &dcr = dm->messages->at(dm->messageBase + source_right.row());

    // we want left < right

    if (dcl.fromWorked != dcr.fromWorked)
    {
        // worked should always be further down
        return !dcl.fromWorked ;
    }
    if ((dcl.bonus || dcl.mults) != (dcr.bonus || dcr.mults))
    {
        return (dcl.bonus || dcl.mults);   // mults/bonuses always first
    }
    if ((dcl.bonus || dcl.mults) == (dcr.bonus || dcr.mults))
    {
        // highest points to the top
        return dcl.points > dcr.points;
    }

    return false;
}
//============================================================================================
WSJTXHVOtherPeriodDecodesProxyModel::WSJTXHVOtherPeriodDecodesProxyModel()
{}

WSJTXHVOtherPeriodDecodesProxyModel::~WSJTXHVOtherPeriodDecodesProxyModel()
{}

bool WSJTXHVOtherPeriodDecodesProxyModel::filterAcceptsRow(int source_row, const QModelIndex &/*source_parent*/) const
{
    QAbstractItemModel *aim = sourceModel();
    WSJTXHVDecodesModel *dm = dynamic_cast<WSJTXHVDecodesModel *>(aim);
    const decodeMessage &dc = dm->messages->at(dm->messageBase + source_row);

    if (dc.txrx == eTX)
    {
        return false;
    }
    if (dc.myCallIncluded)
    {
        // message to us
        return false;
    }

    if (dc.fromWorked)
    {
        //return false;
    }
    if (dc.canReply)
    {
        return false;
    }
    return true;
}

bool WSJTXHVOtherPeriodDecodesProxyModel::lessThan(const QModelIndex &source_left, const QModelIndex &source_right) const
{
    //Model Indices are to the SOURCE model
    // looking at "frpm" calls

    QAbstractItemModel *aim = sourceModel();
    WSJTXHVDecodesModel *dm = dynamic_cast<WSJTXHVDecodesModel *>(aim);

    const decodeMessage &dcl = dm->messages->at(dm->messageBase + source_left.row());
    const decodeMessage &dcr = dm->messages->at(dm->messageBase + source_right.row());

    // we want left < right
    if (dcl.fromWorked != dcr.fromWorked)
    {
        return !dcl.fromWorked ;
    }
    if ((dcl.bonus || dcl.mults) != (dcr.bonus || dcr.mults))
    {
        return (dcl.bonus || dcl.mults);   // mults/bonuses always first
    }
    if ((dcl.bonus || dcl.mults) == (dcr.bonus || dcr.mults))
    {
        // highest points to the top
        return dcl.points > dcr.points;
    }

    return false;
}
