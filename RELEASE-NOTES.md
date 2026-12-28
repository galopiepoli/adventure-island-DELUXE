# Adventure Island Deluxe · Actualización 2

Versión pública del port en C++ con pantalla panorámica real, portada clásica, Boss Rush, guardado entre fases y editor de niveles y campañas.

## Descargas

- `AdventureIslandDeluxe-Windows-x64.zip` contiene el ejecutable de Windows, SDL2 y recursos.
- `AdventureIslandDeluxe-Linux-x64.zip` contiene el ejecutable de Linux y recursos. Requiere SDL2 instalado.
- `AdventureIslandDeluxe-Fuente.zip` contiene el código fuente y los ejemplos.

**Se necesita una copia propia de `Adventure Island Classic (Europe).nes`.** Al iniciar, el juego solicita la ROM. La ROM y el código generado desde ella quedan fuera de la distribución.

## Cambios destacados

- El modo 16:9 muestra 342 × 240 píxeles durante la acción.
- Boss Rush carga los gráficos y colores de los ocho castillos.
- El contador usa el símbolo ∞ cuando se eligen vidas infinitas.
- Deluxe Settings permite ajustar controles, sonido y dificultad durante la partida.
- El taller admite niveles de 4 a 60 pantallas, campañas, arrastrar objetos, moverlos, deshacer, rehacer e importar archivos de la versión anterior.
- Incluye una campaña de ejemplo con niveles de 6 y 40 pantallas.

El README documenta los controles, la compilación y el formato del editor. Las pruebas automáticas cubrieron las 32 fases, los ocho jefes, niveles de longitud variable y 62.900 cuadros de comparación del motor base. Queda pendiente una partida manual completa en Windows nativo y con mandos físicos.
