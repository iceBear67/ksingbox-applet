#ifndef KSINGBOXPLUGIN_H
#define KSINGBOXPLUGIN_H

#include <QQmlExtensionPlugin>

class KsingboxPlugin : public QQmlExtensionPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)

public:
    void registerTypes(const char *uri) override;
};

#endif
