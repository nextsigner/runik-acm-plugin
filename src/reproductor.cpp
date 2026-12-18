#include "reproductor.h"

#include <QCoreApplication>
#include <QDebug>
#include <QPointer>
#include <QThreadPool>
#include <QUrl>

#include <algorithm>

static constexpr int kPaso = 100;   // cada cuánto se mira el MediaPlayer, en ms

Reproductor::Reproductor(QObject *parent) : QObject(parent)
{
    m_reloj.setInterval(kPaso);
    connect(&m_reloj, &QTimer::timeout, this, &Reproductor::revisar);
}

Reproductor::~Reproductor()
{
    ++m_pedido;
    if (m_mp.isValid())
        Acm::llamar(m_mp, "release", "()V");
}

void Reproductor::setFuente(const QString &fuente)
{
    if (fuente == m_fuente)
        return;
    detener();
    m_fuente = fuente;
    emit fuenteChanged();
}

void Reproductor::setSalida(const QString &clave)
{
    if (clave == m_salida)
        return;
    m_salida = clave;
    emit salidaChanged();
    aplicarSalida();
}

void Reproductor::setVolumen(qreal v)
{
    v = std::clamp(v, qreal(0), qreal(1));
    if (v == m_volumen)
        return;
    m_volumen = v;
    emit volumenChanged();
    aplicarVolumen();
}

void Reproductor::setRepetir(bool v)
{
    if (v == m_repetir)
        return;
    m_repetir = v;
    emit repetirChanged();
    if (m_mp.isValid())
        Acm::llamar(m_mp, "setLooping", "(Z)V", jboolean(m_repetir));
}

// Prepara la fuente en otro hilo (una dirección de internet puede tardar) y empieza
void Reproductor::reproducir()
{
    if (m_cargando || m_reproduciendo)
        return;
    if (!m_error.isEmpty()) {
        m_error.clear();
        emit errorChanged();
    }
    if (m_mp.isValid()) {   // estaba en pausa
        empezar();
        return;
    }
    if (m_fuente.isEmpty()) {
        fallar(QStringLiteral("No hay ningún audio elegido"));
        return;
    }
    // MediaPlayer quiere una ruta común o una dirección http
    const QString origen = m_fuente.startsWith(QLatin1String("file:")) ? QUrl(m_fuente).toLocalFile() : m_fuente;
    const int pedido = ++m_pedido;
    const bool esVoz = m_esVoz;
    const QPointer<Reproductor> yo(this);
    setCargando(true);

    QThreadPool::globalInstance()->start([yo, origen, pedido, esVoz]() {
        const QJniObject mp("android/media/MediaPlayer");
        QString e;
        if (!mp.isValid()) {
            e = QStringLiteral("no se pudo crear el MediaPlayer");
        } else {
            // USAGE_MEDIA = 1; CONTENT_TYPE_SPEECH = 1, CONTENT_TYPE_MUSIC = 2
            const QJniObject b("android/media/AudioAttributes$Builder");
            b.callObjectMethod("setUsage", "(I)Landroid/media/AudioAttributes$Builder;", jint(1));
            b.callObjectMethod("setContentType", "(I)Landroid/media/AudioAttributes$Builder;", jint(esVoz ? 1 : 2));
            const QJniObject atributos = b.callObjectMethod("build", "()Landroid/media/AudioAttributes;");
            e = Acm::llamar(mp, "setAudioAttributes", "(Landroid/media/AudioAttributes;)V", atributos.object());
            if (e.isEmpty()) {
                const QJniObject ruta = QJniObject::fromString(origen);
                e = Acm::llamar(mp, "setDataSource", "(Ljava/lang/String;)V", ruta.object());
            }
            if (e.isEmpty())
                e = Acm::llamar(mp, "prepare", "()V");
            // Que el audio no se corte con la pantalla bloqueada (PARTIAL_WAKE_LOCK = 1)
            if (e.isEmpty()) {
                const QJniObject contexto = QNativeInterface::QAndroidApplication::context();
                Acm::llamar(mp, "setWakeMode", "(Landroid/content/Context;I)V", contexto.object(), jint(1));
            }
        }
        QMetaObject::invokeMethod(QCoreApplication::instance(), [yo, mp, e, pedido]() {
            if (yo && yo->m_pedido == pedido)
                yo->preparado(mp, e);
            else if (mp.isValid())
                Acm::llamar(mp, "release", "()V");   // se canceló mientras cargaba
        }, Qt::QueuedConnection);
    });
}

void Reproductor::preparado(const QJniObject &mp, const QString &e)
{
    setCargando(false);
    if (!e.isEmpty()) {
        if (mp.isValid())
            Acm::llamar(mp, "release", "()V");
        fallar(QStringLiteral("No se pudo abrir ") + m_fuente + QStringLiteral(": ") + e);
        return;
    }
    m_mp = mp;
    m_idAplicado = 0;
    setDuracion(std::max(0, int(m_mp.callMethod<jint>("getDuration"))));
    Acm::llamar(m_mp, "setLooping", "(Z)V", jboolean(m_repetir));
    aplicarVolumen();
    empezar();
}

void Reproductor::empezar()
{
    aplicarSalida();
    const QString e = Acm::llamar(m_mp, "start", "()V");
    if (!e.isEmpty()) {
        soltar();
        fallar(QStringLiteral("No se pudo reproducir: ") + e);
        return;
    }
    m_vueltas = 0;
    m_quieto = 0;
    setReproduciendo(true);
    m_reloj.start();
}

void Reproductor::pausar()
{
    if (m_cargando) {
        detener();
        return;
    }
    if (!m_reproduciendo)
        return;
    Acm::llamar(m_mp, "pause", "()V");
    m_reloj.stop();
    setReproduciendo(false);
}

void Reproductor::detener()
{
    ++m_pedido;
    setCargando(false);
    soltar();
    setPosicion(0);
}

void Reproductor::ir(int ms)
{
    if (!m_mp.isValid())
        return;
    ms = std::max(0, m_duracion > 0 ? std::min(ms, m_duracion) : ms);
    Acm::llamar(m_mp, "seekTo", "(I)V", jint(ms));
    setPosicion(ms);
}

void Reproductor::soltar()
{
    m_reloj.stop();
    if (m_mp.isValid())
        Acm::llamar(m_mp, "release", "()V");
    m_mp = QJniObject();
    m_idAplicado = 0;
    setSuenaPor(QString());
    setReproduciendo(false);
}

// Le pide a Android la salida elegida. Si no está conectada, suena por la normal, y se cambia
// sola cuando aparece (revisar() vuelve a llamar acá una vez por segundo).
void Reproductor::aplicarSalida()
{
    if (!m_mp.isValid())
        return;
    Salida elegida;
    if (!m_salida.isEmpty()) {
        const QList<Salida> salidas = Acm::leerSalidas();
        for (const Salida &s : salidas) {
            if (s.clave == m_salida)
                elegida = s;
        }
    }
    if (elegida.id == m_idAplicado)
        return;
    // Con null vuelve a decidir Android
    const bool ok = m_mp.callMethod<jboolean>("setPreferredDevice", "(Landroid/media/AudioDeviceInfo;)Z",
                                              elegida.aparato.object());
    if (ok)
        m_idAplicado = elegida.id;
}

void Reproductor::aplicarVolumen()
{
    // En una función con argumentos variables, un float viaja como double
    if (m_mp.isValid())
        Acm::llamar(m_mp, "setVolume", "(FF)V", double(m_volumen), double(m_volumen));
}

// MediaPlayer avisa el final y los errores con clases Java propias: acá se mira cada 100 ms
void Reproductor::revisar()
{
    if (!m_mp.isValid() || !m_reproduciendo)
        return;
    if (m_mp.callMethod<jboolean>("isPlaying")) {
        m_quieto = 0;
        setPosicion(m_mp.callMethod<jint>("getCurrentPosition"));
        if (m_vueltas++ % (1000 / kPaso) == 2) {
            aplicarSalida();
            const QJniObject real = m_mp.callObjectMethod("getRoutedDevice", "()Landroid/media/AudioDeviceInfo;");
            setSuenaPor(Acm::describir(real).texto);
        }
        return;
    }
    if (++m_quieto < 2)
        return;
    // Dejó de sonar: terminó, o se cortó mucho antes del final
    const bool cortado = m_duracion > 0 && m_posicion < m_duracion - 2000;
    soltar();
    if (cortado) {
        fallar(QStringLiteral("El audio se cortó"));
        return;
    }
    setPosicion(0);
    emit terminado();
}

void Reproductor::fallar(const QString &e)
{
    qWarning() << "Acm:" << e;
    if (e != m_error) {
        m_error = e;
        emit errorChanged();
    }
    emit fallo(e);
}

void Reproductor::setReproduciendo(bool v)
{
    if (v == m_reproduciendo)
        return;
    m_reproduciendo = v;
    emit reproduciendoChanged();
}

void Reproductor::setCargando(bool v)
{
    if (v == m_cargando)
        return;
    m_cargando = v;
    emit cargandoChanged();
}

void Reproductor::setPosicion(int ms)
{
    if (ms == m_posicion)
        return;
    m_posicion = ms;
    emit posicionChanged();
}

void Reproductor::setDuracion(int ms)
{
    if (ms == m_duracion)
        return;
    m_duracion = ms;
    emit duracionChanged();
}

void Reproductor::setSuenaPor(const QString &texto)
{
    if (texto == m_suenaPor)
        return;
    m_suenaPor = texto;
    emit suenaPorChanged();
}
