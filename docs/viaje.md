# De la Mano de Dios al fondo de microondas · 0.1.19

[Descargar la APK ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Ver el viaje de 35 segundos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/cosmos/viaje.mp4) · [Consultar el catálogo](nubes-gigantes.md)

## Dos siluetas de mano

En **☰ → Atlas → Nebulosas, remanentes y cuásares** hay dos destinos diferentes para las formas que recuerdan a una mano.

| Mano de Dios · MSH 15−52 | Pilares de la Creación · M16 | Orión · M42 |
| --- | --- | --- |
| ![Filamentos del púlsar](capturas/cosmos/hand.png) | ![Pilares iluminados](capturas/cosmos/pillars.png) | ![Región del Trapecio](capturas/cosmos/orion.png) |

La [Mano de Dios](mano.md) toma como referencia la emisión en rayos X del viento de PSR B1509−58. Desde la base de la palma parten un chorro y dos arcos. Los filamentos azules se abren hacia el gas enrojecido de RCW 89. El encuadre adopta unos 93 años luz de ancho. El color responde a la paleta de Chandra de 2009. La forma proyectada guía las curvas de los filamentos y el volumen se reconstruye con ruido, turbulencia y absorción.

Los Pilares de la Creación de Webb corresponden a la primera captura de referencia. En este recorte de unos ocho años luz hay columnas frías, frentes de ionización y pequeñas zonas de choque. Al girar, las columnas se separan y cambian las zonas iluminadas visibles. Orión conserva el centro y radio de la entrada M42 del catálogo base. Las dos rutas de menú llevan al mismo volumen.

| Barnard 86 | Carina | Laguna | Roseta | Tarántula |
| --- | --- | --- | --- | --- |
| ![Absorción](capturas/cosmos/ink.png) | ![Carina](capturas/cosmos/carina.png) | ![Laguna](capturas/cosmos/lagoon.png) | ![Roseta](capturas/cosmos/rose.png) | ![Tarántula](capturas/cosmos/tarantula.png) |

Barnard 86 se eligió como ejemplo de nube oscura. La identidad de la captura cerca del centro galáctico sigue abierta. El polvo oculta las estrellas de fondo y, al penetrar en la parte opaca, aumenta suavemente la visibilidad de la luz dispersada. La [tabla de coordenadas y radios](nubes-gigantes.md) distingue los recortes de los complejos completos. En Tarántula se exploran unos 339 años luz de diámetro.

Arrastra para orbitar y separa los dedos para atravesar el gas. El radio de encuadre sirve para situar la cámara. Los límites físicos de una nebulosa son difusos. Las vistas del menú encuadran cada destino desde una distancia diferente y no se deben comparar tamaños por el ancho de la imagen.

## Otras nebulosas

Pulsa **Otra nebulosa procedural** para cambiar de semilla. Hay 9.999 direcciones reproducibles. El índice empieza en uno al lanzar la aplicación y vuelve al principio tras la última. Además aparecen 32 regiones estables en cuatro brazos logarítmicos de la Vía Láctea. Si se visita una semilla de ese grupo se evita duplicarla.

| 1 · Lóbulos | 2 · Toro | 3 · Embudo | 4 · Hélices |
| --- | --- | --- | --- |
| ![Uno](capturas/cosmos/nseed1.png) | ![Dos](capturas/cosmos/nseed2.png) | ![Tres](capturas/cosmos/nseed3.png) | ![Cuatro](capturas/cosmos/nseed4.png) |
| 5 · Brazos | 6 · Cavidad | 7 · Frente ondulado | 8 · Envolturas |
| ![Cinco](capturas/cosmos/nseed5.png) | ![Seis](capturas/cosmos/nseed6.png) | ![Siete](capturas/cosmos/nseed7.png) | ![Ocho](capturas/cosmos/nseed8.png) |

El [generador de posiciones](../native/cloud_population.hpp) distribuye regiones sintéticas entre 3 y 13 kpc del centro galáctico. Los radios varían entre 2 y 66 pc. El [shader volumétrico](../shaders/clouds.glsl) varía los ejes, la orientación, las capas, el polvo, los colores y la distribución de pequeños cúmulos. Se integra emisión y extinción con 19, 32 o 45 muestras por rayo según el perfil. Los Pilares usan 30, 48 o 66. La Mano usa 28, 43 o 58. A baja calidad puede percibirse tramado.

El fondo decorativo de estrellas pequeñas se genera en coordenadas angulares. Sus puntos carecen de identificadores de Gaia. Los colores y profundidades de las nubes son interpretaciones de las referencias. El motor integra en detalle el volumen con mayor radio angular visible y deja las demás regiones como fuentes de baja resolución. La superposición entre dos volúmenes cercanos tiene esa limitación.

## Viaje de escala

Abre **☰ → Atlas → Escalas del universo → Viaje al fondo de microondas**. Separa los dedos una o varias veces para ampliar la escala representada. Junta los dedos para volver. Arrastra con un dedo para girar. Desplazarte lateralmente, elegir otro objetivo o liberar la cámara devuelve el control de zoom normal.

| Vía Láctea | Red cósmica | Última dispersión |
| --- | --- | --- |
| ![Brazos](capturas/cosmos/galaxy.png) | ![Filamentos](capturas/cosmos/web.png) | ![Lente](capturas/cosmos/cmb.png) |

El recorrido va de 50 kpc a 14 Gpc con interpolación logarítmica y conserva el horizonte al girar alrededor del centro. Cambia el nivel de detalle de los trazadores y se desvanecen las fuentes de los catálogos al alcanzar las escalas máximas. Los filamentos azul índigo y los nodos dorados comparten el campo de densidad de las partículas. La [última dispersión](cosmos.md) se representa mediante fluctuaciones correlacionadas en una capa tridimensional. La lente central curva las direcciones de muestreo de esa capa con una desviación radial suavizada. Es una licencia artística y deja intactas las posiciones, las órbitas y la selección de objetos. El fondo es sintético y no contiene una medición de Planck.

## Escala física y microdetalle

El atlas sitúa M87* en el centro de M87 y usa la [masa de referencia de EHT de 2019](https://doi.org/10.3847/2041-8213/ab0ec7). Para comparar los dos objetos compactos se adopta el radio de Schwarzschild de un cuerpo sin rotación, proporcional a la masa. La sombra óptica vista desde lejos tiene un radio aproximado de 2,598 veces ese valor. La luz de la galaxia anfitriona se atenúa progresivamente al resolver su núcleo. El disco se genera con el modelo visual de la aplicación.

| Objeto | Radio en km | Referencia |
| --- | ---: | --- |
| Júpiter | 69 911 | Radio medio |
| Sol | 695 700 | Radio solar nominal |
| Sagitario A* | ≈ 12 690 000 | 4,297 millones de masas solares |
| M87* | ≈ 19 196 000 000 | 6 500 millones de masas solares |

| M87* | Sol | Júpiter | Luna | Terreno |
| --- | --- | --- | --- | --- |
| ![Núcleo de M87](capturas/cosmos/nucleus.png) | ![Granulación](capturas/cosmos/final-sun.png) | ![Nubes](capturas/cosmos/final-jupiter.png) | ![Luna](capturas/cosmos/final-moon.png) | ![Roca](capturas/cosmos/final-rocks.png) |

Se usa una [capa de microdetalle](microdetalle.md) con ruido filtrado por la huella del píxel para conservar rugosidades a corta distancia. Modifica las normales locales, el brillo y el color. Las dimensiones, las colisiones y la altura física del terreno permanecen intactas. En el vídeo y en las tablas anteriores se muestran fotogramas del motor Vulkan fuera de pantalla en Linux.

## Capturas en Android y pruebas de integración

Emulador Android 11 x86-64, 360 × 640, CPU emulada y Vulkan SwiftShader. La secuencia abre el menú de la aplicación, desplaza la lista hasta el botón, lo activa y espera a que el hilo del motor haya presentado la nueva vista antes de capturarla. Las seis capturas de Pilares, Orión, Barnard 86, la primera nube procedural y las dos vistas cosmológicas proceden de la compilación de desarrollo previa a incorporar MSH 15−52 y al ajuste de la luz en el interior de Barnard 86. Las dos primeras imágenes se obtuvieron en la prueba independiente del destino Mano de Dios.

| Menú | Mano de Dios | Pilares | Orión |
| --- | --- | --- | --- |
| ![Menú](capturas/cosmos/menu-hand.png) | ![MSH 15−52](capturas/cosmos/menu-nebula-15.png) | ![Pilares](capturas/cosmos/menu-nebula-6.png) | ![Orión](capturas/cosmos/menu-nebula-7.png) |

| Barnard 86 | Generador | Filamentos | Fondo de microondas |
| --- | --- | --- | --- |
| ![Barnard](capturas/cosmos/menu-nebula-8.png) | ![Generador](capturas/cosmos/menu-nebula-13.png) | ![Red](capturas/cosmos/menu-cosmos-4.png) | ![Última dispersión](capturas/cosmos/menu-cosmos-5.png) |

- [Pruebas de CPU](tests/cosmos-cpu.txt). Se comprueban los radios en una unidad común, el retorno al atlas tras visitar el laboratorio, la selección por rayo y la entrada en los volúmenes. Se calcularon las posiciones y radios de las 9.999 semillas dos veces. La revisión visual del generador se limita a una muestra de ocho.
- [Pruebas de Vulkan](tests/cosmos-vulkan.txt). El motor de escritorio cargó los módulos SPIR-V de Android con la capa de validación activa. Las pruebas recorren 22 escenas, las 13 regiones de catálogo, dos semillas del generador y M87*. En las regiones se verifican el encuadre inicial, un cambio de perspectiva y la entrada. Se comprobó el viaje de ida y vuelta entre 50 kpc y 14 Gpc.
- El vídeo combina visitas de cámara con paso fijo. Su tramo final recorre de forma continua las escalas de la opción de viaje. Los 18 fotogramas por segundo de reproducción pertenecen a la codificación del archivo. El rendimiento de la APK en el Galaxy S25 FE, la temperatura y la estabilidad bajo carga sostenida siguen sin medir.

## Tiempos de renderizado

[Registro de las 13 mediciones](tests/cosmos-tiempos.txt). Linux, llvmpipe LLVM 19.1.7 por CPU con tres hilos, 360 × 640, perfil alto a resolución completa, módulos de Android. Se midieron 24 fotogramas tras diez de calentamiento en cada vista inicial. Los tiempos incluyen la lectura de píxeles en memoria y excluyen la escritura de los PNG y la creación de las tuberías de Vulkan. La memoria es el máximo residente del proceso en esa ejecución. Son muestras breves del motor de escritorio y no predicen la tasa de refresco del móvil.

| Vista | FPS medios | Mediana (ms) | P95 (ms) | RSS (MiB) |
| --- | ---: | ---: | ---: | ---: |
| Mano de Dios | 6,81 | 140,10 | 173,06 | 299,2 |
| Pilares | 6,48 | 151,88 | 172,61 | 308,5 |
| Orión | 7,33 | 134,32 | 151,71 | 298,3 |
| Barnard 86 | 6,82 | 139,84 | 154,82 | 308,6 |
| Carina | 7,68 | 126,75 | 143,41 | 298,3 |
| Laguna | 6,68 | 147,38 | 167,28 | 309,7 |
| Roseta | 7,79 | 125,75 | 142,31 | 298,0 |
| Tarántula | 8,09 | 122,05 | 137,10 | 298,3 |
| Nube procedural 1 | 8,06 | 121,62 | 140,23 | 298,3 |
| M87* | 13,60 | 72,11 | 83,93 | 306,7 |
| Vía Láctea | 13,32 | 74,06 | 77,99 | 321,6 |
| Red cósmica | 9,04 | 108,40 | 124,38 | 349,8 |
| Fondo de microondas | 16,62 | 58,90 | 66,79 | 297,8 |

### Reproducción

Usar las dependencias del README, FFmpeg y las capas de validación de Vulkan. Los dos comandos finales instalan la variante de prueba en un emulador x86-64 desbloqueado. La variante extendida incluye ya la Mano de Dios.

```bash
tools/test_cpu.sh
tools/build_capture.sh build/cosmos
ST_VERSION_CODE=19 ./gradlew :app:assembleDebug
g++ -std=c++20 -O2 -Inative tests/render_lifecycle.cpp native/{renderer,world,catalog,physics}.cpp -o build/cosmos/life -lvulkan -lz -pthread
VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation build/cosmos/life app/build/generated/spirv
tools/film_cosmos.sh build/cosmos app/build/generated/spirv
tools/bench_cosmos.sh build/cosmos app/build/generated/spirv
tools/test_nebulae.sh --extended
tools/test_nebulae.sh --hand
```
