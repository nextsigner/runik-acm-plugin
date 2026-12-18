#include "plugin.h"
#include "reproductor.h"
#include "salidas.h"
#include "voz.h"
#include <qqml.h>

bool RunikAcmPlugin::registrar()
{
    static const char modulo[] = "runik.Acm";
    return qmlRegisterType<Salidas>(modulo, 1, 0, "Salidas") >= 0
           && qmlRegisterType<Reproductor>(modulo, 1, 0, "Reproductor") >= 0
           && qmlRegisterType<Voz>(modulo, 1, 0, "Voz") >= 0;
}
