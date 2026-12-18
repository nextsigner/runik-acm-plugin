#ifndef ACM_ANDROID_H
#define ACM_ANDROID_H

#include <QList>
#include <QString>

#include <jni.h>
#include <QJniEnvironment>
#include <QJniObject>

// Lo que el plugin le pide a Android, por JNI (un plugin no puede traer clases Java propias).

// Una salida de audio conectada
struct Salida
{
    int id = 0;          // número que le da Android: cambia al reconectar
    QString clave;       // "tipo:nombre", ej. "bluetooth:JBL GO": es siempre la misma, se puede guardar
    QString tipo;        // parlante, auricular, bluetooth, usb, hdmi u otra
    QString nombre;      // nombre del aparato
    QString texto;       // para mostrar o leer en voz alta
    QJniObject aparato;  // android.media.AudioDeviceInfo
};

namespace Acm {

// Salidas por las que puede sonar música, en el orden de Android
QList<Salida> leerSalidas();
// Describe un AudioDeviceInfo. clave queda vacía si no sirve para música.
Salida describir(const QJniObject &aparato);

// Llama a un método void de Java. Devuelve el motivo si lanzó una excepción, o vacío.
// (QJniObject::callMethod la descarta y no deja saber si falló.)
QString llamar(const QJniObject &objeto, const char *metodo, const char *firma, ...);

} // namespace Acm

#endif // ACM_ANDROID_H
