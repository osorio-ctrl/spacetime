# De la nube al sistema planetario

[Ver el recorrido del motor Vulkan en MP4](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/formation.mp4) · [Dinámica y unidades](physics.md) · [Pruebas de CPU](tests/cpu-013.txt) · [Firma de la APK 0.1.3](tests/apk-013.txt)

Desliza cuatro dedos hacia arriba para entrar en la escena 3 desde cualquier punto. Desliza cuatro dedos hacia abajo para volver a la disrupción de marea. Un toque con tres dedos reinicia el experimento. Un toque con cuatro dedos pausa o reanuda el tiempo. Puedes cambiar la perspectiva, acercarte y ocultar la malla durante todo el proceso.

| Protoestrella a 2,68 s | Encendido a 5 s | Espiral a 12,24 s | Gigantes a 18,12 s |
| --- | --- | --- | --- |
| ![Protoestrella](capturas/formacion-066.png) | ![Encendido](capturas/formacion-124.png) | ![Espiral](capturas/formacion-305.png) | ![Gigantes](capturas/formacion-452.png) |

## Qué se tomó como referencia

El vídeo facilitado dura 28,35 segundos y tiene 478 × 850 píxeles a 60 FPS. Se estudiaron la secuencia completa y los intervalos de transformación del disco. El original queda fuera del repositorio y de la APK. Solo se publican imágenes del motor.

| Tiempo del vídeo de referencia | Observación | Cómo se aproxima la escena |
| --- | --- | --- |
| 0–4 s | Un centro cálido se oscurece entre bandas de gas frío. La malla desciende hacia la estrella. | Una protoestrella rojiza, un volumen de gas con iluminación lateral y una depresión de la malla. |
| 4–6 s | El encendido produce un destello y ondas concéntricas. | La emisión sube entre 4,30 y 4,97 s. Un pulso amortiguado recorre el gas y la cuadrícula. |
| 6–13 s | Un filamento de polvo se enrolla y se vuelve más cálido en el interior. | Los granos interiores tienen un periodo menor. El movimiento diferencial enrolla una corriente inicial y crea la espiral. |
| 13–26 s | Los gigantes exteriores se hacen visibles antes que los cuerpos interiores. | La opacidad del polvo disminuye y revela los ocho núcleos según su banda. La trayectoria y la acreción se calculan en CPU. |
| 26–28,35 s | La cámara se acerca al interior y encuadra la Tierra y Theia. | La cámara sigue bajo control del usuario. La órbita de Theia y el acercamiento final del vídeo quedan pendientes. |

El vídeo adjunto cubre formación planetaria. Las imágenes de referencia del agujero negro se evaluaron por separado. La posición de los planetas, el grosor de la corriente, el encuadre y la iluminación difieren del original. Se omitieron los textos y rótulos para mantener la pantalla inmersiva.

## Qué se simula y qué se ilustra

El experimento se reinicia cada 32 segundos simulados. Al principio hay una estrella y 30 cuerpos menores en ocho bandas. En los cuatro ensayos con pasos de 1/30, 1/60, 1/90 y 1/120 s ocurrieron 22 fusiones. El primer contacto se registró hacia 2,68–2,70 s y el último hacia 23,07 s. La prueba de navegación comprobó también la pausa, el reinicio y el aislamiento de las efemérides.

La radiación, el instante de encendido, la visibilidad gradual de cada núcleo y los colores son decisiones artísticas. La GPU calcula órbitas circulares aproximadas de polvo sin masa en un potencial suavizado. Un campo local modifica la distribución visual de granos cerca de los planetas. El integrador gravitacional opera sobre las masas de la CPU. El radio visible de cada núcleo aumenta progresivamente al disiparse la nube y su radio de contacto crece con las fusiones. No se modelan la fusión nuclear, la evolución termodinámica del disco ni una cronología real del Sistema Solar.

## Reproducción

La [secuencia](tests/formation.txt) se obtuvo en Linux con llvmpipe, los mismos fuentes del motor y los nueve módulos SPIR-V extraídos de la APK ARM64 0.1.3. El vídeo contiene 709 fotogramas, 540 × 960 píxeles, 32 768 trazadores y un paso fijo de 40 ms. Los 25 FPS corresponden a la reproducción del MP4. El renderizado y la lectura de cada cuadro tardaron en promedio 72,99 ms y 90,78 ms en p95 en esta máquina, durante otras tareas de prueba. El vídeo omite el tiempo de escritura de archivos. No se interpolaron fotogramas ni se añadieron efectos en posproducción. El recorrido de las ocho escenas superó la [prueba de validación de Vulkan](tests/vulkan-013.txt).

Con una APK local de esta versión, las herramientas de compilación de Linux descritas en [Vulkan](vulkan.md) y FFmpeg con libx264, ejecuta desde la raíz del repositorio lo siguiente.

```bash
tools/build_capture.sh build/disk
unzip -qo Spacetime.apk 'assets/*' -d build/disk
tools/capture_sequence.sh --render build/disk/render --shaders build/disk/assets \
  --assets build/disk/assets --scene 3 --width 540 --height 960 \
  --duration 28.35 --dt 0.04 --out build/disk/formation.mp4
```

Para probar los atajos verticales en un emulador x86_64 desbloqueado, usa [tools/test_formation.sh](../tools/test_formation.sh). La prueba utiliza la variante de depuración con código 5 y guarda nueve capturas sin modificar. Los intervalos de captura son de reloj real. En emulación por software el avance de la simulación suele ser más lento.
