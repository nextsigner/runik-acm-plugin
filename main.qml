import QtQuick
import QtCore

// Prueba del plugin para elegir la salida de audio. Abrir este repositorio con Runik (Actualizar)
// descarga la última versión del plugin, lo carga y deja probar la música y la voz por cada salida.
Window {
    id: app
    visible: true
    width: 540
    height: 960
    visibility: Qt.platform.os === 'android' ? Window.FullScreen : Window.Windowed
    title: "Salidas de audio"
    color: 'black'

    readonly property string nombrePlugin: "runik-acm-plugin"
    property int fs: Math.min(width, height) * 0.06
    property var salidas: null
    property var musica: null
    property var voz: null
    property string estado: "Cargando..."
    readonly property bool listo: salidas !== null && musica !== null && voz !== null

    // Lo elegido queda guardado: la clave de una salida es siempre la misma
    Settings {
        id: cfg
        category: 'runik_acm'
        property string salidaMusica: ''
        property string salidaVoz: ''
    }

    Component.onCompleted: Qt.callLater(cargar)

    function cargar() {
        if (typeof plugins === 'undefined') {
            estado = "Esta versión de Runik no carga plugins. Hay que instalar la APK nueva."
            return
        }
        if (!plugins.cargar(nombrePlugin)) {
            estado = plugins.error
            return
        }
        try {
            salidas = Qt.createQmlObject('import runik.Acm; Salidas { }', app, 'salidas')
            musica = Qt.createQmlObject('import runik.Acm; Reproductor { }', app, 'musica')
            voz = Qt.createQmlObject('import runik.Acm; Voz { }', app, 'voz')
        } catch (e) {
            estado = "No se pudo iniciar el plugin: " + e
            return
        }
        musica.salida = cfg.salidaMusica
        voz.salida = cfg.salidaVoz
        musica.fuente = decodeURIComponent(Qt.resolvedUrl("demo/himno_alegria.wav").toString())
        musica.fallo.connect(avisar)
        voz.fallo.connect(avisar)
        estado = "Elegí una salida y probá"
    }

    function avisar(texto) {
        estado = texto
        if (typeof accesibilidad !== 'undefined') accesibilidad.anunciar(texto)
    }

    // Pasa a la salida siguiente: la que elija Android y después cada una de las conectadas
    function siguiente(clave) {
        let claves = ['']
        for (let i = 0; i < salidas.lista.length; i++) claves.push(salidas.lista[i].clave)
        return claves[(claves.indexOf(clave) + 1) % claves.length]
    }
    function cambiarMusica() {
        cfg.salidaMusica = siguiente(musica.salida)
        musica.salida = cfg.salidaMusica
        avisar("Música por: " + salidas.texto(musica.salida))
    }
    function cambiarVoz() {
        cfg.salidaVoz = siguiente(voz.salida)
        voz.salida = cfg.salidaVoz
        avisar("Voz por: " + salidas.texto(voz.salida))
    }
    function probarMusica() {
        if (musica.reproduciendo || musica.cargando) { musica.detener(); return }
        musica.reproducir()
    }
    function probarVoz() {
        if (voz.hablando) { voz.callar(); return }
        voz.decir("Hola. Esta es la voz de Runik. Fijate por qué parlante me escuchás.")
    }
    function probarLasDos() {
        if (!musica.reproduciendo && !musica.cargando) musica.reproducir()
        voz.decir("Uno, dos, tres. La música y la voz suenan al mismo tiempo, cada una por la salida que elegiste.")
    }

    // Texto que depende de salidas.lista, para que se actualice al conectar o desconectar
    function textoSalida(clave, lista) { return salidas ? salidas.texto(clave) : '' }

    component Texto: Text {
        width: parent ? parent.width : 100
        color: 'white'
        font.pixelSize: app.fs
        font.bold: true
        wrapMode: Text.WordWrap
        horizontalAlignment: Text.AlignHCenter
        Accessible.role: Accessible.StaticText
        Accessible.name: text
    }
    component Boton: Rectangle {
        id: boton
        property string texto: ""
        signal tocado()
        width: parent ? parent.width : 100
        height: Math.max(app.fs * 2.6, rotulo.contentHeight + app.fs)
        radius: app.fs * 0.3
        color: zona.pressed ? 'white' : 'black'
        border.color: 'white'
        border.width: 2
        opacity: enabled ? 1 : 0.4
        Text {
            id: rotulo
            anchors.centerIn: parent
            width: parent.width - app.fs
            text: boton.texto
            color: zona.pressed ? 'black' : 'white'
            font.pixelSize: app.fs
            font.bold: true
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            Accessible.ignored: true
        }
        MouseArea {
            id: zona
            anchors.fill: parent
            onClicked: boton.tocado()
        }
        Accessible.role: Accessible.Button
        Accessible.name: texto
        Accessible.focusable: true
        Accessible.onPressAction: if (boton.enabled) boton.tocado()
    }

    Flickable {
        anchors.fill: parent
        anchors.margins: app.fs
        contentWidth: width
        contentHeight: col.height
        clip: true
        Column {
            id: col
            width: parent.width
            spacing: app.fs * 0.6

            Texto { text: "Salidas de audio"; font.pixelSize: app.fs * 1.5 }
            Texto { text: app.estado }
            Texto {
                visible: app.listo
                text: app.listo ? "Salidas conectadas: " + app.salidas.lista.length : ""
            }

            Boton {
                enabled: app.listo
                texto: "Música por: " + (app.listo ? app.textoSalida(app.musica.salida, app.salidas.lista) : "")
                onTocado: app.cambiarMusica()
            }
            Boton {
                enabled: app.listo
                texto: app.listo && (app.musica.reproduciendo || app.musica.cargando) ? "PARAR MÚSICA" : "PROBAR MÚSICA"
                onTocado: app.probarMusica()
            }
            Texto {
                visible: text !== ""
                text: app.listo && app.musica.suenaPor !== "" ? "La música suena por: " + app.musica.suenaPor : ""
            }

            Boton {
                enabled: app.listo
                texto: "Voz por: " + (app.listo ? app.textoSalida(app.voz.salida, app.salidas.lista) : "")
                onTocado: app.cambiarVoz()
            }
            Boton {
                enabled: app.listo
                texto: app.listo && app.voz.hablando ? "CALLAR VOZ" : "PROBAR VOZ"
                onTocado: app.probarVoz()
            }
            Texto {
                visible: text !== ""
                text: app.listo && app.voz.suenaPor !== "" ? "La voz suena por: " + app.voz.suenaPor : ""
            }

            Boton {
                enabled: app.listo
                texto: "LAS DOS A LA VEZ"
                onTocado: app.probarLasDos()
            }
            Boton {
                enabled: app.listo
                texto: "Cambiar la salida de todo el celular"
                onTocado: if (!app.salidas.abrirSelector()) app.avisar("Android no pudo abrir el selector de salida")
            }
            Boton {
                texto: "CERRAR"
                onTocado: Qt.quit()
            }
        }
    }
}
