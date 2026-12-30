# Adventure Island Deluxe para PlayStation 2

**Revisión 2 experimental · Galo Nicolas Piepoli Thierry**

El port usa el código de Deluxe 2.1.0, revisión bb2f84b, y se compila para el Emotion Engine de PS2. Incluye los modos individual y cooperativo local, campaña, Boss Rush, selector desbloqueable, taller, campañas personalizadas, tres partidas y Deluxe Settings.

## Cambios de esta revisión

- Se puede reasignar cada mando sin que un movimiento del stick cambie el botón seleccionado. La desconexión que SDL notifique durante una asignación cancela la captura.
- Los ajustes se escriben al salir de la pantalla de controles y solo si cambiaron. Las escrituras en PS2 ya no dependen de renombrar archivos en la tarjeta. Si fallan, el juego muestra un aviso y conserva los ajustes en memoria.
- Se mantiene la paleta Original Hardware de FBX. Se corrigió la modulación de texturas en el Graphics Synthesizer para que el blanco de la interfaz respete la intensidad original del juego. Las skins de J1 y J2 se conservan.
- El motor calcula la prioridad de los sprites por línea y mantiene la máscara y la colisión del sprite cero por píxel. En 4:3 y píxel nativo se puede dibujar directamente en el búfer de la textura. Esto evita una copia de 245.760 bytes por cuadro cuando la textura está almacenada sin relleno.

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

En Linux se compararon 62.900 fotogramas contra la referencia, incluidos ciclos, RAM, salida de la PPU y muestras de audio. También pasaron las suites de Deluxe, cooperativo, las ocho batallas de Boss Rush y la prueba de interfaz con dos mandos virtuales a 640 × 448.

La prueba del menú recorre la activación de J2, el inicio de campaña y la pausa con el segundo mando. También cubre intercambio de botones, movimiento accidental de los ejes, cancelación, desconexión y fallo de escritura. Se repitió con AddressSanitizer y UndefinedBehaviorSanitizer en la interfaz, el juego y la PPU.

En cuatro recorridos de 4.000 cuadros del escenario 1 en Linux, la mediana del tiempo de CPU en espacio de usuario bajó de 1,98 s a 1,81 s. La prueba usó el perfil AID_PS2, con salida raw descartada, sin presentar video ni reproducir audio. El rendimiento en consola queda por medir.

En PCSX2 2.8.2 con Game Center PS2 BIOS 0.1.1, la ISO de diagnóstico ejecutó la interfaz en el R5900 emulado, procesó dos reasignaciones y abrió el menú de equipo. Al cabo de 220 cuadros, la partida informó que estaba activa con dos jugadores. Los recorridos de 300 cuadros produjeron las sumas de píxeles esperadas, `c626a174` en individual y `7a9bc30d` en cooperativo.

Esta prueba aislada usó datos en memoria y entradas automáticas. En la prueba separada de la ISO de distribución de esta revisión, PCSX2 cargó y ejecutó el ELF. Con la BIOS libre se produjo una excepción R3000A del IOP antes del menú (`PC 0x08c0e188`). No se pudo aislar la causa. Falta confirmar el recorrido completo con una BIOS de consola, mandos reales, audio, colores en pantalla y tarjeta de memoria. No se probó en PS2 física.

Proyecto no oficial. Incluye componentes de Nestopia, SDL2, Dear ImGui, PS2SDK y gsKit. Las licencias y los créditos se incluyen en el paquete.
