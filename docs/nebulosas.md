# Cinco destinos del cielo profundo · 0.1.18

[Descargar APK ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Ver el recorrido](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/nebulosas/vuelo.mp4) · [Datos y bibliografía](objetos-nebulosos.md)

Abre las tres líneas de la esquina inferior izquierda y elige **Atlas → Nebulosas, remanentes y cuásares**. Al elegir un destino la cámara mira hacia él desde la dirección del Sistema Solar. Arrastra un dedo para orbitar, gira dos dedos para inclinar el encuadre o pellizca para entrar en el volumen. Con dos dedos puedes desplazarte lateralmente y liberar el anclaje. Un doble toque en el objeto permite recuperarlo. Para volver a la composición inicial elige de nuevo el destino en el menú.

## Interpretación de las cinco referencias

| Destino | Rasgos que se modelan | Al cambiar de ángulo |
| --- | --- | --- |
| Reloj de Arena, MyCn 18 | Dos lóbulos abiertos de gas rojizo con una cintura estrecha. Anillos de ionización cian, blanco y rosa rodean una estrella desplazada del centro. | Cambia la superposición de las paredes de gas. El anillo interior llega a verse de canto. |
| Anillo del Sur, NGC 3132 | Una cubierta ámbar con arcos secundarios, una cavidad azul verdosa, una banda oscura y dos fuentes estelares. | La profundidad del polvo modifica cuánto se ve del interior. |
| Cuásar 3C 273 | Un núcleo galáctico activo con disco luminoso, gas en rotación y dos chorros. | El disco oculta el chorro posterior según la perspectiva. La intensidad de cada chorro depende de la dirección de observación. |
| Pa 30 | Un remanente de supernova con gas caliente, filamentos de eyección y condensaciones azuladas alrededor de una fuente central. | Las corrientes radiales se separan y las que apuntan al observador se acortan en proyección. |
| Hélice, NGC 7293 | Envolturas toroidales inclinadas con nudos radiales, bordes cálidos e interior azul en torno a la enana blanca. | El anillo cambia de perfil y deja ver el espesor de la envoltura. |

Las referencias primera y segunda concuerdan con el Reloj de Arena y el Anillo del Sur. Se eligieron 3C 273, Pa 30 y la Hélice como ejemplos de los fenómenos que sugieren las otras tres capturas. No se ha confirmado la identidad de esos tres objetos en las imágenes originales.

El color es interpretativo. Se usaron las referencias para orientar la composición sin copiar los vídeos, logotipos ni elementos del teléfono. Las posiciones y distancias están documentadas. Las estructuras interiores, la inclinación, el tamaño aparente de las estrellas y el movimiento del gas son sintéticos. La cámara puede cruzar el gas porque el radio del catálogo delimita la zona de representación, no una superficie sólida.

## Cámara y renderizado

Los identificadores 4000–4004 mantienen los destinos independientes de las órbitas de los exoplanetas y de las estrellas Gaia. El motor evalúa el desplazamiento de la cámara en doble precisión y envía al shader el centro relativo al observador. Esta separación permite orbitar el núcleo de 3C 273 a escala de pársecs aunque la distancia comóvil sea del orden de 677 millones de pársecs.

El pase de Vulkan de `shaders/nebulae.frag` integra la emisión en HDR y calcula qué fracción de la luz de fondo atraviesa el gas. Se aplica antes de la exposición y el resplandor. Los rayos ajenos al volumen evitan la marcha. La integración de las tres nebulosas planetarias usa 24, 40 o 56 muestras por rayo según el perfil. El motor prioriza el objeto de mayor radio angular y pasa gradualmente de punto a volumen entre uno y cinco píxeles de radio. Si dos regiones coinciden en pantalla solo la dominante recibe la integración detallada. En primer plano se atenúa la luz del resto del atlas para distinguir los filamentos.

- `planetary.glsl` calcula emisión y extinción en capas de densidad deformadas por ruido tridimensional. La cintura del Reloj de Arena emplea además una intersección analítica para conservar el borde fino. Los núcleos luminosos usan un perfil filtrado según su tamaño angular.
- `quasar.glsl` separa el rayo en los tramos anterior y posterior al disco. La rotación diferencial, la absorción y los chorros son aproximaciones visuales. No se resuelven las ecuaciones de magnetohidrodinámica relativista.
- `remnant.glsl` combina un campo de gas con familias de filamentos radiales, nudos puntuales y una expansión acotada para el visor. El modelo no predice la evolución futura de Pa 30.

Las escalas de tiempo están aceleradas con fines visuales. Las visitas guiadas no incorporan una reconstrucción espectroscópica de la velocidad del gas. El comando general de laboratorio abre experimentos independientes y no simula la historia observada de estos objetos.

## Capturas del emulador Android

| Atlas | Reloj de Arena | Anillo del Sur |
| --- | --- | --- |
| ![Selección](capturas/nebulosas/menu-nebulae.png) | ![Lóbulos](capturas/nebulosas/menu-nebula-1.png) | ![Cavidad](capturas/nebulosas/menu-nebula-2.png) |

| 3C 273 | Pa 30 | Hélice |
| --- | --- | --- |
| ![Chorros](capturas/nebulosas/menu-nebula-3.png) | ![Filamentos](capturas/nebulosas/menu-nebula-4.png) | ![Hélice](capturas/nebulosas/menu-nebula-5.png) |

## Pruebas y tiempos

Las [pruebas de CPU](tests/nebulosas-cpu.txt) comprueban la navegación y el anclaje. Con los módulos SPIR-V de la compilación Android se ejecutaron las [pruebas de Vulkan](tests/nebulosas-vulkan.txt) con la capa de validación. Se renderizaron las vistas inicial, orbital e interior de cada destino en los tres perfiles de calidad. La revisión visual de las capturas de Android comprobó que cada selección abría el objeto previsto.

El recorrido de 20 segundos reúne 360 fotogramas del motor Vulkan en Linux con paso fijo de simulación. La cadencia de reproducción de 18 imágenes por segundo se eligió al codificar el vídeo. La tabla procede de [otra ejecución cronometrada](tests/nebulosas-tiempos.txt) en Linux con llvmpipe LLVM 19.1.7 por CPU, tres hilos, 360 × 640, escala 1, perfil alto y shaders de Android. Se descartaron los diez primeros fotogramas y se midieron los 24 siguientes de cada destino. La memoria residente máxima estuvo entre 287 424 y 287 524 KiB.

| Vista inicial | FPS medios | Mediana (ms) | Percentil 95 (ms) |
| --- | ---: | ---: | ---: |
| Reloj de Arena | 8,64 | 105,30 | 197,42 |
| Anillo del Sur | 13,10 | 74,05 | 83,44 |
| 3C 273 | 18,01 | 51,61 | 76,60 |
| Pa 30 | 20,70 | 44,63 | 52,22 |
| Hélice | 11,39 | 82,03 | 110,24 |

En el emulador Android 11 x86-64 con SwiftShader y CPU emulada sin KVM se registraron nueve presentaciones en 27,41 segundos durante la navegación por el menú y el Reloj de Arena. La muestra de ocho intervalos dio 0,29 FPS, mediana de 3309 ms y percentil 95 de 4306 ms, con 57 576 KiB de PSS y 171 204 KiB de RSS. Hubo otras tareas simultáneas. Son muy pocos intervalos para comparar destinos. El rendimiento, la temperatura y la instalación de la actualización en el Galaxy S25 FE quedan pendientes de medición en el dispositivo.

### Reproducción

Desde la raíz del proyecto, con las dependencias de compilación del README, FFmpeg y las capas de validación de Vulkan. El último comando instala la variante de depuración y la prueba en un emulador x86-64 desbloqueado.

```bash
tools/test_cpu.sh
tools/build_capture.sh build/neb
tools/film_nebulae.sh build/neb
ST_VERSION_CODE=18 ./gradlew :app:assembleDebug
tools/bench_nebulae.sh build/neb app/build/generated/spirv
g++ -std=c++20 -O2 -Inative tests/render_lifecycle.cpp native/{renderer,world,catalog,physics}.cpp -o build/neb/life -lvulkan -lz -pthread
VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation build/neb/life app/build/generated/spirv
tools/test_nebulae.sh
```
