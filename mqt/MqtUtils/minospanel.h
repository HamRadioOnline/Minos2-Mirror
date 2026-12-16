#ifndef MINOSPANEL_H
#define MINOSPANEL_H

#include <QFrame>

class MinosPanel : public QFrame
{
    Q_OBJECT
public:
    explicit MinosPanel(QWidget *parent = nullptr);

    virtual void setPanelFont();
    int getFontsize() const;

    QFont getPanelFont() const;

    void setFontsize(int newFontsize);
    virtual void onSetFont();

private slots:
    void onFontChanged();
private:
    int fontsize = 100;
    QFont panelFont;
};

#endif // MINOSPANEL_H
