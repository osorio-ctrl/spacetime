# Asteroides en atmósferas gigantes

[Descarga ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Vídeo Vulkan de Júpiter y Neptuno](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/gas.mp4) · [Física](entrada-fisica.md) · [Partículas](gas-gpu.md)

## Cómo verlo

Desde la escena inicial de Sagitario A*, toca una vez con tres dedos juntos en el tercio izquierdo. Se abrirá un experimento de entrada atmosférica en Júpiter. El ciclo dura 14 segundos simulados. Prueba a seguir la roca con un doble toque. Cuando se sumerja, la cámara volverá al planeta.

Para elegir otro gigante, vuelve al inicio con cuatro dedos hacia abajo y desliza tres dedos a la izquierda para ir al Sistema Solar. Toca con tres dedos en el centro cuatro veces para Júpiter, cinco para Saturno, seis para Urano o siete para Neptuno. Después toca con tres dedos a la izquierda. El experimento conserva el tipo de planeta elegido y deja intactas sus efemérides. El toque a la derecha mantiene el acceso a los anillos.

En la escena de entrada, repite el toque de tres dedos a la izquierda, centro o derecha para cambiar la velocidad del asteroide y volver a empezar. Prueba también a bajar el ritmo deslizando tres dedos hacia abajo y a quitar la malla manteniendo dos dedos sobre la pantalla. Un toque con cuatro dedos congela la trayectoria y el gas mientras mueves la cámara.

## Secuencia en Android

| Aproximación | Destello | Estela | Dispersión |
| --- | --- | --- | --- |
| ![Roca](capturas/gas/gas0.png) | ![Entrada](capturas/gas/gas2.png) | ![Rastro](capturas/gas/gas3.png) | ![Nubes](capturas/gas/gas8.png) |

Capturas de la variante de depuración x86-64 en Android 11, tomadas por [instrumentación](../tools/test_gas.sh). Al arrancar el emulador apareció una alerta de espera de la interfaz del sistema y se recuperó el foco antes de las capturas. Se verificó la entrada en Júpiter. La distribución ARM64 y la temperatura del Galaxy S25 FE siguen pendientes de prueba física.

## Por qué la roca desaparece

La altura del proyectil regula el frenado y la ablación. Al aumentar la presión dinámica, la fragmentación incrementa su área efectiva. El trabajo de frenado y la masa transferida al gas determinan dónde se ilumina la atmósfera. El modelo sigue una nube de fragmentos mediante una trayectoria efectiva y conserva hasta 16 depósitos recientes de calor.

El shader calcula la distancia a la primera faceta visible y recorre únicamente el gas situado entre la cámara y esa faceta. En cada paso acumula luz solar, emisión de la estela y atenuación exponencial. Cuanto mayor es la columna de gas por delante de la roca, menos se ve. El destello calienta las nubes próximas y el viento dispersa el vapor. El experimento prescinde de la colisión contra una superficie sólida, del cráter y de las grietas de lava.

En la vista cercana del atlas, los cuatro gigantes tienen capas nubosas volumétricas y una fracción de los trazadores solares sigue las bandas de viento. Las partículas de los anillos conservan su presupuesto. En la formación de gigantes (modo 19), las nubes aparecen a medida que se acumula la envoltura. En la entrada (modo 21), tres cuartas partes del presupuesto de 10 000 a 32 768 partículas representan las nubes y el resto se reserva para vapor. Las escalas de tamaño y espesor están ampliadas para hacer visible la entrada. El modelo es ilustrativo, con un perfil de densidad y vientos aproximados. Urano y Neptuno son gigantes de hielo con envoltura gaseosa. No se calcula la dinámica completa de un fluido compresible ni se reconstruye un impacto histórico.

## Comprobaciones reproducibles

- [CPU](tests/gas-cpu.log). Se ensayaron 204 trayectorias para los cuatro gigantes. En Júpiter a velocidad central, la emisión máxima se produjo a los 3,10 segundos simulados. La roca bajó a 0,95 radios a los 3,675 segundos. También se probaron los accesos gestuales, la pausa, el reinicio y el aislamiento del atlas.
- [Vulkan](tests/gas-vulkan.log). Las 22 escenas pasaron la prueba de cambios de calidad, tamaño, malla y visión nocturna en Linux con la capa de validación. Para repetir el vídeo se ejecutan `tools/build_capture.sh` y `tools/capture_entry.sh`. El vídeo une dos entradas en Júpiter, una de ellas a menor velocidad temporal y con zoom, y una en Neptuno. Los 20 FPS corresponden a la reproducción de 540 fotogramas de 360 × 640 generados en llvmpipe.
- [Android](tests/gas-android.json). En una muestra de 12,16 s de emulación TCG y SwiftShader se registraron 19 presentaciones, 1,48 FPS de media, mediana de 604 ms y p95 de 911 ms. El RSS fue de 162 240 KiB. Tras esta captura se añadió el subconjunto de partículas para los gigantes del atlas y se verificó en Linux.
