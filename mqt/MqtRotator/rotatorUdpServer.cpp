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

#include "rotatorUdpServer.h"

#include <QNetworkDatagram>
#include <QRegularExpression>
#include <QtMath>
#include <cmath>
#include "MTrace.h"

RotatorUdpServer::RotatorUdpServer(QObject *parent)
    : QObject(parent), udpSocket(new QUdpSocket(this))
{
    connect(udpSocket, &QUdpSocket::readyRead, this, &RotatorUdpServer::processPendingDatagrams);
}

bool RotatorUdpServer::startServer(quint16 port, const QHostAddress &address)
{
    stopServer();
    if (port == 0 || port == 65535)
    {
        trace(QStringLiteral("RotatorUdpServer: invalid command port"));
        return false;
    }
    if (!udpSocket->bind(address, port, QAbstractSocket::DontShareAddress))
    {
        trace(QStringLiteral("RotatorUdpServer: bind failed: ") + errorString());
        return false;
    }

    trace(QStringLiteral("RotatorUdpServer: listening on %1:%2").arg(address.toString()).arg(port));
    return true;
}

void RotatorUdpServer::stopServer()
{
    udpSocket->close();
    invalidateBearing();
}

bool RotatorUdpServer::isRunning() const
{
    return udpSocket->state() == QAbstractSocket::BoundState;
}

void RotatorUdpServer::enableTraceComms(bool enable)
{
    traceComms = enable;
}

void RotatorUdpServer::enableSendBearingToKST4(bool enabled)
{
    enableSendBearingToKST4Flag = enabled;
}

QString RotatorUdpServer::errorString() const
{
    return udpSocket->errorString();
}

void RotatorUdpServer::setAllowExternalControl(bool enabled)
{
    allowExternalControl = enabled;
}

void RotatorUdpServer::updateBearing(int bearing)
{
    currentBearing = ((bearing % 360) + 360) % 360;
    bearingValid = true;
}

void RotatorUdpServer::invalidateBearing()
{
    bearingValid = false;
}

void RotatorUdpServer::processPendingDatagrams()
{
    static const QRegularExpression azimuthCommand(
        QStringLiteral("^<PST><AZIMUTH>([0-9]+(?:\\.[0-9]+)?)</AZIMUTH></PST>$"));

    while (udpSocket->hasPendingDatagrams())
    {
        const QNetworkDatagram datagram = udpSocket->receiveDatagram();
        if (!datagram.isValid() || datagram.data().size() > 1024)
            continue;

        const QString msg = QString::fromLatin1(datagram.data()).trimmed();
        QByteArray response;
        const bool azimuthQuery = msg == QStringLiteral("<PST>AZ?</PST>");
        const bool modeQuery = msg == QStringLiteral("<PST>MODE?</PST>");
        if (traceComms || (!azimuthQuery && !modeQuery))
            trace(QStringLiteral("RotatorUdpServer RX: ") + msg);

        if (azimuthQuery)
        {
            if (bearingValid)
                response = QStringLiteral("AZ:%1\r")
                    .arg(static_cast<double>(currentBearing), 0, 'f', 1).toLatin1();
        }
        else if (modeQuery)
        {
            response = "MODE:0\r";
        }
        else if (allowExternalControl)
        {
            if (msg == QStringLiteral("<PST><STOP>1</STOP></PST>"))
                emit stopRequested();
            else
            {
                const auto match = azimuthCommand.match(msg);
                if (bearingValid && match.hasMatch())
                {
                    bool ok = false;
                    const double bearing = match.captured(1).toDouble(&ok);
                    if (ok && std::isfinite(bearing) && bearing >= 0.0 && bearing < 360.0)
                        emit bearingRequested(qRound(bearing) % 360);
                }
            }
        }

        if (!response.isEmpty())
        {
            if (udpSocket->writeDatagram(response, datagram.senderAddress(),
                                         datagram.senderPort()) < 0)
                trace(QStringLiteral("RotatorUdpServer TX error: ") + errorString());
            else if (traceComms)
                trace(QStringLiteral("RotatorUdpServer TX: ") + QString::fromLatin1(response).trimmed());
        }
    }
}
