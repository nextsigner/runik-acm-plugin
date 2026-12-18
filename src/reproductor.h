#ifndef ACM_REPRODUCTOR_H
#define ACM_REPRODUCTOR_H

#include <QObject>
#include <QString>
#include <QTimer>

#include "android.h"

// Tipo QML "Reproductor" (import runik.Acm): reproduce un audio por la salida elegida.
// Usa android.media.MediaPlayer. Ver README.md
class Reproductor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString fuente READ fuente WRITE setFuente NOTIFY fuenteChanged)
    Q_PROPERTY(QString salida READ salida WRITE setSalida NOTIFY salidaChanged)
    Q_PROPERTY(QString suenaPor READ suenaPor NOTIFY suenaPorChanged)
    Q_PROPERTY(qreal volumen READ volumen WRITE setVolumen NOTIFY volumenChanged)
    Q_PROPERTY(bool repetir READ repetir WRITE setRepetir NOTIFY repetirChanged)
    Q_PROPERTY(bool reproduciendo READ reproduciendo NOTIFY reproduciendoChanged)
    Q_PROPERTY(bool cargando READ cargando NOTIFY cargandoChanged)
    Q_PROPERTY(int posicion READ posicion NOTIFY posicionChanged)
    Q_PROPERTY(int duracion READ duracion NOTIFY duracionChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit Reproductor(QObject *parent = nullptr);
    ~Reproductor() override;

    QString fuente() const { return m_fuente; }
    void setFuente(const QString &fuente);
    QString salida() const { return m_salida; }
    void setSalida(const QString &clave);
    QString suenaPor() const { return m_suenaPor; }
    qreal volumen() const { return m_volumen; }
    void setVolumen(qreal v);
    bool repetir() const { return m_repetir; }
    void setRepetir(bool v);
    bool reproduciendo() const { return m_reproduciendo; }
    bool cargando() const { return m_cargando; }
    int posicion() const { return m_posicion; }
    int duracion() const { return m_duracion; }
    QString error() const { return m_error; }

    void setEsVoz(bool v) { m_esVoz = v; }   // solo para Voz

    Q_INVOKABLE void reproducir();
    Q_INVOKABLE void pausar();
    Q_INVOKABLE void detener();
    Q_INVOKABLE void ir(int ms);

signals:
    void fuenteChanged();
    void salidaChanged();
    void suenaPorChanged();
    void volumenChanged();
    void repetirChanged();
    void reproduciendoChanged();
    void cargandoChanged();
    void posicionChanged();
    void duracionChanged();
    void errorChanged();
    void terminado();
    void fallo(const QString &error);

private:
    void preparado(const QJniObject &mp, const QString &e);
    void empezar();
    void soltar();
    void aplicarSalida();
    void aplicarVolumen();
    void revisar();
    void fallar(const QString &e);
    void setReproduciendo(bool v);
    void setCargando(bool v);
    void setPosicion(int ms);
    void setDuracion(int ms);
    void setSuenaPor(const QString &texto);

    QJniObject m_mp;             // MediaPlayer ya preparado, o no válido
    QTimer m_reloj;
    QString m_fuente;
    QString m_salida;
    QString m_suenaPor;
    QString m_error;
    qreal m_volumen = 1;
    bool m_repetir = false;
    bool m_esVoz = false;
    bool m_reproduciendo = false;
    bool m_cargando = false;
    int m_posicion = 0;
    int m_duracion = 0;
    int m_pedido = 0;            // para descartar una preparación vieja
    int m_idAplicado = 0;        // salida puesta en m_mp (0 = la que elija Android)
    int m_vueltas = 0;
    int m_quieto = 0;
};

#endif // ACM_REPRODUCTOR_H
