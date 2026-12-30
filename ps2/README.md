# Adventure Island Deluxe para PlayStation 2

**Versión experimental · Galo Nicolas Piepoli Thierry**

El port usa el código de Deluxe 2.1.0, revisión bb2f84b, y se compila para el Emotion Engine de PS2. Incluye los modos individual y cooperativo local, campaña, Boss Rush, selector desbloqueable, taller, campañas personalizadas, tres partidas y Deluxe Settings.

**Estado de la prueba.** El motor pasó cuatro pruebas en PCSX2 con una compilación de diagnóstico. El ELF de distribución todavía no llegó al menú en el entorno de prueba. Falta verificar la ejecución con una BIOS de consola y en hardware real. No se midió la velocidad de juego en consola.

## Preparar la carpeta

1. Descomprimí el paquete en una carpeta dedicada. Conservá los archivos de ejemplo que quieras probar.
2. Copiá tu archivo `Adventure Island Classic (Europe).nes` junto a `DELUXE.ELF`. Renombrá la copia como `ISLAND.NES`. Debe ocupar 65.552 bytes y tener este SHA-256.

   `540ae932219bb24f4b290c80e7e87ea33e9c8305704229b2aad02dc5e517ad11`
3. Usá una carpeta con permisos de escritura. Hacé una copia de los guardados antes de reemplazar una versión anterior.

La ROM y la BIOS se obtienen por separado. Las fuentes de la interfaz se incluyen en el ELF.

### Consola

Usá una PS2 con un lanzador de aplicaciones homebrew, por ejemplo wLaunchELF. Copiá la carpeta `DELUXE` en la raíz de un USB FAT32, conectá los mandos y ejecutá `mass:/DELUXE/DELUXE.ELF`. La salida de video está configurada para NTSC entrelazado y 640 × 448. El motor usa el tiempo del cartucho europeo. La portada puede tardar en cargarse porque se genera ejecutando la secuencia original.

### PCSX2

Configurá tu propia BIOS y uno o dos mandos DualShock 2. Para abrir el ELF directamente, habilitá el acceso a archivos del host (Host Filesystem o HostFS) donde esté disponible. Usá una carpeta dedicada con la ROM, el ejecutable y los archivos del juego. Abrí `DELUXE.ELF` en el emulador. Elegí una pantalla de salida 4:3 y ajustá el modo panorámico dentro de Deluxe Settings. El juego agrega paisaje en los laterales y se presenta con bandas en la salida 4:3.

Si la pantalla de carga indica que falta la ROM, comprobá el nombre, la extensión y los permisos. Pulsá X para reintentar y Círculo para salir. Si el emulador no permite el acceso a la carpeta, podés probar una ISO local.

### ISO opcional

Desde la carpeta con el ELF, la ROM y el script, ejecutá los siguientes comandos con Python 3.

```sh
python3 -m pip install pycdlib
python3 iso.py DELUXE.ELF ISLAND.NES DELUXE.iso
```

La imagen resultante contiene tu ROM. Mantenela para uso personal. Para esta ruta se necesita una tarjeta de memoria configurada en la ranura 1. La ISO es experimental y no está certificada para OPL ni para discos grabados.

## DualShock 2

| Control | Durante la partida |
| --- | --- |
| Cruceta o stick izquierdo | Movimiento |
| X | Saltar |
| Cuadrado | Correr o atacar |
| START y SELECT | Funciones originales |
| Triángulo | Abrir o cerrar la pausa |

El mando 1 controla los menús. En la portada, usá arriba y abajo para recorrer opciones. En los demás menús mové el cursor con la cruceta o el stick izquierdo. X elige y arrastra, Círculo vuelve y Triángulo reduce la velocidad del cursor. Usá el stick derecho para desplazar listas.

En **Multijugador**, elegí dos jugadores y dos paletas distintas. Las vidas, la energía y la cámara se comparten. El fuego amigo empieza desactivado. Podés cambiarlo y reasignar botones desde **Deluxe Settings**.

| Control en el taller | Acción |
| --- | --- |
| X | Seleccionar, pintar o arrastrar |
| Cuadrado | Borrar |
| R3 | Copiar el objeto bajo el cursor |
| L1 y R1 | Cambiar de página |
| L2 y R2 | Deshacer y rehacer |
| START | Probar desde la página actual |

Para cambiar un nombre, seleccioná el campo y usá la cruceta. X añade un carácter, Cuadrado borra, START acepta y Círculo cancela.

## Progreso y taller

La campaña guarda el progreso al superar una fase en `partida1.sav`, `partida2.sav` o `partida3.sav`. Los ajustes se guardan en `settings.ini`, el desbloqueo en `victoria.dat` y el trabajo del editor en `taller.aic`. Los archivos representan progreso y niveles. No contienen una instantánea de la consola.

Al cargar desde USB o HostFS se usa la carpeta de la ROM. Desde disco se intenta usar `mc0:/AIDELUXE`. Para importar niveles o campañas, poné los archivos `.ail` o `.aic` en la carpeta de datos y elegí **Taller → Archivos → Actualizar**. Si el dispositivo no enumera la carpeta, ingresá el nombre con extensión. Evitá retirar el dispositivo mientras se guarda.

## Compilar desde el código fuente

Usá [PS2DEV v2.0.0](https://github.com/ps2dev/ps2dev/releases/tag/v2.0.0) con PS2SDK, gsKit y SDL2. Se usaron GCC 15.2 y SDL 2.32.10. Desde la raíz del proyecto, adaptá las rutas y ejecutá lo siguiente.

```sh
export PS2DEV=/opt/ps2dev
export PS2SDK="$PS2DEV/ps2sdk"
export PATH="$PS2DEV/ee/bin:$PS2SDK/bin:$PS2DEV/bin:$PATH"
export ROM_PATH="/ruta/Adventure Island Classic (Europe).nes"
make -j2 -f ps2/Makefile
```

El resultado queda en `build/ps2/DELUXE.ELF`. La traducción del código 6502 se genera localmente. Para probar el perfil de controles y el motor en Linux, instalá SDL2 de desarrollo y ejecutá `make -j2 -f ps2/Host.mk` con la misma variable ROM_PATH.

### Optimizaciones

- El bucle de espera PAL omite iteraciones completas hasta el siguiente evento de CPU y ejecuta la última con las instrucciones normales.
- La ROM se valida una vez y se reutiliza en memoria. La paleta de 512 entradas usa el orden de color de gsKit.
- El taller genera iconos por tandas. Cada miniatura de terreno pasa de 256 × 240 a 64 × 60. El mapa jugable conserva su resolución.
- El atlas de fuentes ocupa 512 × 512 píxeles. El renderizador renueva el área de recorte entre comandos de la interfaz.

### Pruebas y límites

En Linux se compararon 14.500 fotogramas contra la referencia, incluidos ciclos, RAM, salida de la PPU y muestras de audio. También pasaron las suites de Deluxe, cooperativo, las ocho batallas de Boss Rush y la prueba de interfaz con dos mandos virtuales a 640 × 448.

En PCSX2 2.8.2 con Game Center PS2 BIOS 0.1.1, el diagnóstico usó el motor R5900 con datos en memoria y entradas automáticas. Se comparó una suma acumulada de un píxel cada 31 por fotograma contra el mismo recorrido en Linux.

| Recorrido | Fotogramas | Resultado en ambas plataformas |
| --- | ---: | --- |
| Campaña individual | 300 | c626a174 |
| Cooperativo | 300 | 7a9bc30d |
| Primer jefe en cooperativo | 398 | 1124d260 |
| Nivel de 60 pantallas | 300 | 419dd4f3 |

La prueba aislada no usó el arranque normal, la presentación de SDL, los archivos externos, el sonido ni los mandos físicos. La ISO se abrió correctamente en PCSX2 2.8.2 y el emulador ejecutó el ELF incluido. Después, la BIOS libre provocó una excepción R3000A del IOP antes de que apareciera el menú. Por eso, el arranque de la ISO y la ejecución del ELF sí funcionaron en el emulador, aunque el juego todavía no llegó a ser jugable en esa prueba. Play! 0.70 también se cerró antes del menú. Queda pendiente comprobar la causa con una BIOS de consola. No hay confirmación de rendimiento, video, mandos, audio ni persistencia en PS2 física.

Proyecto no oficial. Incluye componentes de Nestopia, SDL2, Dear ImGui, PS2SDK y gsKit. Las licencias y los créditos se incluyen en el paquete.
