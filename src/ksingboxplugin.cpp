#include "ksingboxplugin.h"
#include "clashclient.h"
#include "connectionmodel.h"

#include <qqml.h>

void KsingboxPlugin::registerTypes(const char *uri)
{
    qmlRegisterType<ClashClient>(uri, 1, 0, "ClashClient");
    qmlRegisterUncreatableType<ConnectionModel>(
        uri, 1, 0, "ConnectionModel",
        QStringLiteral("ConnectionModel is owned by ClashClient"));
}
