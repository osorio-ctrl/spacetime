# Ciudades y vuelos de dron · 0.1.21

[Descargar la APK ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Recorrer 18 vistas en 36 segundos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/ciudades/viaje.mp4)

## Cómo explorar

Abre **☰ → Ciudades**. Cada entrada identifica el origen de su geometría. El buscador funciona sin conexión e ignora las tildes. Escribe por ejemplo `SAO PAULO` en **Modelos urbanos** para buscar São Paulo.

| Sección | Cobertura de la APK | Qué cabe esperar |
| --- | --- | --- |
| Vuelos de dron | Ocho vistas. Dos recortes de Alaska, dos de Berlín y cuatro mallas fotogramétricas | Color y relieve medidos, huecos de cobertura y reconstrucciones parciales |
| Barrios cartografiados | Tres sectores de 900 × 900 m en Nueva York y San Francisco | Huellas, ejes de calle, parques, alturas y árboles de fuentes municipales. Acabados generados |
| Modelos urbanos | 7.292 localidades en el catálogo Natural Earth | Centro geográfico y población de referencia. El barrio circundante se sintetiza por coordenadas |
| Terreno en el punto de la Tierra | Cualquier dirección seleccionada alrededor de la Tierra | Parche local de relieve y vegetación derivados de mapas regionales con detalle sintético |

### Cámara y orientación

- **Vista aérea** restablece el encuadre. Arrastra para orbitar o inclinar. Separa los dedos para acercarte al punto de interés. Desliza dos dedos para desplazarlo o gíralos para inclinar la imagen.
- **A pie de calle** coloca al observador cerca de la calzada en los modelos urbanos. Arrastra para mirar alrededor y pellizca para avanzar o retroceder. **Vista cercana** enfoca el suelo. En vuelos sin suelo transitable, ambos controles acercan la cámara desde el aire.
- **Girar alrededor** alterna la órbita y la mirada libre. El doble toque y **Volver a órbita** recuperan la vista del globo.
- Para explorar una región, selecciona la Tierra en el Sistema Solar y gira el globo hasta centrarla. **Ciudad más cercana al centro de la vista** elige por distancia angular entre las 7.292 localidades. En un océano puede quedar muy lejos. **Terreno en el punto de la Tierra** conserva el punto observado. Si aún no estás en la Tierra se usa Tokio como referencia.
- La vuelta a órbita apunta a la ubicación del destino cuando se conoce. Avenue Rd y el complejo minero carecen de una localización comprobada, por lo que se visitan como modelos locales sin inventar coordenadas.

## Vuelos

| Berlín · Neukölln | Fachada de Berlín |
| --- | --- |
| ![Calzada](capturas/ciudades/manzana.png) | ![Fachada reconstruida a partir de la nube de puntos](capturas/ciudades/fachada.png) |
| **Point Lay · Alaska** | **Point Lay · segundo recorte** |
| ![Pueblo](capturas/ciudades/alaska.png) | ![Calle](capturas/ciudades/calle.png) |
| **Avenue Rd** | **Complejo minero** |
| ![Avenue Rd](capturas/ciudades/avenida.png) | ![Mina](capturas/ciudades/mina.png) |
| **Fontane** | **Castello di Alvito** |
| ![Campanario](capturas/ciudades/torre.png) | ![Ruinas](capturas/ciudades/castillo.png) |

Los [levantamientos de Alaska y Berlín](drones.md) aportan ortofotos y alturas o puntos de color. Las rejillas locales de 1024 × 1024 tienen pasos de 40 y 10 cm en Alaska y de 4,5 y 5 cm en Berlín. El paso entre muestras no equivale a precisión topográfica. La vista conserva el color a resolución completa. Para contener el número de triángulos se usa cada altura en el centro y una de cada dos o cuatro en la periferia. La diagonal se elige según el desnivel. En Berlín se proyectaron los puntos de la pared en un segundo atlas orientado hacia la calle. Se sintetizan revestimientos en caras verticales sin cobertura suficiente.

Las [cuatro mallas MSH1](drone_mesh.md) conservan sus propias coordenadas de textura y el color de la iluminación original. Las fotografías no permiten deducir todos los interiores ni el envés de los objetos. Las zonas oscuras que rodean los recortes indican que el vuelo termina. Hay huecos y artefactos de reconstrucción, especialmente bajo árboles, en coches, en zonas muy inclinadas y en las ruinas. Al acercarse a un modelo de superficie lateralmente puede quedar color estirado o vegetación con forma de columna. Las áreas cubiertas por drones son limitadas.

## Cartografía municipal

| Flatiron y Madison Square | Madison Avenue |
| --- | --- |
| ![Huellas de Manhattan](capturas/ciudades/flatiron.png) | ![Calzada de Madison](capturas/ciudades/madison.png) |
| **Distrito Financiero de San Francisco** | **Montgomery Street** |
| ![Distrito financiero](capturas/ciudades/distrito.png) | ![Montgomery](capturas/ciudades/montgomery.png) |
| **Washington Square** | |
| ![Plaza](capturas/ciudades/plaza.png) | |

Los tres [recortes municipales](vector_districts.md) suman 3.058 partes de edificios, 651 tramos de calle y 3.099 árboles. Se imputaron seis alturas. Estos distritos usan un plano base horizontal, incluso en San Francisco. Fachadas, ventanas, señalización y materiales son representaciones ilustrativas. Las fuentes y los créditos de las adaptaciones se distribuyen también en la APK.

## Detalle simulado

| Centro urbano | Vista a pie |
| --- | --- |
| ![Barrio generado](capturas/ciudades/centro.png) | ![A pie de calle](capturas/ciudades/centro-calle.png) |
| **Obras** | **Acera** |
| ![Grúa](capturas/ciudades/obras.png) | ![Juntas del pavimento](capturas/ciudades/baldosas.png) |
| **Terreno árido** | **Terreno arbolado** |
| ![Dunas](capturas/ciudades/dunas.png) | ![Bosque](capturas/ciudades/bosque.png) |

El [catálogo de localidades](settlements.md) fija posiciones y poblaciones. La densidad del centro, los estilos regionales y la semilla espacial varían las construcciones. Las calles siguen una retícula común con periferia de menor detalle. El modelo de São Paulo de estas capturas no reconstruye sus manzanas reales. En la vista nocturna orbital se simula la huella luminosa de la población. Su brillo no procede de un sensor nocturno.

Se modelan volúmenes para terrazas, salientes, bordillos, coches, bolardos, farolas, semáforos, excavadora, grúa y estructuras de hormigón. El desgaste del asfalto, los baches, las grietas, las juntas y parte de las ventanas son efectos de material. No modifican la colisión de las ruedas. Las obras, vehículos y árboles urbanos son estáticos.

La opción de terreno calcula un plano tangente local a partir del punto de la esfera terrestre, con muestreo continuo en el antimeridiano. Utiliza el [relieve ETOPO2, color, océanos, vegetación y dos zonas con SRTM](sources.md). La posición de piedras, árboles, irregularidades y dunas se estima. La resolución de los datos regionales impide situar cada camino y cada árbol. El paso de órbita a región es un cambio de escena. La navegación en un recorte es finita y la cámara puede atravesar paredes.

## Motor y verificación

La actividad lee el índice de destinos en un hilo auxiliar. El hilo de render carga la geometría de una zona cada vez, por lo que se puede notar una pausa al entrar. Los vértices usan metros locales. Vulkan dibuja mallas indexadas con profundidad inversa de 32 bits, texturas con mipmaps, sombras de una dirección de luz fija calculadas al cambiar de barrio y materiales con filtrado por huella de píxel. Al salir se liberan los búferes locales. Las escenas de dron conservan la iluminación de la toma.

Las imágenes horizontales y el vídeo proceden del motor Vulkan de Linux con los módulos SPIR-V de Android. El vídeo se codificó a 18 fotogramas por segundo. La [prueba nativa](tests/ciudades-cpu.txt) incluye índices, coordenadas, selección del lugar más próximo, cambios de perspectiva y pausa. La [prueba de Vulkan](tests/ciudades-vulkan.txt) recorre 14 destinos y 42 encuadres, alterna calidades y comprueba que las asignaciones VMA retornan al valor previo después de salir. También recorre las escenas anteriores. Esto no garantiza ausencia de fallos en todas las combinaciones de gestos y destinos.

### Android

Prueba instrumental en Android 11 x86-64 con SwiftShader a 360 × 640. Tras el arranque lento del emulador sin KVM, la primera ejecución quedó bloqueada por el diálogo del sistema Android. Se cerró el aviso y se repitió la secuencia completa. Se comprobaron la selección sin tildes, la vista aérea, el modo a pie y el acceso al primer vuelo.

| Menú | Búsqueda | Vista aérea |
| --- | --- | --- |
| ![Ciudades](capturas/ciudades/menu-cities.png) | ![São Paulo](capturas/ciudades/menu-city-search.png) | ![Barrio](capturas/ciudades/menu-city-aerial.png) |
| **Vista a pie** | **Lista de vuelos** | **Alaska** |
| ![Calle](capturas/ciudades/menu-city-street.png) | ![Vuelos](capturas/ciudades/menu-flights.png) | ![Point Lay](capturas/ciudades/menu-drone.png) |

### Tiempos de renderizado

[Registro de mediciones](tests/ciudades-tiempos.txt) en Linux, Vulkan llvmpipe LLVM 19.1.7 por CPU, tres hilos, 360 × 640 a escala 1 con calidad 2 y los módulos de Android. Media de 24 fotogramas después de 10 de calentamiento. Incluye lectura de píxeles, excluye arranque, carga del modelo y escritura del PNG. RSS corresponde al proceso completo. Estas pruebas cortas no permiten estimar el rendimiento térmico ni los FPS del Galaxy S25 FE. Queda pendiente instalar y probar la compilación ARM64 en ese teléfono.

| Vista | FPS | Mediana (ms) | p95 (ms) | RSS máx. (MiB) |
| --- | ---: | ---: | ---: | ---: |
| Berlín, manzana | 20,16 | 39,77 | 46,47 | 410,34 |
| Berlín, fachada | 22,24 | 39,25 | 93,46 | 363,19 |
| Alaska | 30,36 | 32,20 | 35,65 | 416,12 |
| Avenue Rd | 24,29 | 35,20 | 81,69 | 426,11 |
| Fontane | 18,80 | 47,65 | 53,47 | 427,10 |
| Flatiron | 51,22 | 17,94 | 32,75 | 371,60 |
| Montgomery | 28,90 | 32,82 | 41,28 | 373,72 |
| Centro urbano | 30,63 | 24,77 | 94,00 | 386,92 |
| Obras | 28,63 | 31,61 | 50,24 | 376,15 |
| Acera | 81,27 | 10,88 | 17,22 | 367,80 |
| Bosque | 45,07 | 21,93 | 25,42 | 400,11 |

### Reproducción

La APK lee los activos empaquetados. Para regenerarlos consulta las páginas de [drones](drones.md), [fotogrametría](drone_mesh.md), [cartografía municipal](vector_districts.md) y [localidades](settlements.md). Para probar el motor se necesitan las dependencias del README, FFmpeg y la capa de validación de Khronos. El último comando instala la variante de prueba en un emulador x86-64 desbloqueado.

```bash
tools/test_cpu.sh
tools/build_capture.sh build/city
ST_VERSION_CODE=21 ./gradlew :app:assembleDebug
g++ -std=c++20 -O2 -Inative tests/render_lifecycle.cpp native/{renderer,world,catalog,physics}.cpp -o build/city/render_lifecycle -lvulkan -lz -pthread
LP_NUM_THREADS=2 VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation build/city/render_lifecycle app/build/generated/spirv
tools/bench_city.sh build/city app/build/generated/spirv
LP_NUM_THREADS=2 tools/film_city.sh build/city app/build/generated/spirv
tools/test_city.sh
```
