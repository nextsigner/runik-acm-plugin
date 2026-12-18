#include "salidas.h"
#include "android.h"

#include <QCoreApplication>
#include <QVariantMap>

Salidas::Salidas(QObject *parent) : QObject(parent)
{
    // Android avisa los cambios con una clase Java propia, que un plugin no puede traer:
    // se vuelve a mirar cada 2 segundos
    connect(&m_reloj, &QTimer::timeout, this, &Salidas::revisar);
    m_reloj.start(2000);
    revisar();
}

void Salidas::revisar()
{
    QVariantList nueva;
    const QList<Salida> salidas = Acm::leerSalidas();
    for (const Salida &s : salidas) {
        nueva.append(QVariantMap{{QStringLiteral("clave"), s.clave},
                                 {QStringLiteral("tipo"), s.tipo},
                                 {QStringLiteral("nombre"), s.nombre},
                                 {QStringLiteral("texto"), s.texto}});
    }
    if (nueva == m_lista)
        return;
    m_lista = nueva;
    emit listaChanged();
}

QString Salidas::buscar(const QString &tipo) const
{
    for (const QVariant &v : m_lista) {
        const QVariantMap s = v.toMap();
        if (s.value(QStringLiteral("tipo")).toString() == tipo)
            return s.value(QStringLiteral("clave")).toString();
    }
    return QString();
}

QString Salidas::texto(const QString &clave) const
{
    if (clave.isEmpty())
        return QStringLiteral("La que elija Android");
    for (const QVariant &v : m_lista) {
        const QVariantMap s = v.toMap();
        if (s.value(QStringLiteral("clave")).toString() == clave)
            return s.value(QStringLiteral("texto")).toString();
    }
    return clave.section(QLatin1Char(':'), 1) + QStringLiteral(" (desconectada)");
}

bool Salidas::conectada(const QString &clave) const
{
    for (const QVariant &v : m_lista) {
        if (v.toMap().value(QStringLiteral("clave")).toString() == clave)
            return true;
    }
    return false;
}

// Cambia la salida de todo el equipo, también la de las apps que no usan este plugin.
// Desde Android 14 es el selector de salida. En los anteriores, los ajustes de Bluetooth.
bool Salidas::abrirSelector()
{
    const QJniObject contexto = QNativeInterface::QAndroidApplication::context();
    if (QNativeInterface::QAndroidApplication::sdkVersion() >= 34) {
        const QJniObject router = QJniObject::callStaticObjectMethod(
            "android/media/MediaRouter2", "getInstance",
            "(Landroid/content/Context;)Landroid/media/MediaRouter2;", contexto.object());
        if (router.isValid() && router.callMethod<jboolean>("showSystemOutputSwitcher"))
            return true;
    }
    const QJniObject pedido("android/content/Intent", "(Ljava/lang/String;)V",
                            QJniObject::fromString(QStringLiteral("android.settings.BLUETOOTH_SETTINGS")).object<jstring>());
    return Acm::llamar(contexto, "startActivity", "(Landroid/content/Intent;)V", pedido.object()).isEmpty();
}
