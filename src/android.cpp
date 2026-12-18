#include "android.h"

#include <QCoreApplication>

#include <cstdarg>

static QString motivo(JNIEnv *env)
{
    jthrowable e = env->ExceptionOccurred();
    if (!e)
        return QString();
    env->ExceptionClear();
    const QJniObject objeto = QJniObject::fromLocalRef(e);
    const QString texto = objeto.toString();
    return texto.isEmpty() ? QStringLiteral("error de Android") : texto;
}

QString Acm::llamar(const QJniObject &objeto, const char *metodo, const char *firma, ...)
{
    QJniEnvironment env;
    if (!objeto.isValid())
        return QStringLiteral("objeto de Android no válido");
    jclass clase = env->GetObjectClass(objeto.object());
    jmethodID id = env->GetMethodID(clase, metodo, firma);
    env->DeleteLocalRef(clase);
    if (!id)
        return motivo(env.jniEnv());
    va_list args;
    va_start(args, firma);
    env->CallVoidMethodV(objeto.object(), id, args);
    va_end(args);
    return motivo(env.jniEnv());
}

// Constantes de android.media.AudioDeviceInfo. Las que faltan no sirven para música:
// 1 auricular para llamadas, 7 Bluetooth de llamadas, 18 línea telefónica.
static QString tipoDeSalida(int t)
{
    switch (t) {
    case 2:                                 // TYPE_BUILTIN_SPEAKER
        return QStringLiteral("parlante");
    case 3: case 4:                         // TYPE_WIRED_HEADSET, TYPE_WIRED_HEADPHONES
        return QStringLiteral("auricular");
    case 8: case 23: case 26: case 27: case 30:   // A2DP, HEARING_AID, BLE_HEADSET, BLE_SPEAKER, BLE_BROADCAST
        return QStringLiteral("bluetooth");
    case 11: case 12: case 22:              // USB_DEVICE, USB_ACCESSORY, USB_HEADSET
        return QStringLiteral("usb");
    case 9: case 10: case 29:               // HDMI, HDMI_ARC, HDMI_EARC
        return QStringLiteral("hdmi");
    case 5: case 6: case 13: case 14: case 19: case 20: case 21: case 25: case 31:
        return QStringLiteral("otra");      // líneas, base, FM, AUX, red, BUS (autos), REMOTE_SUBMIX
    default:
        return QString();
    }
}

Salida Acm::describir(const QJniObject &aparato)
{
    Salida s;
    if (!aparato.isValid())
        return s;
    const int t = aparato.callMethod<jint>("getType");
    s.tipo = tipoDeSalida(t);
    if (s.tipo.isEmpty())
        return s;
    s.id = aparato.callMethod<jint>("getId");
    s.aparato = aparato;
    const QJniObject n = aparato.callObjectMethod("getProductName", "()Ljava/lang/CharSequence;");
    s.nombre = n.isValid() ? n.toString().trimmed() : QString();

    if (s.tipo == QLatin1String("parlante")) {
        // Android le pone el modelo del equipo: no hace falta para reconocerlo
        s.clave = s.tipo;
        s.texto = QStringLiteral("Parlante del equipo");
        return s;
    }
    if (s.tipo == QLatin1String("auricular"))
        s.texto = QStringLiteral("Auriculares con cable");
    else if (s.tipo == QLatin1String("bluetooth"))
        s.texto = QStringLiteral("Bluetooth ") + s.nombre;
    else if (s.tipo == QLatin1String("usb"))
        s.texto = QStringLiteral("USB ") + s.nombre;
    else if (s.tipo == QLatin1String("hdmi"))
        s.texto = QStringLiteral("HDMI ") + s.nombre;
    else
        s.texto = QStringLiteral("Salida ") + QString::number(t) + QLatin1Char(' ') + s.nombre;
    s.texto = s.texto.trimmed();
    s.clave = (s.tipo == QLatin1String("otra") ? s.tipo + QString::number(t) : s.tipo)
              + QLatin1Char(':') + s.nombre;
    return s;
}

QList<Salida> Acm::leerSalidas()
{
    QList<Salida> lista;
    QJniEnvironment env;
    const QJniObject contexto = QNativeInterface::QAndroidApplication::context();
    const QJniObject servicio = contexto.callObjectMethod(
        "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;",
        QJniObject::fromString(QStringLiteral("audio")).object<jstring>());
    if (!servicio.isValid())
        return lista;
    // AudioManager.GET_DEVICES_OUTPUTS = 2
    const QJniObject aparatos = servicio.callObjectMethod(
        "getDevices", "(I)[Landroid/media/AudioDeviceInfo;", jint(2));
    if (!aparatos.isValid())
        return lista;
    jobjectArray arreglo = static_cast<jobjectArray>(aparatos.object());
    const jsize n = env->GetArrayLength(arreglo);
    for (jsize i = 0; i < n; ++i) {
        const Salida s = describir(QJniObject::fromLocalRef(env->GetObjectArrayElement(arreglo, i)));
        if (s.clave.isEmpty())
            continue;
        bool repetida = false;
        for (const Salida &otra : std::as_const(lista))
            repetida = repetida || otra.clave == s.clave;
        if (!repetida)
            lista.append(s);
    }
    return lista;
}
