#include "voz.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QStandardPaths>
#include <QtEndian>

#include <algorithm>

Voz::Voz(QObject *parent) : QObject(parent), m_idioma(QStringLiteral("es_AR"))
{
    m_reproductor.setEsVoz(true);
    connect(&m_reproductor, &Reproductor::salidaChanged, this, &Voz::salidaChanged);
    connect(&m_reproductor, &Reproductor::suenaPorChanged, this, &Voz::suenaPorChanged);
    connect(&m_reproductor, &Reproductor::volumenChanged, this, &Voz::volumenChanged);
    connect(&m_reproductor, &Reproductor::terminado, this, [this]() {
        borrarArchivo();
        setPaso(Paso::Nada);
        emit terminado();
    });
    connect(&m_reproductor, &Reproductor::fallo, this, [this](const QString &e) {
        borrarArchivo();
        fallar(e);
    });
    m_limite.setSingleShot(true);
    m_limite.setInterval(15000);
    connect(&m_limite, &QTimer::timeout, this, [this]() {
        callar();
        fallar(QStringLiteral("El motor de voz de Android no respondió"));
    });

    m_motor = new QTextToSpeech(this);
    m_motor->setLocale(QLocale(m_idioma));
    connect(m_motor, &QTextToSpeech::stateChanged, this, &Voz::cambioMotor);
}

Voz::~Voz()
{
    m_reproductor.disconnect(this);
    m_motor->disconnect(this);
    m_reproductor.detener();
    borrarArchivo();
}

void Voz::setVelocidad(qreal v)
{
    v = std::clamp(v, qreal(-1), qreal(1));
    if (v == m_velocidad)
        return;
    m_velocidad = v;
    emit velocidadChanged();
}

void Voz::setIdioma(const QString &idioma)
{
    if (idioma == m_idioma)
        return;
    m_idioma = idioma;
    emit idiomaChanged();
}

void Voz::decir(const QString &texto)
{
    callar();
    if (texto.trimmed().isEmpty())
        return;
    if (!m_error.isEmpty()) {
        m_error.clear();
        emit errorChanged();
    }
    m_texto = texto;
    setPaso(Paso::EsperandoMotor);
    m_limite.start();
    if (m_motor->state() == QTextToSpeech::Ready)
        sintetizar();
}

void Voz::callar()
{
    ++m_turno;   // lo que llegue tarde del motor se descarta
    m_limite.stop();
    const Paso antes = m_paso;
    setPaso(Paso::Nada);
    if (antes == Paso::Sintetizando)
        m_motor->stop();
    m_reproductor.detener();
    borrarArchivo();
}

void Voz::cambioMotor(QTextToSpeech::State estado)
{
    if (estado == QTextToSpeech::Error) {
        if (m_paso == Paso::EsperandoMotor || m_paso == Paso::Sintetizando)
            fallar(QStringLiteral("Falló el motor de voz: ") + m_motor->errorString());
        return;
    }
    if (estado != QTextToSpeech::Ready)
        return;
    if (m_paso == Paso::EsperandoMotor)
        sintetizar();               // recién ahora terminó de iniciarse
    else if (m_paso == Paso::Sintetizando)
        sonar();                    // ya llegó todo el sonido de la frase
}

void Voz::sintetizar()
{
    if (!m_motor->engineCapabilities().testFlag(QTextToSpeech::Capability::Synthesize)) {
        fallar(QStringLiteral("El motor de voz de este equipo no permite elegir la salida"));
        return;
    }
    m_sonido.clear();
    m_formato = QAudioFormat();
    m_motor->setLocale(QLocale(m_idioma));
    m_motor->setRate(m_velocidad);
    setPaso(Paso::Sintetizando);
    const int turno = ++m_turno;
    m_motor->synthesize(m_texto, this, [this, turno](const QAudioFormat &formato, const QByteArray &datos) {
        if (turno != m_turno)
            return;
        m_formato = formato;
        m_sonido.append(datos);
        m_limite.start();   // sigue respondiendo
    });
}

// Los 44 bytes del comienzo de un WAV
static QByteArray cabecera(const QAudioFormat &f, quint32 bytes)
{
    QByteArray c;
    const auto n32 = [&c](quint32 v) { v = qToLittleEndian(v); c.append(reinterpret_cast<const char *>(&v), 4); };
    const auto n16 = [&c](quint16 v) { v = qToLittleEndian(v); c.append(reinterpret_cast<const char *>(&v), 2); };
    c.append("RIFF", 4);
    n32(36 + bytes);
    c.append("WAVEfmt ", 8);
    n32(16);
    n16(f.sampleFormat() == QAudioFormat::Float ? 3 : 1);
    n16(quint16(f.channelCount()));
    n32(quint32(f.sampleRate()));
    n32(quint32(f.sampleRate() * f.bytesPerFrame()));
    n16(quint16(f.bytesPerFrame()));
    n16(quint16(f.bytesPerSample() * 8));
    c.append("data", 4);
    n32(bytes);
    return c;
}

void Voz::sonar()
{
    m_limite.stop();
    if (!m_formato.isValid() || m_sonido.isEmpty()) {
        fallar(QStringLiteral("El motor de voz no devolvió sonido"));
        return;
    }
    const QString carpeta = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(carpeta);
    // Un nombre por proceso y por frase: puede haber varias voces y varias ventanas de Runik
    static int numero = 0;
    m_archivo = carpeta + QStringLiteral("/acm_voz_%1_%2.wav").arg(QCoreApplication::applicationPid()).arg(++numero);
    QFile f(m_archivo);
    const bool ok = f.open(QIODevice::WriteOnly)
                    && f.write(cabecera(m_formato, quint32(m_sonido.size()))) == 44
                    && f.write(m_sonido) == m_sonido.size()
                    && f.flush();
    f.close();
    m_sonido.clear();
    if (!ok) {
        borrarArchivo();
        fallar(QStringLiteral("No se pudo guardar el sonido de la voz"));
        return;
    }
    setPaso(Paso::Sonando);
    m_reproductor.setFuente(m_archivo);
    m_reproductor.reproducir();
}

void Voz::borrarArchivo()
{
    if (!m_archivo.isEmpty())
        QFile::remove(m_archivo);
    m_archivo.clear();
}

void Voz::fallar(const QString &e)
{
    m_limite.stop();
    setPaso(Paso::Nada);
    if (e != m_error) {
        m_error = e;
        emit errorChanged();
    }
    emit fallo(e);
}

void Voz::setPaso(Paso p)
{
    m_paso = p;
    const bool h = p != Paso::Nada;
    if (h == m_hablando)
        return;
    m_hablando = h;
    emit hablandoChanged();
}
