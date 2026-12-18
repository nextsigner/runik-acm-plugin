#ifndef ACM_SALIDAS_H
#define ACM_SALIDAS_H

#include <QObject>
#include <QTimer>
#include <QVariantList>

// Tipo QML "Salidas" (import runik.Acm): las salidas de audio conectadas. Ver README.md
class Salidas : public QObject
{
    Q_OBJECT
    // [{clave, tipo, nombre, texto}, ...]
    Q_PROPERTY(QVariantList lista READ lista NOTIFY listaChanged)

public:
    explicit Salidas(QObject *parent = nullptr);

    QVariantList lista() const { return m_lista; }

    Q_INVOKABLE void revisar();
    Q_INVOKABLE QString buscar(const QString &tipo) const;   // clave de la primera de ese tipo, o ""
    Q_INVOKABLE QString texto(const QString &clave) const;
    Q_INVOKABLE bool conectada(const QString &clave) const;
    Q_INVOKABLE bool abrirSelector();                        // selector de salida de Android

signals:
    void listaChanged();

private:
    QTimer m_reloj;
    QVariantList m_lista;
};

#endif // ACM_SALIDAS_H
