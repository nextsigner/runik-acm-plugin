#ifndef ACM_VOZ_H
#define ACM_VOZ_H

#include <QAudioFormat>
#include <QByteArray>
#include <QObject>
#include <QTextToSpeech>
#include <QTimer>

#include "reproductor.h"

// Tipo QML "Voz" (import runik.Acm): texto a voz por la salida elegida. Ver README.md
// La voz normal la reproduce otra app de Android y no se le puede elegir la salida. Por eso
// acá se pide el sonido de la frase, se guarda en un WAV y lo toca un Reproductor.
class Voz : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString salida READ salida WRITE setSalida NOTIFY salidaChanged)
    Q_PROPERTY(QString suenaPor READ suenaPor NOTIFY suenaPorChanged)
    Q_PROPERTY(qreal volumen READ volumen WRITE setVolumen NOTIFY volumenChanged)
    Q_PROPERTY(qreal velocidad READ velocidad WRITE setVelocidad NOTIFY velocidadChanged)
    Q_PROPERTY(QString idioma READ idioma WRITE setIdioma NOTIFY idiomaChanged)
    Q_PROPERTY(bool hablando READ hablando NOTIFY hablandoChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit Voz(QObject *parent = nullptr);
    ~Voz() override;

    QString salida() const { return m_reproductor.salida(); }
    void setSalida(const QString &clave) { m_reproductor.setSalida(clave); }
    QString suenaPor() const { return m_reproductor.suenaPor(); }
    qreal volumen() const { return m_reproductor.volumen(); }
    void setVolumen(qreal v) { m_reproductor.setVolumen(v); }
    qreal velocidad() const { return m_velocidad; }
    void setVelocidad(qreal v);
    QString idioma() const { return m_idioma; }
    void setIdioma(const QString &idioma);
    bool hablando() const { return m_hablando; }
    QString error() const { return m_error; }

    Q_INVOKABLE void decir(const QString &texto);   // corta lo que se estaba diciendo
    Q_INVOKABLE void callar();

signals:
    void salidaChanged();
    void suenaPorChanged();
    void volumenChanged();
    void velocidadChanged();
    void idiomaChanged();
    void hablandoChanged();
    void errorChanged();
    void terminado();
    void fallo(const QString &error);

private:
    enum class Paso { Nada, EsperandoMotor, Sintetizando, Sonando };

    void cambioMotor(QTextToSpeech::State estado);
    void sintetizar();
    void sonar();
    void borrarArchivo();
    void fallar(const QString &e);
    void setPaso(Paso p);

    Reproductor m_reproductor;
    QTextToSpeech *m_motor = nullptr;
    QTimer m_limite;             // el motor no avisa todos sus errores
    Paso m_paso = Paso::Nada;
    QString m_texto;
    QString m_idioma;
    QString m_archivo;
    QString m_error;
    QAudioFormat m_formato;
    QByteArray m_sonido;
    qreal m_velocidad = 0;
    bool m_hablando = false;
    int m_turno = 0;
};

#endif // ACM_VOZ_H
