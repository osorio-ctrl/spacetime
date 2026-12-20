# SPACETIME · Impactos y luz

Las pruebas de firma locales corresponden a la versión 0.1.4. GitHub Actions asigna su propio número creciente al compilar el mismo código para el canal público. El [índice de distribución](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/version.txt) indica la versión disponible.

[Descargar la APK ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Ver el vídeo del motor](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/impactos.mp4) · [Firma y compatibilidad con 0.1.3](tests/impact-apk.txt)

## Cómo probarlo

Desde la apertura en el agujero negro, desliza tres dedos hacia la derecha. Repite el gesto para avanzar por la tabla. Para volver al comienzo desde cualquier escena desliza cuatro dedos hacia abajo.

| Deslizamientos | Experimento | Qué observar |
| --- | --- | --- |
| 1 | Hielo y fuego | El hielo se retira al acercarse a la estrella. Cerca del periastro aparecen zonas incandescentes y vapor. El planeta vuelve a enfriarse al alejarse. |
| 2 | Supernova | A los tres segundos simulados la estrella expulsa materia. Sigue la onda hasta que se abra la nebulosa. |
| 3 | Asteroide | El proyectil entra por la izquierda, choca y levanta material. Haz doble toque en un fragmento para seguirlo. |
| 4 | Encuentro galáctico | Esta escena ya existía y separa los dos impactos. |
| 5 | Choque planetario | El planeta recibe un impacto oblicuo. Prueba a alejarte para seguir los fragmentos que escapan. |

En ambos impactos, toca simultáneamente con tres dedos para repetir. El centro de los tres contactos controla la velocidad inicial del proyectil. Usa el lado izquierdo para reducirla y el derecho para aumentarla. La posición central conserva la velocidad de referencia. Puedes pausar con un toque de cuatro dedos y explorar la geometría del choque.

## Qué cambia físicamente

Cada choque empieza con una estrella, un planeta y un proyectil. El contacto genera un remanente y 18 fragmentos masivos. El integrador calcula sus órbitas por gravedad, incluido el retroceso del remanente, y permite nuevas fusiones. Los impactos continúan hasta que cambies de escena o los reinicies. El Sistema Solar y el atlas conservan sus datos originales.

| Prueba a velocidad central | Choque planetario | Asteroide |
| --- | ---: | ---: |
| Contacto en segundos simulados | 2,942 | 2,683 |
| Semieje mayor inicial en unidades locales | 25,6125 | 25,6125 |
| Semieje mayor inmediatamente después | 19,3647 | 24,8572 |
| Fragmentos ligados a los 20 s | 6 | 6 |
| Fragmentos ligados a los 120 s | 0 | 5 |

Los semiejes son estimaciones osculantes. Para considerar un fragmento ligado se exige energía relativa negativa dentro del radio de Hill instantáneo. Los conteos de la tabla son dos muestras puntuales con pasos externos de 50 ms. La [prueba de captura durante cinco segundos consecutivos](physics.md) utiliza pasos de 1/120 s y se detiene a los 18 s. La captura inicial puede terminar por colisión o escape. No se demuestra estabilidad a escalas geológicas.

El tamaño de los cuerpos, las unidades y las condiciones iniciales son experimentales. El proyectil del modo 8 tiene el 1,2 % de la masa del planeta para hacer evidente la desviación. Esto exagera el efecto respecto a un asteroide típico que choca con la Tierra. La masa eyectada y la distribución de velocidades se parametrizan con un presupuesto de energía. Las grietas, lava y chispas representan efectos superficiales. No se resuelve la dinámica del manto. La [eyección visual en GPU](particles.md) complementa las masas del integrador. La supernova usa un instante de explosión y una inyección de energía prescritos, con gas volumétrico en expansión y un remanente compacto. Falta un modelo de evolución nuclear.

## Iluminación y temperatura

La fuente primaria se calcula desde la posición de la estrella, con irradiación proporcional a su luminosidad dividida por el cuadrado de la distancia. El sombreado incluye incidencia, penumbra aproximada y luz reflejada del vecino más brillante mediante una fase lambertiana. La iluminación indirecta usa un solo rebote. El atlas emplea la estrella anfitriona cuando dispone de parámetros y omite el rebote entre sistemas. El mapeo de tonos comprime los valores altos para presentarlos en pantalla.

La órbita de hielo y fuego tiene radios extremos de 2 y 13 unidades. El equilibrio global usa la ley de Stefan–Boltzmann, una emisividad de 1, un albedo que depende del hielo y una relajación térmica de 0,42 segundos simulados. La temperatura calculada pasó de 208 a 602 K y volvió a 208 K. Los colores incandescentes y el vapor son convenciones de visualización. No equivalen a una predicción de ignición de materiales ni de la temperatura de fusión de roca.

La visión nocturna se activa con el ojo de la esquina inferior derecha. Recupera el color de la superficie mediante iluminación artificial desde la cámara y amplifica las sombras en HDR. La opción funciona durante la pausa y no altera los flujos de energía, la temperatura ni las órbitas.

## Comprobaciones

- [Pruebas de física, cámara, catálogo y radiación](tests/impact-cpu.log). Se comprueban la caída del flujo a un cuarto al duplicar la distancia, la fase del reflector, el control de velocidad y los estados térmicos, además de 112 ensayos de impacto con distintas velocidades.
- [Validación Vulkan en Linux](tests/impact-life.log). Se probaron las once escenas con cambios de resolución, calidad, malla y visión nocturna. El vídeo concatena renderizados de las escenas 6, 8, 9 y 10 de 9, 9, 11 y 28 segundos, respectivamente. El ejecutable de captura no incluye el botón de Android. Se generaron 1140 fotogramas de 432 × 768 a paso fijo de 50 ms con [capture_sequence.sh](../tools/capture_sequence.sh). Los 20 FPS son la velocidad de reproducción.
- [Prueba instrumentada](../tools/test_impact.sh) en Android 11 x86_64 con TCG y SwiftShader, 360 × 640, variante de depuración de código 7. El [registro de presentación](tests/impact-android.json) contiene 32 marcas en 14,62 s durante el recorrido, media de 2,12 FPS, p50 de 434 ms, p95 de 700 ms y RSS de 162 012 KiB. El emulador comparte CPU con otras tareas. La variante ARM64 y el comportamiento térmico siguen sin medición en el Galaxy S25 FE.

## Capturas del emulador

| Visión normal | Visión nocturna | Desactivada de nuevo |
| --- | --- | --- |
| ![Día](capturas/impactos/impact-day.png) | ![Noche](capturas/impactos/impact-night.png) | ![Restaurada](capturas/impactos/impact-restored.png) |

El primer intento perdió el foco durante un bloqueo de la interfaz del sistema emulado. Se repitió la prueba y se amplió el tiempo entre las pulsaciones y las capturas, porque la vista de Android actualizaba el icono antes que el motor terminara de dibujar. Después de construir la variante del emulador se suavizó la desaparición del halo de una estrella al pasar detrás de la cámara. Se verificó ese ajuste en Linux.
