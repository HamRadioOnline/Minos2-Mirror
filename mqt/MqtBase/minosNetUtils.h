#ifndef NETUTILS_H
#define NETUTILS_H

#include <QHostInfo>

class QLineEdit;
bool isHostLocal(const QString &host);
bool processNetAddress(QLineEdit* networkAddBox, QString& netAddress, bool& radioValueChanged, bool allowEmpty = false);

#endif // NETUTILS_H
