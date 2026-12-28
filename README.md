# Adventure Island Deluxe

**Galo Nicolas Piepoli Thierry**

Derivación para Windows y Linux del [port en C++ de Adventure Island Classic](https://github.com/galopiepoli/Adventure-Island-Nes-C-). Conserva el motor PAL y añade una portada, menús en español, un taller de niveles, Boss Rush y tres partidas de campaña.

## Para jugar

Extraé el paquete completo. En Windows, abrí `AdventureIslandDeluxe.exe` y elegí tu copia de `Adventure Island Classic (Europe).nes`. En Linux necesitás SDL2 y un entorno compatible con el ejecutable x86-64. Si tu distribución usa otra versión de las bibliotecas del sistema, podés compilar desde el código fuente.

```sh
./AdventureIslandDeluxe "/ruta/Adventure Island Classic (Europe).nes"
```

El programa también puede solicitar la ruta por terminal. Requiere el volcado europeo original de 65.552 bytes, con SHA-256 `540ae932219bb24f4b290c80e7e87ea33e9c8305704229b2aad02dc5e517ad11`. La ROM queda fuera de los paquetes. Conservá la carpeta `assets` y, en Windows, `SDL2.dll` junto al ejecutable.

## Deluxe Settings

| Opción | Funcionamiento |
|---|---|
| Pantalla | 4:3, 16:9 panorámico por estiramiento o píxel cuadrado de 256 × 240. La cámara mantiene el campo de visión original. |
| Sonido | Volumen de 0 a 100 %. |
| Teclado y joystick | Seleccioná una acción y pulsá una tecla, un botón o mové un eje o la cruceta. Los controles repetidos se intercambian. Esc cancela la captura. |
| Vidas | De 1 a 99. El extremo izquierdo del control ofrece vidas infinitas. La interfaz de Deluxe muestra las cantidades que exceden el contador del juego. |
| Energía | De 1 a 13 unidades iniciales. Desgaste desactivado, a la mitad, normal, al 150 % o al 200 %. Los golpes y las caídas siguen siendo peligrosos. |
| Arma inicial | Sin arma, hacha o bola de fuego. |

El volumen y la pantalla se aplican al instante. La dificultad se lee al iniciar una sesión. Las flechas mueven al personaje, X salta, Z corre o ataca, Enter es Start y Tab es Select. P o Esc abre la pausa de Deluxe. Usá F11 para alternar pantalla completa. En los menús podés usar el mouse o navegar con las flechas y Enter. El taller está diseñado para el mouse.

## Modos y guardado

- **Campaña principal.** Elegí una de tres ranuras. El juego guarda al completar cada nivel y continúa automáticamente. Al cargar, inicia la siguiente fase desde el principio con las vidas, puntos, bonificaciones y equipo registrados. Empezar de nuevo en una ranura ocupada conserva la partida anterior hasta la primera victoria.
- **Selector de niveles.** Al terminar 8-4 en la campaña principal quedan disponibles las 32 fases. El desbloqueo se conserva incluso al volver a empezar. Jugar fases sueltas, campañas personalizadas o Boss Rush deja intactas las partidas principales.
- **Boss Rush.** Los ocho jefes se enfrentan en orden. Cada combate repone la energía y conserva las vidas restantes. El modo tiene su propia configuración de vidas, energía, desgaste, arma y resistencia de los jefes entre 50 % y 200 %.

Las partidas son archivos de texto versionados. Cada una registra un punto de progreso entre fases, sin capturar memoria de la consola, registros, vídeo ni audio. Se escribe un archivo temporal y luego se reemplaza el anterior. La carpeta se obtiene con `SDL_GetPrefPath`.

| Sistema | Ubicación habitual |
|---|---|
| Windows | `%APPDATA%\GaloPiepoli\AdventureIslandDeluxe\` |
| Linux | `~/.local/share/GaloPiepoli/AdventureIslandDeluxe/` o dentro de `$XDG_DATA_HOME` |

Allí se guardan `partida1.sav` a `partida3.sav`, `victoria.dat`, `settings.ini`, el proyecto `taller.aic` y las exportaciones. **Archivos** permite copiar la ruta exacta.

## Crear y compartir niveles

1. Abrí **Editor y campañas**. Para empezar con un ejemplo, arrastrá [Dos-islas.aic](ejemplos/Dos-islas.aic) a la ventana. También se incluye [Sendero.ail](ejemplos/Sendero.ail) como nivel individual.
2. Asigná un nombre y elegí el ambiente de una de las 32 fases originales. Los ambientes marcados con **+ jefe** conservan el combate final. En **Terreno**, usá el trazado original o elegí una de las 64 piezas de ese ambiente. Mantené el puntero sobre una pieza para previsualizarla y hacé clic en una mitad del mapa para colocarla. Algunas piezas se repiten.
3. Movete por las 32 pantallas con el deslizador o los botones laterales. En **Objetos**, elegí entre 16 frutas, huevos, enemigos y obstáculos. Hacé clic o arrastrá para colocar y usá el botón derecho para borrar. Ajustá la elevación antes de colocar. Las franjas oscuras de entrada y salida están reservadas.
4. Podés copiar y pegar una pantalla, deshacer o rehacer ediciones y probar el nivel desde el principio o desde las inmediaciones de la pantalla elegida. Esc te permite volver al taller.
5. Agregá, duplicá, ordená o quitá niveles con la lista izquierda. **Jugar campaña** recorre hasta 32 niveles en orden. **Guardar taller** conserva el proyecto local. Para compartir, entrá en **Archivos**, escribí un nombre y exportá un nivel `.ail` o una campaña `.aic`.
6. Para importar, arrastrá el archivo, pegá su ruta completa o elegilo de la lista. Los niveles se agregan al final del taller. Para reemplazar el conjunto, exportalo primero y usá **Vaciar taller**.

El taller usa la longitud y las piezas de los escenarios del cartucho. Hay una posición de aparición cada 16 píxeles y un objeto por posición. Los iconos marcan la columna de aparición. La altura y la trayectoria finales dependen del terreno y del comportamiento de cada objeto. La vista previa es orientativa. El motor conserva sus límites de sprites y los elementos muy cercanos pueden desaparecer. Probá cada recorrido para detectar saltos imposibles o zonas sin salida. El editor no comprueba automáticamente si se puede terminar una creación.

## Compilar

Necesitás C++17, GNU Make, Python 3 y SDL2 de desarrollo reciente. En Debian o Ubuntu instalá `build-essential`, `python3` y `libsdl2-dev`. Se incluyen Dear ImGui y las fuentes. El generador traduce el programa 6502 de tu ROM a C++ durante la primera compilación.

```sh
export ROM_PATH="/ruta/Adventure Island Classic (Europe).nes"
make -j2
./build/AdventureIslandDeluxe "$ROM_PATH"
```

Para Windows x64, usá MinGW-w64 con el [SDK de SDL2 para MinGW](https://www.libsdl.org/release/SDL2-devel-2.32.8-mingw.tar.gz). Ejecutá desde una terminal compatible con Make y una ruta de SDK sin espacios.

```sh
make -j2 windows SDL_ROOT=/ruta/SDL2-2.32.8/x86_64-w64-mingw32 WIN_CXX=x86_64-w64-mingw32-g++-posix
```

El resultado se encuentra en `win/`. Los archivos generados desde la ROM quedan excluidos del paquete de fuentes. El [análisis del cartucho](ANALISIS.md) documenta el port base. Las extensiones están en `src/Game.cpp`, `src/Deluxe.hpp`, `src/Data.hpp` y `src/Play.cpp`.

## Verificación

Con `ROM_PATH` definido, ejecutá las siguientes pruebas.

| Comando | Cobertura |
|---|---|
| `make check-all` | Compara el motor base con la referencia Nestopia en 44 escenarios y 62.900 cuadros, con las extensiones desactivadas. |
| `make check-deluxe` | Derrota a los ocho jefes con resistencia reducida, prueba las entradas y transiciones de las 32 fases, la reanudación, la energía, la muerte y un recorrido personalizado completo. |
| `make check-sdl` | Prueba la interfaz, la persistencia de los tres archivos, el bloqueo del selector, los formatos del taller, el recorrido completo de Boss Rush y un joystick virtual si no hay uno conectado. |

Las pruebas de transición inyectan la señal de fin de fase en el juego. Quedan pendientes la validación manual de una campaña completa, el uso con mandos físicos y la prueba del ejecutable en Windows nativo. El ejecutable de Windows se comprobó bajo Wine con vídeo y audio virtuales.

## Créditos y licencias

**Galo Nicolas Piepoli Thierry** figura en la portada y en los créditos. Adventure Island y el contenido del cartucho pertenecen a sus titulares. Proyecto no oficial. Se usan componentes de [Nestopia JG](https://github.com/libretro/nestopia/tree/f7f5868259ded630f4d6a6cb5837d11425b37864) bajo [GPL-2.0 o posterior](COPYING), [SDL2](SDL2-LICENSE.txt), [Dear ImGui 1.91.9b](third_party/imgui/LICENSE.txt), [Atkinson Hyperlegible](assets/Atkinson-License.txt) y [Press Start 2P](assets/PressStart2P-License.txt).
