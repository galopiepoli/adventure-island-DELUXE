# Adventure Island Deluxe para Android

Este port conserva el motor C++ y los modos de escritorio: campaña principal con tres partidas, Boss Rush, selector de niveles, editor, importación y exportación de campañas, Deluxe Settings, panorámico 16:9 y mandos físicos. Añade cruceta, A, B, Start, Select y pausa táctiles. Los menús y el editor aceptan toques.

Android se mantiene en modo individual. La primera vez que abrís el APK, Android solicita `Adventure Island Classic (Europe).nes` mediante su selector de archivos. El juego verifica que sea el volcado PAL esperado (65.552 bytes, SHA-256 `540ae932219bb24f4b290c80e7e87ea33e9c8305704229b2aad02dc5e517ad11`) y lo copia al almacenamiento privado de la app. El APK no contiene la ROM. Las siguientes aperturas usan esa copia. Si la app se desinstala o se borran sus datos, se debe seleccionar de nuevo.

Las partidas, los ajustes y el taller se guardan en el almacenamiento privado de Android. En **Taller → Archivos**, **Elegir archivo del teléfono** importa un `.ail` o `.aic`; **Exportar nivel** y **Exportar campaña** abren el selector de destino de Android. El botón **II** de la esquina superior derecha pausa. Un mando Bluetooth o USB usa el mapeo de Deluxe Settings.

## Compilar

Necesitás Java 17 o 21, Android SDK Platform 34, Build Tools 34.0.0, NDK 26.3.11579264, Python 3 y una copia propia de la ROM PAL. El script descarga SDL2 2.32.8, genera el código C++ desde la ROM y compila un APK optimizado firmado con la clave local de desarrollo, con `arm64-v8a` y `x86_64`.

```sh
export ANDROID_HOME=/ruta/al/android-sdk
export ROM_PATH='/ruta/Adventure Island Classic (Europe).nes'
./android/build-apk.sh
```

El resultado es `AdventureIslandDeluxe-Android.apk` en la raíz. Para instalarlo: `adb install -r AdventureIslandDeluxe-Android.apk`. El archivo `generated/Island.cpp`, la ROM y el SDK quedan fuera del repositorio.

La interfaz conserva el diseño horizontal y requiere Android 6.0 o posterior. La experiencia táctil está pensada para jugar en horizontal. La validación automatizada cubre la compilación del APK y las pruebas del motor compartido; la comodidad en distintos tamaños de pantalla requiere comprobación en dispositivos reales.
