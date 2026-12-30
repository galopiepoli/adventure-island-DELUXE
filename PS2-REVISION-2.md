# Revisión 2 del port de PlayStation 2

Esta revisión corrige la asignación de mandos, el inicio del cooperativo y la escritura de ajustes. También optimiza el renderizado de sprites y ajusta la modulación de color de PS2 para conservar la paleta Original Hardware de NES.

La ROM no forma parte del repositorio ni de la release. Para compilar y ejecutar el port, consultá [la guía de PS2](ps2/README.md).

## Descargas

- [Paquete PS2 con ELF y documentación](https://github.com/galopiepoli/adventure-island-DELUXE/raw/refs/heads/main/ps2/releases/v2.1.1-ps2-r2/AdventureIslandDeluxe-PS2-r2.zip)
- [Archivo de código fuente](https://github.com/galopiepoli/adventure-island-DELUXE/raw/refs/heads/main/ps2/releases/v2.1.1-ps2-r2/AdventureIslandDeluxe-PS2-r2-Fuente.zip)
- [ELF individual](https://github.com/galopiepoli/adventure-island-DELUXE/raw/refs/heads/main/ps2/DELUXE.ELF)

## Verificaciones

- 62.900 cuadros comparados con la referencia en Linux, incluidos ciclos, RAM, píxeles y audio.
- Pruebas de menú, reasignación, desconexión de mando y cooperativo con mandos virtuales.
- Pruebas con AddressSanitizer y UndefinedBehaviorSanitizer.
- Una ISO de diagnóstico ejecutó los menús y una partida cooperativa en PCSX2 2.8.2.

**Límite conocido.** La ISO de distribución cargó el ELF en PCSX2, pero la BIOS libre de prueba produjo una excepción R3000A del IOP antes del menú. Falta verificar esta revisión con una BIOS de consola y en hardware real.
