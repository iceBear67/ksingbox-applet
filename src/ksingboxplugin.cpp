#include "ksingboxplugin.h"
#include "clashclient.h"

#include <qqml.h>

void KsingboxPlugin::registerTypes(const char *uri)
{
    qmlRegisterType<ClashClient>(uri, 1, 0, "ClashClient");
}
