# Tierra dinámica y escalas del universo · 0.1.17

[APK ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Vídeo de 22 segundos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/tierra/tierra.mp4) · [Procedencia y licencias](sources.md)

## Desde el teléfono

Abre las tres líneas de la esquina inferior izquierda. **Tierra dinámica** reúne doce visitas y dos mapas. Arrastra un dedo para girar la vista y pellizca para cambiar la distancia. **Controles** permite pausar y continuar. Vuelve a elegir una visita para reiniciarla. La tormenta eléctrica del menú y el final del vídeo contienen destellos.

| Menú | Playa | Río, cascada y lago | Terremoto y tsunami |
| --- | --- | --- | --- |
| ![Menú](capturas/tierra/menu-land.png) | ![Costa](capturas/tierra/menu-land-1.png) | ![Salto de agua](capturas/tierra/menu-land-2.png) | ![Antes de la llegada del frente](capturas/tierra/menu-land-3.png) |

Estas capturas proceden de Android 11 en un emulador x86-64 con SwiftShader. Las imágenes siguientes sin botones y el vídeo son lecturas del motor Vulkan en Linux. El vídeo une cinco secuencias a 12 imágenes por segundo con pasos de 1/12 s. Su velocidad de reproducción es independiente de los FPS medidos.

## Agua, rocas y sedimentos

En **Terremoto y tsunami** el fondo sube y baja en dos zonas. La ola rompe contra las rocas, invade la playa y deja una franja húmeda durante el retroceso. En **Deslizamiento de tierra** disminuye la resistencia del suelo, la masa se redistribuye cuesta abajo y desplaza agua del lago. El material movilizado se distingue por su color.

| Inundación | Ladera | Relieve del Himalaya | Costa de Big Sur |
| --- | --- | --- | --- |
| ![Agua sobre la arena](capturas/tierra/inundacion.png) | ![Derrumbe](capturas/tierra/ladera.png) | ![Himalaya](capturas/tierra/land-11.png) | ![Acantilado](capturas/tierra/land-12.png) |

Los cuatro experimentos de agua usan terrenos sintéticos de 192 × 192 m. El modelo de [aguas someras](hidraulica.md) calcula el transporte horizontal de agua, momento y sedimentos en pasos de 20 ms. El [renderizado del paisaje](paisajes.md) añade ondulación corta, reflejos, espuma y roca. El caudal de la cascada se resuelve entre columnas. Su lámina vertical es una aproximación óptica. Quedan fuera la caída libre tridimensional de gotas, el vuelco de las olas y la circulación oceánica global.

El ensayo controlado de 36 s produjo un máximo de 5,089 m sobre el nivel de referencia en la prueba de tsunami. El terreno perdió hasta 10,98 m y ganó hasta 5,93 m en la de deslizamiento. Los errores de balance fueron inferiores a 0,00026 m³ tanto para agua como para sólidos. Son valores del ensayo con condiciones concretas, sin correspondencia con un lugar o peligro real. La simulación estima las consecuencias de un desplazamiento impuesto o de una pérdida de resistencia. No predice cuándo ocurrirá el próximo terremoto o derrumbe.

### Proyectos estudiados

- [OpenOceanPhysics](https://github.com/ultimastyle/OpenOceanPhysics) describe un océano esférico con espectros de oleaje, ondas de Gerstner y generación de espuma. Es la coincidencia que se encontró para «Open Ocean». Revisamos el cálculo de las fases y su respuesta al viento. Al no encontrar una licencia de reutilización, la implementación es propia.
- [Crest](https://github.com/wave-harmonic/crest) y [Godot SWE Ocean 2D](https://github.com/opengenius/godot_swe_ocean2d), ambos MIT, sirvieron para estudiar la atenuación por profundidad y el transporte de espuma. Aquí se superponen tres ondas de gravedad al flujo conservativo. La espuma responde a corrientes, profundidad y pérdida de altura.
- El ejemplo de deformación de lecho de [GeoClaw](https://github.com/clawpack/geoclaw), BSD-3-Clause, sirvió para estudiar la transferencia de desplazamiento al agua. Se emplea un par de elevaciones suaves de signo opuesto. No se ha incorporado un modelo de falla de Okada ni código de estos motores.

## Relieve y tiempo atmosférico

En los dos [destinos SRTM](sitios.md) se muestrean alturas de radar reducidas a unos 170–217 m por texel, según el eje y la latitud. Los límites se mezclan con el relieve global ETOPO2. Se añaden crestas y rugosidad sintéticas en cuatro escalas que van de unos 415 a 9 m en la Tierra. La amplitud depende de la elevación y se atenúa junto al agua. Un rayo rasante cercano toma más muestras y refina la primera intersección. Pueden perderse crestas muy estrechas. Una altura por dirección solo representa la superficie exterior, sin cuevas, voladizos ni escaneos de rocas individuales.

| Temperatura | Viento | Nubes y sombra | Tormenta eléctrica |
| --- | --- | --- | --- |
| ![Aire a dos metros](capturas/tierra/vk-3.png) | ![Corrientes](capturas/tierra/vk-4.png) | ![Nubes](capturas/tierra/land-5.png) | ![Rayo](capturas/tierra/rayo.png) |

**Temperatura** pasa de azul a turquesa, amarillo y rojo entre −38 y 38 °C. **Vientos** muestra trazos que avanzan en la dirección del flujo. El color evoluciona de azul oscuro a verde y ámbar entre 0 y 21 m/s. Repite la selección para ocultar cada capa. El [reanálisis de NOAA](meteorologia.md) aporta la media del 20 al 23 de marzo de 2024. La [serie MODIS](cloud-days.md) conserva cuatro mapas diarios separados. La app funciona sin conexión.

| Arena | Nieve | Niebla costera | Lluvia en Android |
| --- | --- | --- | --- |
| ![Polvo](capturas/tierra/vk-7.png) | ![Nieve](capturas/tierra/vk-8.png) | ![Bruma](capturas/tierra/vk-9.png) | ![Lluvia](capturas/tierra/menu-land-6.png) |

El [modelo atmosférico](atmosfera.md) integra nubes y aerosoles en volumen, con sombra aproximada y extinción hasta el terreno. Los escenarios fuerzan condiciones locales para que el fenómeno sea visible. La localización y fecha de las tormentas son ilustrativas.

## Deriva continental

| Inicio en Android | A los 25 s | A los 50 s |
| --- | --- | --- |
| ![Continentes reunidos](capturas/tierra/menu-land-10.png) | ![Actualidad](capturas/tierra/hoy.png) | ![Escenario futuro](capturas/tierra/futuro.png) |

Una visita recorre desde hace 250 millones de años hasta un futuro a otros 250 millones, a diez millones de años por segundo simulado. Ocho bloques aproximados transportan las costas y alturas modernas mediante rotaciones finitas sobre la esfera. El color señala la convergencia de bloques. La configuración inicial se inspira en Pangea y la final explora otra aproximación entre continentes. Los extremos se eligen manualmente. Las trayectorias carecen de calibración paleomagnética, creación de corteza y dinámica del manto. Pueden aparecer cortes entre bloques. Esta visita no modifica los mapas de hoy.

## Explorar el universo

En **Atlas → Escalas del universo**, elige una distancia de partida y continúa con el zoom.

| Vía Láctea | Grupo Local | Virgo | Red cósmica | Horizonte |
| --- | --- | --- | --- | --- |
| ![Disco](capturas/tierra/sky-1.png) | ![Grupo](capturas/tierra/sky-2.png) | ![Virgo](capturas/tierra/sky-3.png) | ![Red en Android](capturas/tierra/menu-cosmos-4.png) | ![Fondo en Android](capturas/tierra/menu-cosmos-5.png) |

Se retiró el mapa de microondas. El [volumen de última dispersión](cosmos.md) representa en falso color radiación emitida antes de las primeras estrellas. Las nebulosas, los brazos y los filamentos procedurales se mantienen separados del catálogo. El atlas tiene un alcance finito y el color del fondo no reproduce mediciones de precisión.

La GPU mezcla como máximo dos niveles contiguos de la red. La CPU calcula una cota de visibilidad para las 48 578 estrellas Gaia a partir de su distancia al origen más la distancia a la que su flujo cae bajo el umbral del shader. Una vez fuera de esa cota se envían directamente los 84 004 objetos extragalácticos. La prueba recorre todas las estrellas omitidas y verifica el flujo individual. En el horizonte final se omiten también los puntos y trazadores cuya contribución ya se ha fundido a cero.

## Pruebas y rendimiento

- [Registro de CPU](tests/tierra-cpu.txt). Las doce suites cubren las órbitas, los impactos, los catálogos, el agua, el anclaje, la pausa y la restauración de la vista. La prueba de deriva comprueba las rotaciones en tres épocas.
- [Registro Vulkan](tests/tierra-vulkan.txt). El ensayo fuera de pantalla recorre 22 escenas, las 12 visitas, las cuatro capas y las cinco escalas. Comprueba que haya señal visual y diferencias entre imágenes. La inspección visual sigue siendo necesaria.
- [Tiempos completos](tests/tierra-tiempos.txt). Mesa llvmpipe LLVM 19.1.7, Linux, tres hilos de rasterización por CPU, 360 × 640, calidad 2, escala 1. Se descartaron 10 cuadros de calentamiento y se midieron 24 por vista, incluida la lectura a CPU. Cada fila representa una pasada. No mide la compilación inicial de shaders ni la estabilidad térmica. La medición precede a una corrección de intersecciones contra el cielo en ángulos ascendentes.

| Vista | FPS medios | Mediana en ms | p95 en ms | RSS máximo en MiB |
| --- | ---: | ---: | ---: | ---: |
| Sistema Solar 0.1.16 | 15,47 | 64,45 | 72,18 | 269,23 |
| Sistema Solar 0.1.17 | 16,55 | 55,64 | 83,67 | 295,76 |
| Atlas inicial 0.1.16 | 16,93 | 55,67 | 63,45 | 284,39 |
| Atlas inicial 0.1.17 | 20,97 | 47,53 | 49,12 | 311,12 |
| Playa | 34,81 | 28,14 | 32,40 | 280,01 |
| Cascada | 31,97 | 30,22 | 39,68 | 280,84 |
| Tsunami | 29,93 | 31,57 | 39,91 | 280,02 |
| Nubes | 21,87 | 44,67 | 53,55 | 286,72 |
| Tormenta eléctrica | 18,65 | 52,57 | 58,80 | 287,67 |
| Deriva continental | 34,87 | 26,21 | 30,01 | 287,72 |
| Himalaya | 10,82 | 90,95 | 100,00 | 286,63 |
| Big Sur | 14,21 | 69,29 | 77,73 | 286,44 |
| Vía Láctea | 18,43 | 55,12 | 57,92 | 310,61 |
| Grupo Local | 16,85 | 58,46 | 66,92 | 289,93 |
| Virgo | 12,59 | 78,52 | 85,93 | 298,45 |
| Red cósmica | 11,38 | 88,80 | 98,58 | 338,57 |
| Horizonte observable | 22,34 | 43,80 | 49,95 | 286,09 |

La imagen final del Sistema Solar coincidió byte por byte con la de 0.1.16. El p95 de esa escena aumentó en esta pasada aunque la mediana disminuyó. La imagen del atlas inicial sí cambió con el nuevo disco galáctico. La asignación de VMA en calidad alta aumentó de 86 461 920 a 88 800 928 bytes en esta resolución. Las vistas del Himalaya y de la red demandan más trabajo que la playa. No se puede garantizar una frecuencia constante.

En Android 11 x86-64 emulado con TCG, sin KVM y con SwiftShader, SurfaceFlinger registró 17 presentaciones en 30,56 s durante el recorrido automatizado que llegó a la playa. Media de 0,52 FPS, p50 de 1586 ms, p95 de 2772 ms, 55 751 KiB de PSS y 169 708 KiB de RSS. La muestra incluye cambios de vista y carga compartida del equipo. Una segunda ventana del recorrido anterior apenas obtuvo dos marcas en una escena compleja. Es insuficiente para estimar los percentiles de esa escena. El emulador permite probar acciones y revisar imágenes, pero es demasiado lento para juzgar la fluidez.

**No se dispuso de un Galaxy S25 FE físico.** Quedan pendientes la instalación y actualización entre dos APK ARM64 en ese dispositivo, la medición sostenida de FPS, el consumo y el control térmico. No se acreditan los objetivos de 30, 60 ni 120 FPS en el teléfono.

### Reproducción

Desde la raíz del proyecto, con las dependencias de [Vulkan](vulkan.md), Android SDK, NDK, FFmpeg y un emulador de prueba desbloqueado para el último comando, ejecuta lo siguiente.

```bash
tools/test_cpu.sh
tools/build_capture.sh build/earth
tools/bench_geography.sh build/earth build/geo-metrics
tools/film_land.sh build/earth
build/earth/render --shaders build/earth/spv --gesture 27 10 0 --dt .1 --advance 247 --warmup 1 --frames 2 --out build/earth/hoy.png
g++ -O2 -std=c++20 -Inative tests/render_lifecycle.cpp native/{renderer,world,catalog,physics}.cpp -lvulkan -lz -pthread -o build/earth/life
VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation build/earth/life build/earth/spv
tools/test_land.sh
```

El tercer argumento opcional de la prueba de tiempos es un directorio con el ejecutable, los módulos en `spv/` y los recursos en `assets/` de la versión anterior. Para la comparación se utilizó `bed1988`. Una captura con `--advance` adelanta solo la simulación CPU, sin generar historial de partículas GPU. La película sí dibuja cada paso.
