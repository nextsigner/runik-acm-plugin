# Plugin para elegir la salida de audio en Runik (se carga en tiempo de ejecución).
# Compilar con el mismo Qt que Runik (6.11.1). Ver README.md
TEMPLATE = lib
CONFIG += plugin c++17 hide_symbols release
CONFIG -= debug debug_and_release
QT = core qml multimedia texttospeech
TARGET = runikacm

!android: error("runik-acm-plugin solo se compila para Android: usar compilar.sh")

HEADERS += src/android.h src/salidas.h src/reproductor.h src/voz.h src/plugin.h
SOURCES += src/android.cpp src/salidas.cpp src/reproductor.cpp src/voz.cpp src/plugin.cpp
OTHER_FILES += plugin.json README.md compilar.sh main.qml

# Páginas de 16k (Android 15/16), igual que Runik
QMAKE_LFLAGS += -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384
