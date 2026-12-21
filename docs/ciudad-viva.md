# De la órbita a la calle · 0.1.23

[APK ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Recorrido de 34,5 s](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/urbano/viaje.mp4) · [Origen de los mapas](ciudades.md)

## Cómo llegar

1. En **☰ → Ciudades → Modelos urbanos** busca São Paulo. En el mismo menú elige **Empezar en órbita** y separa dos dedos varias veces para descender. **Descenso automático** hace el recorrido completo desde arriba. Al acercarse a la calle, la cámara gira hacia el horizonte.
2. Para elegir el punto sin buscar una ciudad, ancla la cámara a la Tierra, gira hasta centrar el lugar y sigue acercándote. La selección usa la dirección de la cámara con la inclinación y la rotación de la Tierra descontadas. Se elige el centro más cercano dentro del radio de cada zona candidata. Fuera de cobertura aparece un terreno local simulado, que también puede generarse sobre el mar.
3. A pie, arrastra un dedo para mirar, dos para desplazarte y separa o junta dos dedos para avanzar o retroceder. Los accesos **Plaza e iglesia**, **Galería**, **Interior de una casa** y **Puente y canal** mueven la cámara dentro del mismo barrio generado. La vista del canal está elevada. Prueba a caminar entre las obras de la galería o salir por la puerta de la casa. Para despegar elige **Vista aérea** y junta los dedos hasta volver al espacio.
4. En **Aeropuertos** busca `LEMD 18R/36L` y abre después **Pista de despegue del aeropuerto actual**. Si no habías elegido una pista, el acceso busca una cercana. Los despegues se repiten.

| Órbita | Aproximación | Cruce | Calle |
| --- | --- | --- | --- |
| ![Globo](capturas/urbano/orbita.png) | ![Barrio](capturas/urbano/barrio.png) | ![Cruce](capturas/urbano/cruce.png) | ![Calle](capturas/urbano/calle.png) |

Estos cuatro fotogramas pertenecen a un mismo descenso del motor Vulkan en Linux. La transición usa la Tierra global, una representación intermedia de las manzanas y una malla local referida al plano tangente, con corrección de curvatura. Se conserva la posición de destino. La cámara se centra en el punto elegido al resolver el nivel local. La malla tiene límites y la primera creación y transferencia puede detener temporalmente el avance. Al bajar se pueden percibir la repetición del patrón y el relevo de los niveles de detalle. No se puede caminar entre ciudades a escala continental.

## Qué hay en cada lugar

- **Datos cartográficos.** El catálogo sitúa 7.292 localidades reales. Hay tres recortes con cartografía municipal y ocho vistas de dron. Algunas mallas aisladas carecen de coordenadas y sólo se abren desde el menú. Se conservan los límites de las [fuentes originales](ciudades.md).
- **Arquitectura generada.** Las coordenadas y la población influyen en las variantes de tejados, torres, materiales y vegetación. El centro comparte una disposición reconocible. Incluye iglesia, plaza, fuente, monumento, galería, una vivienda amueblada visitable, jardín con caminos de tierra, árboles, rocas y mobiliario. Los interiores no se extienden a todas las casas. Las capturas de São Paulo muestran una interpretación del barrio. Los edificios y la red viaria pueden diferir completamente de la ciudad real. [Geometría y recorridos](arquitectura.md).
- **Movilidad.** Hasta 48 coches en circulación, ocho lanchas y diez puentes. Los vehículos siguen rutas cíclicas. El volumen de circulación responde a las rutinas locales. El canal generado aparece incluso en ciudades sin río. Las 16.355 pistas de 12.793 aeródromos proceden de OurAirports. Los aviones, terminales y hangares se generan y las pistas se cargan individualmente. [Catálogo y licencias](aeropuertos.md) · [Modelos de transporte](transporte.md).

## Prueba de la tormenta

En un modelo urbano, entra en **A pie de calle** y selecciona **Lluvia**. Compara los charcos con el asfalto seco. Prueba **Tornado** unos segundos y observa las chapas del lado derecho. **Huracán** produce ráfagas extensas. **Despejado** seca la calle gradualmente. El viento puede arrancar piezas y provocar un fallo eléctrico. Para aislar el efecto de las luces, usa **Controles → Día y noche** y pide **Corte y reparación de la red eléctrica** al anochecer.

Hay 64 piezas móviles entre chapas, cajas, cubiertas del transformador y ocho paneles del techo de la galería. Se integra su velocidad bajo gravedad, presión del viento y arrastre. Pueden rebotar en el terreno y recibir un impulso al fallar el transformador. Los edificios enteros mantienen su estructura. Los fragmentos pueden atravesar paredes u otros objetos. El torbellino y la lluvia son modelos visuales locales. Las sombras de los edificios se aproximan con mapas de altura y los reflejos del canal y los charcos con el cielo y la silueta urbana. Los objetos móviles no tienen reflejo ni sombra completos. El acabado es estilizado.

La [simulación de vida y electricidad](vida.md) asigna 192 residentes invisibles a 80 hogares en 16 barrios de cada localidad generada visitada. Las rutinas de estudio, ocio, trabajo, búsqueda de empleo y sueño influyen en el tráfico y el consumo. Hay metas, amistades, discusiones, enfado, contratación y despidos. No se representan peatones ni peleas físicas. Las cargas, límites de distribución, baterías y reparaciones regulan el suministro. Son parámetros experimentales sin conexión a redes reales.

Al salir se conserva el estado durante la sesión. Al volver se actualizan los horarios, el tráfico y la red según el tiempo simulado transcurrido. La recuperación procesa como máximo dos días de rutinas y 32 segundos eléctricos con condiciones aproximadas. Las piezas físicas y el viento sólo avanzan con el barrio activo. El proceso no guarda las ciudades en disco al cerrarse.

## Capturas de Android

Emulador de Android 11, x86-64, SwiftShader y 360 × 640. La prueba utiliza el buscador, recorre el menú y captura el resultado de la actividad en pantalla.

| Buscador | Barajas | São Paulo |
| --- | --- | --- |
| ![Buscar una pista](capturas/urbano/menu-airport-search.png) | ![Pista](capturas/urbano/menu-airport.png) | ![Modelo urbano](capturas/urbano/menu-sao-paulo.png) |
| ![Plaza](capturas/urbano/menu-plaza.png) | ![Puente](capturas/urbano/menu-bridge.png) | ![Vivienda](capturas/urbano/menu-house.png) |
| ![Avenida](capturas/urbano/menu-street.png) | ![Charcos](capturas/urbano/menu-rain.png) | ![Torbellino](capturas/urbano/menu-tornado.png) |

## Verificación

- [CPU](tests/urbano-cpu.txt). El ensayo de 30 días registró 35 contrataciones y 31 despidos. Se comprobaron conexiones recíprocas, demanda y energía, ocho fallos con reparación, siete variantes de arquitectura y 2.101 instantes de tráfico. El descenso desde el globo llegó a la localidad prevista. De 64 piezas, 56 se desplazaron más de medio metro en la prueba de tornado. La pausa conservó sus posiciones. Tras salir con la red cortada y esperar 25 segundos simulados, se comprobó que los 16 barrios habían recuperado más del 95 % del suministro.
- [Vulkan](tests/urbano-vulkan.txt). Se probaron 14 distritos, 42 encuadres, cinco vistas locales adicionales, cambios de clima, avería eléctrica y dos pistas. El validador detectó que faltaba inicializar el descriptor de sombras fuera de la ciudad. Tras corregirlo se volvió a ejecutar el recorrido con la capa de validación y una vista de cielo después de descargar la última pista.
- [Tiempos](tests/urbano-tiempos.txt). Linux, llvmpipe LLVM 19.1.7, tres hilos, módulos SPIR-V de Android, calidad 2, escala 1, 360 × 640. Cada serie tiene 10 fotogramas de calentamiento y 24 medidos. La memoria RSS incluye el controlador de software. La prueba excluye la creación inicial de la malla y la presentación en pantalla. No mide el rendimiento térmico ni los FPS del Samsung Galaxy S25 FE.

| Vista | FPS medios | p95 por fotograma (ms) | RSS máxima (MiB) |
| --- | ---: | ---: | ---: |
| Descenso | 21,2 | 65,7 | 506,1 |
| A pie | 34,5 | 29,8 | 442,0 |
| Plaza | 23,9 | 59,2 | 443,5 |
| Galería | 28,5 | 36,2 | 450,5 |
| Vivienda | 27,2 | 37,9 | 474,8 |
| Canal | 35,6 | 32,1 | 441,7 |
| Pista | 52,4 | 23,9 | 415,4 |
| Lluvia | 31,2 | 37,8 | 441,7 |
| Tornado | 9,7 | 110,7 | 441,9 |
| Huracán | 30,5 | 35,5 | 441,1 |
| Avería | 34,0 | 37,6 | 441,8 |

El vídeo concatena nueve tomas del motor C++ en Linux, 690 fotogramas de 432 × 600 a 20 imágenes por segundo. La frecuencia de reproducción es independiente del tiempo de cálculo. Las capturas de Android se obtienen por separado.

## Reproducción de las pruebas

Desde la raíz, con el entorno de compilación configurado y las dependencias del proyecto instaladas, usa los comandos siguientes. La prueba Android instala una compilación de depuración y su paquete de instrumentación en el dispositivo de pruebas seleccionado por adb.

```sh
tools/test_cpu.sh
ST_VERSION_CODE=23 tools/build_android.sh release
tools/build_capture.sh build/living
g++ -std=c++20 -O2 -Inative tests/render_lifecycle.cpp native/{renderer,world,catalog,physics}.cpp -o build/living/life -lvulkan -lz -pthread
LP_NUM_THREADS=2 VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation build/living/life app/build/generated/spirv
tools/film_living.sh build/living app/build/generated/spirv
tools/bench_living.sh build/living app/build/generated/spirv
tools/test_living.sh
```
