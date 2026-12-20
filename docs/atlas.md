# Atlas, relieve y clima · 0.1.16

[Descargar la APK ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Ver el vídeo del clima](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/atlas/clima.mp4)

## Cómo explorar

Toca las tres líneas de la parte inferior izquierda. El menú conserva la escena en segundo plano y se cierra al elegir una acción, al tocar fuera de la tarjeta o con Atrás. El ojo de la derecha mantiene la visión nocturna. Los gestos de cámara siguen disponibles para el movimiento continuo.

| Explorar | Nuevos mundos | Laboratorio | Clima y fondo |
| --- | --- | --- | --- |
| ![Categorías](capturas/atlas/menu-explore.png) | ![Sistemas](capturas/atlas/menu-worlds.png) | ![Fenómenos](capturas/atlas/menu-lab.png) | ![Capas](capturas/atlas/menu-maps.png) |

- **Sistema Solar** ofrece 14 destinos, incluidos Ceres, Vesta, Halley y Plutón. Desde un planeta rocoso, **Controles → Horizonte u órbita** permite mirar en dirección rasante. Si el destino no tiene una superficie compatible, esa acción abre la Tierra. Repite para recuperar la vista orbital.
- **Atlas** permite viajar a 16 destinos de catálogo. El mapa del fondo cósmico en **Clima y fondo** colorea anomalías térmicas de [WMAP](mapas.md) en coordenadas galácticas. El fondo de microondas describe direcciones del cielo. No determina dónde se sitúan los planetas.
- **Nuevos mundos** navega por [sistemas deterministas de una, dos o tres estrellas](frontera.md). Con «Siguiente planeta» se recorren también sus lunas. Se genera un sistema cada vez, dentro del modo de atlas, con un espacio de 2⁶⁴ direcciones. El recorrido se pide desde el menú. El vuelo por cualquier zona vacía no carga automáticamente un volumen infinito. No se sustituyen las posiciones del catálogo. Un mismo sistema conserva la semilla geográfica al volver.
- **Laboratorio → Visitar fenómeno** elige el experimento según el objeto anclado. Los gigantes admiten entrada atmosférica, las rocas admiten impactos, las estrellas abren un sistema binario y los agujeros negros una disrupción estelar. El ensayo de impacto hereda el material y la semilla del mundo seleccionado. Sus masas y velocidades son las del laboratorio en unidades normalizadas. **Volver al atlas** recupera cámara, época, velocidad y cuerpo de origen durante la sesión. El experimento se ejecuta en una copia local y no escribe cráteres permanentes en las efemérides.

## Qué se observa y qué se simula

| Capa | Datos de origen | Interpretación en pantalla |
| --- | --- | --- |
| Tierra, Luna, Marte | [NOAA ETOPO2v2c, LOLA, MOLA](relieve.md) | [Intersección geométrica](terreno.md) y normales del relieve. Resolución ecuatorial aproximada de 19,5, 5,3 y 10,4 km por muestra respectivamente. El detalle más fino es sintético. |
| Océanos | CesiumJS procesa el modelo de NOAA en teselas WGS84 | Superficie al nivel medio del mar, reflexión, oleaje visual y máscara costera. El método puede confundir depresiones interiores con mar. |
| Otros mundos | Material ilustrativo según clase, semilla y temperatura estimada | Cuencas, mesetas, cráteres, crestas y posibles océanos. Las rocas pequeñas tienen facetas. Los gigantes usan volúmenes de gas y las estrellas una fotosfera turbulenta. Los exoplanetas no tienen aquí mapas de superficie observados. |
| Nubes históricas | [NASA Terra MODIS](cloud-days.md) | Cuatro mosaicos diurnos de marzo de 2024. Interpolación de cobertura con huecos enmascarados. Se pausa al final. |
| Clima simulado | [Blue Marble](mapas.md) y campos de densidad | Viento por latitud, nubes, ciclón, lluvia, tornado y erupción. No es meteorología en directo. |
| Vegetación | [NDVI de MODIS durante 2024](biosfera.md) | Índice de verdor y variación del color de la cubierta vegetal. |
| Fauna | [GBIF, 7 571 706 registros de 2024 en celdas agregadas](biosfera.md) | Ámbar indica más observaciones. Los huecos también reflejan sesgos de muestreo. Las siluetas del Amazonas son ilustrativas. |

Las fuentes y licencias se detallan en [procedencia](sources.md). Todos estos recursos se empaquetan con la aplicación. CesiumJS se ejecuta al preparar los datos. El dispositivo dibuja la escena con Vulkan y puede funcionar sin conexión. No incluye Cesium World Terrain ni un escaneo fotogramétrico con detalle de calles.

| Horizonte | Cobertura MODIS | Ciclón | Fondo WMAP |
| --- | --- | --- | --- |
| ![Mar](capturas/atlas/menu-horizon.png) | ![Satélite](capturas/atlas/menu-modis-later.png) | ![Atlántico](capturas/atlas/menu-event.png) | ![WMAP](capturas/atlas/menu-cmb.png) |

| Mundo templado | Mundo árido | Vegetación | Registros GBIF |
| --- | --- | --- | --- |
| ![Mundo generado](capturas/atlas/menu-frontier.png) | ![Desierto](capturas/atlas/menu-desert.png) | ![NDVI](capturas/atlas/menu-green.png) | ![Fauna](capturas/atlas/menu-records.png) |

| Tierra en órbita | Visita al laboratorio | Al regresar |
| --- | --- | --- |
| ![En órbita](capturas/atlas/menu-orbital.png) | ![Ensayo](capturas/atlas/menu-terrain-impact.png) | ![Regreso](capturas/atlas/menu-terrain-return.png) |

Estas capturas muestran la aplicación de depuración en Android 11 x86-64, a 360 × 640. Se tomaron durante la integración del menú y del terreno. La visita al laboratorio se inició desde la vista de horizonte. La última imagen muestra el mismo lugar tras regresar.

## Experimentos del motor

**Clima y fondo → Siguiente fenómeno** visita el Atlántico tropical, la Amazonía, Oklahoma y el Etna. La cámara sigue la rotación del planeta. El comando busca iluminación diurna ajustando la fecha simulada en menos de media vuelta. Se exageran escalas y velocidades para que los efectos sean visibles. [Parámetros y límites del modelo](clima.md).

| Ciclón | Lluvia | Tornado | Etna |
| --- | --- | --- | --- |
| ![Ciclón](capturas/atlas/weather1.png) | ![Gotas](capturas/atlas/weather2.png) | ![Embudo](capturas/atlas/weather3.png) | ![Ceniza](capturas/atlas/weather4.png) |

| Vegetación | Observaciones de fauna | Impacto de prueba | Horizonte lunar |
| --- | --- | --- | --- |
| ![Verdor](capturas/atlas/bio1.png) | ![GBIF](capturas/atlas/bio2.png) | ![Impacto](capturas/atlas/impact.png) | ![Luna](capturas/atlas/moon.png) |

Estas dos tablas muestran salidas de Vulkan en Linux, sin la capa de Android. El vídeo se genera con `tools/weather_video.sh` mediante 48 fotogramas por fenómeno y un paso fijo de 1/12 s. Su cadencia codificada no mide el rendimiento de un dispositivo.

## Verificación

- [Pruebas de CPU](tests/atlas-cpu.log) con navegación, anclaje, regreso de laboratorio, pausa, 14 destinos solares, 16 destinos de catálogo, 22 escenas, cuatro visitas meteorológicas y las fechas límite de MODIS. Se evaluaron 4096 direcciones en tres épocas y hasta 28 cuerpos en el sistema virtual activo.
- [Validación de Vulkan](tests/atlas-vulkan.log) en llvmpipe, con cambios de calidad, reasignación del historial, imágenes no vacías y recorridos de terreno, clima y WMAP. Se verificaron con `spirv-val` los nueve módulos compilados tanto por el NDK como por glslang.
- En Android se usaron `tools/test_menu.sh`, `tools/test_terrain.sh` y `tools/test_archive.sh`. El menú se abrió con una pulsación inyectada y se probaron las acciones por identificador de vista. Se revisaron las capturas porque un comando aceptado puede tardar varios fotogramas en aparecer en el emulador. La instrumentación espera ahora cuatro actualizaciones de Vulkan después de elegir cada destino.
- [Medición de SurfaceFlinger](tests/atlas-android.json) durante la integración del menú, antes del ajuste final del horizonte y de la serie MODIS. En Android 11 x86-64 con CPU emulada por TCG y Vulkan por software se registraron 14 presentaciones en 18,05 s, **0,72 FPS**, p50 de 1372 ms y p95 de 1504 ms. RSS de 173 968 KiB, PSS de 60 349 KiB. Incluye navegación y captura automatizada. La emulación es demasiado lenta para valorar la fluidez en el teléfono.
- No se dispuso de un Galaxy S25 FE. Quedan pendientes las pruebas en ARM64 de FPS sostenidos, temperatura, autonomía y estabilidad con distintas cargas. Los objetivos de 30, 60 y 120 FPS siguen sin verificarse.

## Comparación en Vulkan por software

Se usó llvmpipe (LLVM 19.1.7, 256 bits) en Linux, con tres hilos de renderizado y sin el emulador en ejecución. Ambas compilaciones usaron 360 × 640, escala 1, calidad 2, 32 768 partículas, malla activa, 25 fotogramas de calentamiento y 36 medidos por pasada. El motor usa un paso simulado fijo de 0,05 s y espera la lectura de cada fotograma. El tiempo de escritura de las capturas no se incluye. Para cada escena de las dos versiones se indica la mediana de tres pasadas, invirtiendo el orden en la segunda. Las vistas nuevas tienen una sola pasada. Son muestras breves, sensibles a la carga del anfitrión. [Registro completo](tests/atlas-fps.log).

Para repetir con el entorno Vulkan de Linux configurado, ejecutar desde la raíz del repositorio lo siguiente.

```sh
mkdir -p build/previous
git archive 0c76e37 | tar -x -C build/previous
(cd build/previous && tools/build_capture.sh build/b)
tools/build_capture.sh build/atlas
tools/bench_atlas.sh build/previous/build/b build/atlas
```

El dibujo de la cuadrícula ahora comparte las esquinas de cada segmento mediante índices. El número de líneas, triángulos y partículas se conservó. Otras optimizaciones limitan el cálculo del cielo detrás de superficies opacas. Las nuevas texturas elevan la memoria de Vulkan contabilizada por VMA de 69 677 728 a 86 461 920 bytes en esta prueba. El cálculo del terreno y del clima tiene un coste adicional que depende de la parte de la pantalla que ocupa el planeta.

| Vista | FPS | Media en ms | p95 en ms |
| --- | ---: | ---: | ---: |
| Disrupción, 0.1.15 | 23,65 | 42,29 | 51,09 |
| Disrupción, 0.1.16 | 24,29 | 41,16 | 54,09 |
| Tierra, 0.1.15 | 20,22 | 49,47 | 56,35 |
| Tierra, 0.1.16 | 23,85 | 41,93 | 46,24 |
| MODIS histórico | 23,40 | 42,73 | 56,50 |
| Ciclón | 24,12 | 41,46 | 52,82 |
| Primer planeta del sistema 1 | 27,67 | 36,14 | 39,61 |
| Horizonte en la Tierra | 21,88 | 45,70 | 70,23 |

| Tierra antes | Tierra con relieve y nubosidad |
| --- | --- |
| ![Versión anterior](capturas/atlas/base-1-1.png) | ![Versión actual](capturas/atlas/current-1-1.png) |

El último fotograma de la disrupción coincidió píxel a píxel entre compilaciones, con SHA-256 del PNG `fe7fcf3bcb6c106cba14c757453ef89a3210434759ef3a06060415a74d0b075a`. En la Tierra cambiaron el relieve y la cobertura nubosa. La mediana de FPS aumentó en estas muestras, aunque el p95 de la disrupción empeoró en 3 ms. No se puede garantizar una aceleración general ni equivalencia visual en todas las vistas.
