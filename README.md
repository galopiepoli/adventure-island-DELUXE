# Adventure Island Deluxe · Actualización 2

**Galo Nicolas Piepoli Thierry**

[Descargar la última versión para Windows y Linux](https://github.com/galopiepoli/adventure-island-DELUXE/releases/latest)

![Portada, Boss Rush, editor y juego panorámico](docs/deluxe.png)

Derivación para Windows y Linux del [port en C++ de Adventure Island Classic](https://github.com/galopiepoli/Adventure-Island-Nes-C-). Conserva el motor PAL y añade una portada, menús en español, un taller de niveles, Boss Rush y tres partidas de campaña.

## Novedades

La portada recupera la imagen del título de NES desde tu propia ROM y agrega las opciones de Deluxe. Boss Rush prepara el banco gráfico y las paletas de cada castillo antes del combate. El contador de vidas se dibuja una sola vez en su posición original, con el símbolo ∞ para las infinitas. El taller ahora permite cambiar la longitud de las fases y arrastrar objetos sobre el mapa.

## Para jugar

Extraé el paquete completo. En Windows, abrí `AdventureIslandDeluxe.exe` y elegí tu copia de `Adventure Island Classic (Europe).nes`. En Linux necesitás SDL2 y un entorno compatible con el ejecutable x86-64. Si tu distribución usa otra versión de las bibliotecas del sistema, podés compilar desde el código fuente.

```sh
./AdventureIslandDeluxe "/ruta/Adventure Island Classic (Europe).nes"
```

El programa también puede solicitar la ruta por terminal. Requiere el volcado europeo original de 65.552 bytes, con SHA-256 `540ae932219bb24f4b290c80e7e87ea33e9c8305704229b2aad02dc5e517ad11`. La ROM queda fuera de los paquetes. Conservá la carpeta `assets` y, en Windows, `SDL2.dll` junto al ejecutable.

## Deluxe Settings

| Opción | Funcionamiento |
|---|---|
| Pantalla | 4:3, 16:9 con campo de visión ampliado o píxel cuadrado de 256 × 240. En 16:9 el escenario muestra 342 × 240 píxeles durante la acción. La presentación de fase y las pantallas fijas conservan su proporción. |
| Sonido | Volumen de 0 a 100 %. |
| Teclado y joystick | Seleccioná una acción y pulsá una tecla, un botón o mové un eje o la cruceta. Los controles repetidos se intercambian. Esc cancela la captura. |
| Vidas | De 1 a 99. El extremo izquierdo del control ofrece vidas infinitas. La interfaz de Deluxe muestra las cantidades que exceden el contador del juego. |
| Energía | De 1 a 13 unidades iniciales. Desgaste desactivado, a la mitad, normal, al 150 % o al 200 %. Los golpes y las caídas siguen siendo peligrosos. |
| Arma inicial | Sin arma, hacha o bola de fuego. |

El volumen y la pantalla se aplican al instante. Desde la pausa, los cambios de dificultad se aplican al volver a la partida. Cambiar vidas o energía fija el valor elegido. Cambiar solo el sonido conserva los valores actuales. Las flechas mueven al personaje, X salta, Z corre o ataca, Enter es Start y Tab es Select. P o Esc abre la pausa de Deluxe. Usá F11 para alternar pantalla completa. En los menús podés usar el mouse o navegar con las flechas y Enter. El taller está diseñado para el mouse.

El modo panorámico utiliza las tablas de fondos del juego y una segunda instancia que avanza el terreno sin intervenir en la partida. La cámara distribuye las 86 columnas adicionales según la distancia al comienzo y al final de cada fase. La lógica original controla cuándo aparecen los enemigos y dónde están las colisiones. Algunos objetos móviles pueden aparecer después de que el terreno ya sea visible.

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

1. Entrá en **Taller de niveles**. Arrastrá [De-costa-a-costa.aic](ejemplos/De-costa-a-costa.aic) a la ventana para probar una campaña de 6 y 40 pantallas. El proyecto incluye también dos ejemplos compatibles con la primera versión.
2. Escribí el nombre de la fase. En la pestaña **Nivel**, elegí el ambiente y ajustá la **longitud entre 4 y 60 pantallas**. El mapa inferior permite arrastrar el puntero para recorrer la fase. También podés usar las flechas del mapa, la rueda o las teclas Re Pág y Av Pág.
3. En **Objetos**, elegí una pieza de la paleta superior o arrastrala directamente al lienzo. La altura del puntero ajusta la elevación. Mantené el botón izquierdo para pintar varias posiciones. El botón central selecciona el objeto que ya está en esa columna.
4. Usá **Mover** para arrastrar un objeto a otra posición. Si la columna de destino tiene un objeto, se intercambian. El botón derecho borra. Podés deshacer con Ctrl+Z y rehacer con Ctrl+Y. **Copiar** y **Pegar** transfieren una pantalla completa entre niveles del taller.
5. En **Terreno**, elegí una miniatura y aplicala sobre la mitad izquierda o derecha de la pantalla. Hay piezas diferentes según el ambiente. **Trazado original** repite el trazado al superar 32 pantallas. El extremo inicial, la salida y las tres últimas pantallas de un recorrido con jefe tienen zonas reservadas.
6. **Probar nivel** inicia desde el comienzo. **F5** inicia cerca de la pantalla seleccionada y vuelve al editor al pulsarlo otra vez. Usá **Guardar** para conservar el taller. Antes de acortar un nivel, exportá una copia si querés conservar el contenido posterior a la meta. Se puede deshacer el recorte durante la edición, pero el archivo guarda solo la longitud elegida.
7. La pestaña **Campaña** permite agregar, duplicar, ordenar y quitar hasta 32 niveles. **Jugar campaña** los reproduce en orden.
8. Entrá en **Archivos** para exportar un nivel `.ail` o una campaña `.aic`. Para importar, arrastrá un archivo a la ventana, pegá su ruta o elegilo de la lista. Los niveles se agregan al final. El formato nuevo `AID-PACK-2` conserva la longitud. El importador acepta también `AID-PACK-1` y asigna 32 pantallas a esas fases.

El taller permite un objeto por columna de 16 píxeles. Las miniaturas indican dónde aparecerán los objetos. Las pendientes, la gravedad y el movimiento de cada enemigo pueden modificar su posición final. El motor mantiene límites de objetos simultáneos y algunas combinaciones de terreno pueden impedir el paso. Probá los saltos y la llegada a la meta antes de compartir el archivo.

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
| `make check-deluxe` | Derrota a los ocho jefes con resistencia reducida, prueba las entradas y transiciones de las 32 fases, la reanudación, la energía, la muerte, los cambios de reglas durante la partida, la imagen panorámica en 14 escenas y recorridos personalizados de 4, 6, 45 y 60 pantallas. |
| `make check-sdl` | Simula pintar, mover, borrar, arrastrar desde la paleta y cambiar la longitud. Prueba la persistencia de los tres archivos, el bloqueo del selector, los formatos del taller, el recorrido completo de Boss Rush y un joystick virtual si no hay uno conectado. |

Las pruebas de transición inyectan la señal de fin de fase en el juego. Quedan pendientes la validación manual de una campaña completa, el uso con mandos físicos y la prueba del ejecutable en Windows nativo. El ejecutable de Windows se comprobó bajo Wine con vídeo y audio virtuales.

## Créditos y licencias

**Galo Nicolas Piepoli Thierry** figura en la portada y en los créditos. Adventure Island y el contenido del cartucho pertenecen a sus titulares. Proyecto no oficial. Se usan componentes de [Nestopia JG](https://github.com/libretro/nestopia/tree/f7f5868259ded630f4d6a6cb5837d11425b37864) bajo [GPL-2.0 o posterior](COPYING), [SDL2](SDL2-LICENSE.txt), [Dear ImGui 1.91.9b](third_party/imgui/LICENSE.txt), [Atkinson Hyperlegible](assets/Atkinson-License.txt) y [Press Start 2P](assets/PressStart2P-License.txt).
