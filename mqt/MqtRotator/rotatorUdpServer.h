/////////////////////////////////////////////////////////////////////////////
// $Id$
//
// PROJECT NAME 		Minos Amateur Radio Control and Logging System
//
// Copyright        (c) D. G. Balharrie M0DGB/G8FKH 2026
//
//  Rotator UDP Server to listen to PST Rotator Commands from KST4Contest
//
/////////////////////////////////////////////////////////////////////////////

#ifndef ROTATORUDPSERVER_H
#define ROTATORUDPSERVER_H

#include <QObject>
#include <QHostAddress>
#include <QUdpSocket>

class RotatorUdpServer : public QObject
{
    Q_OBJECT
public:
    explicit RotatorUdpServer(QObject *parent = nullptr);
    bool startServer(quint16 port = 12060,
                     const QHostAddress &address = QHostAddress(QHostAddress::LocalHost));
    void stopServer();
    bool isRunning() const;
    QString errorString() const;
    void enableTraceComms(bool enable);
    void setAllowExternalControl(bool enabled);

    void enableSendBearingToKST4(bool enabled);
public slots:
    void updateBearing(int bearing);
    void invalidateBearing();

signals:
    void bearingRequested(int bearing);
    void stopRequested();


private slots:
    void processPendingDatagrams();

private:
    QUdpSocket *udpSocket;
    int currentBearing = 0;
    bool bearingValid = false;
    bool allowExternalControl = false;
    bool enableSendBearingToKST4Flag = false;
    bool traceComms = false;
};

#endif // ROTATORUDPSERVER_H
