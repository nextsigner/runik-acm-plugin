# runik-acm-plugin

Plugin para [Runik](https://github.com/nextsigner/runik) que **elige por qué salida suena cada audio**:
el parlante del celular, un parlante o auricular Bluetooth, auriculares con cable, USB o HDMI.
**ACM** quiere decir *Audio Channel Manager*, administrador de canales de audio.

Sirve, por ejemplo, para que la música de un juego salga por el parlante Bluetooth mientras la voz que
guía sale por el celular.

Runik es una aplicación de Android que abre apps hechas en QML desde GitHub. Este plugin está escrito en
C++ y Runik lo descarga y lo carga mientras funciona: no va dentro de la APK.

## Probarlo

1. **Instalar Runik** desde [Runik Releases](https://github.com/nextsigner/runik/releases/latest):
   - `..._arm64-v8a.apk`: celulares de 64 bits, casi todos los actuales.
   - `..._armeabi-v7a.apk`: equipos de 32 bits, como algunas radios Android de auto.
2. Abrir Runik, escribir `https://github.com/nextsigner/runik-acm-plugin` y tocar **Actualizar**.
3. Conectar un parlante Bluetooth, elegir una salida para la música y otra para la voz, y tocar
   **LAS DOS A LA VEZ**.

Debajo de cada prueba se lee por dónde está sonando de verdad. Así también se actualiza el plugin en el
teléfono: si ya se había usado una versión anterior, cerrar Runik y volver a abrirlo.

## Qué se puede y qué no

- Android deja elegir la salida **de cada reproductor**, no la de una app entera. El plugin cambia solo lo
  que suena con sus tipos `Reproductor` y `Voz`. Un `MediaPlayer` o un `TextToSpeech` común sigue
  saliendo por donde decida Android.
- Es un pedido: Android puede no cumplirlo. `suenaPor` dice la salida real.
- Dos salidas a la vez depende del celular.
- Una **tele por Smart Connect, Roku o Chromecast** solo se puede elegir si aparece en la lista, y muchas
  veces Android no la muestra como salida. Para eso está `abrirSelector()`.
- No incluye el auricular interno, el de las llamadas: Android no lo usa para música.

## Usarlo en una app

```qml
import QtQuick

Window {
    id: app
    visible: true
    property var salidas: null
    property var musica: null
    property var voz: null

    Component.onCompleted: {
        if (plugins.cargar("runik-acm-plugin")) { crear(); return }
        plugins.instalado.connect(function (nombre, ok, error) {
            if (nombre !== "runik-acm-plugin") return
            if (ok) crear(); else console.log(error)
        })
        plugins.instalar("runik-acm-plugin")
    }
    function crear() {
        salidas = Qt.createQmlObject("import runik.Acm; Salidas { }", app)
        musica = Qt.createQmlObject("import runik.Acm; Reproductor { }", app)
        voz = Qt.createQmlObject("import runik.Acm; Voz { }", app)

        musica.salida = salidas.buscar("bluetooth")   // "" si no hay: la que elija Android
        musica.fuente = "/sdcard/Music/tema.mp3"
        musica.reproducir()

        voz.salida = "parlante"
        voz.decir("La música sale por el Bluetooth y yo por el celular")
    }
}
```

El `import` va dentro de `createQmlObject`, después de cargar el plugin: si está arriba del archivo,
la app no abre.

### `Salidas`: qué hay conectado

| Miembro | Para qué |
|---|---|
| `lista` | Salidas conectadas: `[{clave, tipo, nombre, texto}]`. Se actualiza sola al conectar o desconectar, en unos 2 segundos. |
| `buscar(tipo)` | Clave de la primera de ese tipo, o `""`. Tipos: `parlante`, `auricular`, `bluetooth`, `usb`, `hdmi`, `otra`. |
| `texto(clave)` | Nombre para mostrar. |
| `conectada(clave)` | Verdadero si está conectada ahora. |
| `revisar()` | Actualiza la lista en el momento. |
| `abrirSelector()` | Abre el selector de salida de Android (desde Android 14) o los ajustes de Bluetooth. Cambia la salida **de todo el celular**, también la de las apps que no usan el plugin. |

La `clave` de una salida (ej. `bluetooth:JBL GO`) es siempre la misma, así que se puede guardar en un
`Settings`.

### `Reproductor`: música y sonidos

| Miembro | Para qué |
|---|---|
| `fuente` | Archivo (ruta o `file://`) o dirección `http`. mp3, wav, ogg, flac, m4a. |
| `salida` | Clave de la salida. `""` = la que elija Android. Se puede cambiar mientras suena. |
| `suenaPor` | Por dónde está sonando de verdad, en texto. |
| `reproducir()`, `pausar()`, `detener()`, `ir(ms)` | Control. |
| `volumen` | De 0 a 1. |
| `repetir` | Vuelve a empezar al terminar. |
| `reproduciendo`, `cargando`, `posicion`, `duracion`, `error` | Estado. Tiempos en milisegundos. |
| `terminado()`, `fallo(error)` | Señales. |

Si la salida elegida no está conectada, suena por la normal. Cuando se conecta, pasa sola.

### `Voz`: texto a voz

| Miembro | Para qué |
|---|---|
| `decir(texto)` | Habla. Corta lo que estaba diciendo. |
| `callar()` | Corta. |
| `salida`, `suenaPor`, `volumen` | Igual que en `Reproductor`. |
| `velocidad` | De -1 a 1 (0 = normal). Vale desde la frase siguiente. |
| `idioma` | Ej. `es_AR`, que es el que viene puesto. |
| `hablando`, `error` | Estado. |
| `terminado()`, `fallo(error)` | Señales. |

La voz de Android la reproduce otra aplicación y no se le puede elegir la salida. Por eso `Voz` primero
genera el sonido de la frase completa y después la toca: hay una pequeña demora antes de cada frase, mayor
cuanto más larga sea.

## Compilar

Con el **mismo Qt que Runik** (6.11.1) y los kits de Android:

```sh
git pull
sh compilar.sh        # 64 y 32 bits (o: sh compilar.sh 64)
git add lib
git commit -m "Plugin compilado"
git push
```

Si no encuentra Qt o el NDK:

```sh
QT=/ruta/a/Qt/6.11.1 ANDROID_NDK_ROOT=/ruta/al/ndk sh compilar.sh
```

Los `.so` compilados tienen que quedar subidos en `lib/`, porque de ahí los descarga Runik.

## Enlaces

- [Descargar Runik](https://github.com/nextsigner/runik/releases/latest)
- [Código de Runik](https://github.com/nextsigner/runik) y [cómo se hacen los plugins](https://github.com/nextsigner/runik/blob/main/PLUGINS.md)
- Otros plugins: [runik-fluidsynth-plugin](https://github.com/nextsigner/runik-fluidsynth-plugin) (sonido MIDI) y
  [runik-audio-record-plugin](https://github.com/nextsigner/runik-audio-record-plugin) (grabar el micrófono)
