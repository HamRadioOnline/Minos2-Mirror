#include <QApplication>
#include <QSettings>
#include <QList>

#include "AppStartup.h"
#include "QtUtils.h"
//#include "delayedaction.h"
#include "minospanel.h"


MinosPanel::MinosPanel(QWidget *parent ) : QFrame(parent)
{
    connect(&appStart, &AppStart::fontChanged,
            this, &MinosPanel::onFontChanged,
            Qt::QueuedConnection);
}

void MinosPanel::setPanelFont()
{
    panelFont = QApplication::font();
    int pfontSize = panelFont.pointSize();
    int newSize = (pfontSize * fontsize)/100.0;
    int cursize = font().pointSize();
    if (newSize != cursize)
    {
        panelFont.setPointSize(newSize);
        setFont(panelFont);
        update();

        // force setFont to propagate
        QList<QWidget *> l = findChildren<QWidget *>();

        for ( auto const &object: QASCONST(l) )
        {
            object->setFont(panelFont);
            object->update();
        }
        onSetFont();
    }
 }
void MinosPanel::onFontChanged()
{
    setPanelFont();
}
void MinosPanel::setFontsize(int newFontsize)
{
    fontsize = newFontsize;
}
int MinosPanel::getFontsize() const
{
    return fontsize;
}

QFont MinosPanel::getPanelFont() const
{
    return panelFont;
}

void MinosPanel::onSetFont()
{ }
