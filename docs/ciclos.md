# Cielos, rotación y fases lunares · 0.1.22

[APK Android ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Película del motor Vulkan](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/ciclos/viaje.mp4) · [Tabla de rotaciones y fuentes](rotacion-datos.md)

## Ver un mes lunar

1. Abre **☰ → Sistema Solar → Luna desde la Tierra**. La cámara sigue el eje Tierra–Luna desde unos 637 km sobre el punto terrestre que en ese instante tiene la Luna en el cenit. El encuadre telescópico compensa la distancia. Se puede ampliar con dos dedos.
2. Pulsa **Controles → Día y noche**. Un minuto de simulación a velocidad base avanza 29,53 días terrestres. Prueba a pausar la imagen e identificar los mismos mares a ambos lados de la luna llena.
3. Arrastra para salir del seguimiento y orbitar la Luna de cerca. En **Controles** puedes volver a la vista terrestre o recuperar el ritmo normal. Esta perspectiva idealizada no corresponde a una ciudad ni incluye refracción atmosférica.

| Cerca del plenilunio | Menguante | Antes de nueva | Creciente | Gibosa |
| --- | --- | --- | --- | --- |
| ![Luna iluminada](capturas/ciclos/luna-001.png) | ![Menguante](capturas/ciclos/luna-045.png) | ![Filo al oeste del disco](capturas/ciclos/luna-065.png) | ![Filo al este del disco](capturas/ciclos/luna-120.png) | ![Gibosa](capturas/ciclos/luna-143.png) |

La Luna tarda unos 27,32 días en girar sobre sí misma y en orbitar la Tierra respecto a las estrellas. Su giro medio es uniforme en este modelo, mientras que la velocidad orbital varía. Así aparece la **libración óptica**, un balanceo pequeño que deja ver partes del borde de la cara oculta. Esa cara tiene amaneceres y atardeceres. Durante la luna nueva recibe la mayor parte de la luz directa.

La textura y el relieve usan el mismo meridiano, con la orientación del cuerpo calculada en doble precisión antes de pasarla a Vulkan. El polo se mantiene fijo en la época del catálogo. Quedan fuera la libración física completa y la precesión del eje. En el atlas, los giros extrasolares sin datos se generan por cuerpo y sistema. En los laboratorios siguen rigiendo los relojes de cada experimento.

## Diez cielos disponibles

En **Cielos → Atardecer y noche** se añaden cinco opciones a los [cinco cielos anteriores](cielos.md). Las fotografías personales sirvieron de referencia visual. El código genera luz, nubes y paisaje sin incorporar las fotos ni sus metadatos.

| Rosa en el parque | Altocúmulos y Luna | Farolas al ocaso | Reflejos de ciudad | Avenida de noche |
| --- | --- | --- | --- | --- |
| ![Parque](capturas/ciclos/parque.png) | ![Altocúmulos](capturas/ciclos/claro.png) | ![Farola](capturas/ciclos/farola.png) | ![Río](capturas/ciclos/rio.png) | ![Avenida](capturas/ciclos/avenida.png) |

Las nubes se integran a lo largo del rayo, con densidad, viento y sombras aproximadas. Los primeros planos combinan volúmenes, superficies y capas de siluetas con desplazamiento local limitado. El tráfico, las farolas y los reflejos son reconstrucciones artísticas. Solo aparecen en la Tierra. En otro mundo con atmósfera se adapta la luz y se conserva el paisaje de ese tipo de planeta. Si el cuerpo carece de una atmósfera compatible, el menú abre la Tierra.

En **Altocúmulos y Luna** se usa la textura lunar del atlas, con un diámetro aparente aumentado a 1,3° y una posición inicial compuesta para la escena. Las horas de los paisajes locales son independientes de la fecha del atlas. Para estudiar las fases con efemérides, usa la vista telescópica.

## Seguir la luz

En órbita, la superficie gira bajo la iluminación procedente del Sol. En **Controles → Horizonte u órbita** el observador acompaña el giro del terreno. **Día y noche** fija el avance a un día solar medio por minuto simulado para el cuerpo anclado. Esto puede acelerar o ralentizar el reloj. La iluminación instantánea depende de la órbita y del eje. La duración real de dos mediodías consecutivos puede variar. Los controles de velocidad y pausa permiten ajustar ese avance. Los escenarios con cronología propia, como los registros meteorológicos, conservan su escala temporal.

| Día | Ocaso | Noche | Amanecer |
| --- | --- | --- | --- |
| ![Día](capturas/ciclos/calle-01.png) | ![Ocaso](capturas/ciclos/calle-20.png) | ![Noche](capturas/ciclos/calle-50.png) | ![Amanecer](capturas/ciclos/calle-80.png) |

Es la misma calle procedural bajo cuatro iluminaciones. En las ciudades se gira la luz alrededor del polo celeste local según la latitud, a partir de la iluminación de referencia. Las ventanas y farolas responden a la altura del Sol. Las sombras horneadas se atenúan al alejarse de su dirección original. Las texturas fotogramétricas conservan sombras y reflejos de la captura. No se reproduce la meteorología de una fecha o ubicación concreta.

## Verificación

- [Pruebas nativas](tests/ciclos-cpu.txt). Con las posiciones DE440s empaquetadas, en los primeros 32 días desde la época la longitud subterrestre lunar varió entre −5,39° y +7,00°. La latitud osciló entre −6,72° y +6,64°. Se comprobó la inversión de luz entre luna llena y nueva, el giro de 19 cuerpos, la pausa, un ciclo local de 60 segundos, el anclaje al terreno y una lunación completa con seguimiento.
- [Vulkan fuera de pantalla](tests/ciclos-vulkan.txt). Se ejecutaron 22 escenas, 10 perfiles de cielo, cuatro fases separadas por un cuarto de mes sinódico y 14 distritos con 42 posiciones de cámara. Se compararon fotogramas y se comprobó la recuperación de las asignaciones tras cambiar de ciudad.
- [Mediciones](tests/ciclos-tiempos.txt). Linux, llvmpipe LLVM 19.1.7, tres hilos, módulos SPIR-V de Android, 360 × 640, calidad 2 y escala 1. Cada serie usa 10 fotogramas de calentamiento y 24 medidos. El emulador estaba abierto en paralelo. La memoria RSS incluye el proceso y el controlador de software.

| Escena | FPS medios | p95 por fotograma (ms) | RSS máxima (MiB) |
| --- | ---: | ---: | ---: |
| Parque | 38,7 | 26,2 | 337 |
| Altocúmulos | 27,7 | 45,3 | 337 |
| Farolas | 34,4 | 34,2 | 337 |
| Río | 54,4 | 19,5 | 337 |
| Avenida | 37,9 | 36,4 | 337 |
| Calle de noche | 39,4 | 34,2 | 398 |
| Tierra | 20,0 | 56,9 | 351 |
| Luna | 28,2 | 41,8 | 343 |

El vídeo se generó con el motor C++ y Vulkan en Linux a partir de 630 fotogramas de 432 × 600, codificados a 20 imágenes por segundo. Las últimas tres tomas aceleran el reloj. La frecuencia de reproducción es independiente del rendimiento en tiempo real. Faltan mediciones de FPS, memoria y estabilidad térmica en un Galaxy S25 FE.

### Reproducción

En Linux con el SDK y el NDK configurados, el controlador Vulkan, las capas de validación, FFmpeg y las dependencias de compilación indicadas en el repositorio, ejecuta desde la raíz del proyecto los siguientes comandos.

```sh
tools/test_cpu.sh
ST_VERSION_CODE=22 ./gradlew :app:assembleDebug
tools/build_capture.sh build/days
tools/bench_evening.sh build/days app/build/generated/spirv
tools/film_evening.sh build/days app/build/generated/spirv
g++ -std=c++20 -O2 -Inative tests/render_lifecycle.cpp native/{renderer,world,catalog,physics}.cpp -o build/days/life -lvulkan -lz -pthread
VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation build/days/life app/build/generated/spirv
```

### Android

Se instaló la variante de pruebas 0.1.22 en un emulador Android 11 x86-64 con SwiftShader a 360 × 640. Tras un reinicio de servicios de Android durante la primera instalación se copiaron ambos paquetes con ADB y se instalaron con `pm install -r`. Se ejecutó la instrumentación de [test_evening.sh](../tools/test_evening.sh) y se inspeccionaron las ocho capturas. La prueba abre las escenas y verifica que los botones sean accesibles. El reloj se comprobó por separado en las pruebas nativas. El controlador del emulador registró esperas de sincronización. Estos tiempos no son representativos del teléfono.

| Menú | Parque | Nubes | Farola |
| --- | --- | --- | --- |
| ![Cielos](capturas/ciclos/menu-evening.png) | ![Parque](capturas/ciclos/menu-sky-6.png) | ![Altocúmulos](capturas/ciclos/menu-sky-7.png) | ![Farola](capturas/ciclos/menu-sky-8.png) |
| **Río** | **Avenida** | **Tiempo** | **Luna desde la Tierra** |
| ![Río](capturas/ciclos/menu-sky-9.png) | ![Avenida](capturas/ciclos/menu-sky-10.png) | ![Controles](capturas/ciclos/menu-time-controls.png) | ![Luna](capturas/ciclos/menu-earth-moon.png) |

La compilación ARM64 local pasó la verificación de certificado, arquitectura y aumento del código de versión frente a la APK pública 0.1.21. Los 14 módulos gráficos de las variantes locales de prueba y distribución coinciden byte por byte.
