# Atlas libre · 0.1.24

[APK ARM64 del canal](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Recorrido en vídeo de esta versión](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/atlas24/viaje.mp4)

## Primer viaje

1. Al iniciar, la cámara sigue un punto iluminado sobre São Paulo. Separa los dedos varias veces sin arrastrar. Al llegar al suelo podrás ver un barrio simulado. Junta los dedos para subir. Puedes girar la Tierra antes de bajar para visitar otro lugar. Una [costa reconocida](costa24.md) que quede fuera de un destino urbano puede abrir la playa con oleaje.
2. Haz doble toque en el vacío para soltar el anclaje. Arrastra con un dedo para mirar y con dos para trasladarte. Gíralos para inclinar la cámara. En vuelo libre el pellizco mueve la cámara a lo largo de la mirada. Haz doble toque en un planeta para seguirlo. Para entrar en la Tierra debe estar anclada.
3. Prueba **☰ → Saturno** o aléjate hasta dejar atrás el Sistema Solar. La posición de la cámara pasa de unidades astronómicas a pársecs al superar 2000 UA del Sol y vuelve al marco solar dentro de 1200 UA. El margen evita oscilaciones entre marcos.
4. Elige **☰ → Galaxia** para Andrómeda o **☰ → Nebulosa** para Orión. Sigue acercándote al centro hasta resolver un sistema. Después de la aproximación a la estrella, separa los dedos de nuevo para seguir el primer planeta. También puedes elegir otras fuentes destacadas con doble toque. Al alejarte lo suficiente vuelves al entorno de origen.
5. **☰ → Encuentros** lleva a un asteroide. Al final del menú están los accesos a los 20 fenómenos. Si el choque ya ocurrió, toca con tres dedos para reiniciar la simulación local. Mantén dos dedos quietos para activar la cuadrícula. El ojo de la esquina permite recuperar detalle en sombras.

## Qué se simula

En [el motor de navegación](../native/journey.inl) cada entorno activo genera 128 posiciones reproducibles. Hay 85 sistemas y 43 fuentes con fenómenos. Se reparten entre mareas, fusiones, estrellas binarias y triples, púlsares, novas, impactos, deshielo, entrada en gas, formación de mundos y otros procesos. La abundancia está aumentada para facilitar el descubrimiento. Los centros de catálogo conservan sus coordenadas y las fuentes generadas son ilustrativas. La [población estelar de fondo](polvo24.md) también tiene profundidad, aunque sus puntos tenues no se pueden seleccionar individualmente.

El entorno próximo mantiene [simulaciones locales](../native/encounters.hpp) en CPU a ritmo reducido. Al llegar a una fuente se transfiere su estado al primer plano. Al alejarse se guarda en la caché de la sesión. Los trazadores GPU se vuelven a generar. Al superar 256 entradas se descartan las de otros entornos. Cada fenómeno tiene su propia escala física y algunos reinician su ciclo. No se integra gravitacionalmente todo el universo ni se modifican las efemérides del catálogo.

- [Impactos y retorno de material](impacto24.md). En cuatro tipos de choque, parte de las partículas empieza en el volumen del proyectil. Se representan fragmentos calientes, polvo y caídas secundarias. El relieve del blanco muestra una depresión y un borde en el contacto. El terreno terrestre general todavía no se puede desintegrar grano a grano.
- [Fusión de agujeros negros y transferencia estelar](binarias24.md). Las dos órbitas se cierran de forma progresiva y el plasma pasa al disco común. Es una aproximación visual y dinámica de corta duración.
- [Lluvia, nieve y arena](precipitacion.md). Las partículas cercanas se reconstruyen en celdas 3D con viento y oclusión. La lluvia se limita por la base de las nubes y los techos. No se sigue cada gota desde su condensación hasta un charco. Los anillos de salpicadura se calculan aparte.

La entrada a los destinos mantiene la vista de la aplicación. Internamente todavía se cambia entre modelos locales. Puede haber saltos de escala, pausas de carga y diferencias de relieve al entrar en un barrio o una costa. Las ciudades son reconstrucciones parciales y procedurales. La navegación por calle, playa o cielo conserva controles locales. La exploración continua de cualquier superficie sigue pendiente.

## Capturas de Android

Android 11 x86-64 con SwiftShader, compilación de depuración intermedia de la 0.1.24, anterior a los últimos ajustes de encuadre, selección y cráter. El arranque en frío mostró dos fotogramas negros en el sondeo y avisos de bloqueo de la interfaz del sistema en el emulador sin aceleración de CPU. El menú se capturó en una segunda apertura. Los demás fotogramas corresponden al sondeo tras arrancar. El recorrido completo hasta la calle se probó en CPU y Vulkan de escritorio.

| Menú | Tierra | Acercamiento | Regreso |
| --- | --- | --- | --- |
| ![Menú](capturas/atlas24/menu.png) | ![Tierra](capturas/atlas24/android-earth.png) | ![Cerca](capturas/atlas24/android-zoom-in.png) | ![Lejos](capturas/atlas24/android-zoom-out.png) |

| Saturno | Galaxia | Nebulosa | Encuentro |
| --- | --- | --- | --- |
| ![Saturno](capturas/atlas24/android-saturn.png) | ![Galaxia](capturas/atlas24/android-galaxy.png) | ![Nebulosa](capturas/atlas24/android-nebula.png) | ![Encuentro](capturas/atlas24/android-encounters.png) |

## Motor nativo en Linux

El vídeo enlazado reúne siete tomas del motor con los shaders de Android, 780 fotogramas de 360 × 504 y 20 muestras por segundo simulado. Los cortes separan los destinos. Durante las tomas de Tierra, Andrómeda y Orión se envían órdenes de zoom a la cámara.

| Orión | Dentro del gas | Planeta de Orión | Sistema en Andrómeda |
| --- | --- | --- | --- |
| ![Gas](capturas/atlas24/orion.png) | ![Interior](capturas/atlas24/interior.png) | ![Planeta](capturas/atlas24/planeta.png) | ![Sistema](capturas/atlas24/sistema.png) |

| Calle | Lluvia | Nieve | Arena |
| --- | --- | --- | --- |
| ![Calle](capturas/atlas24/calle.png) | ![Lluvia](capturas/atlas24/lluvia.png) | ![Nieve](capturas/atlas24/nieve.png) | ![Arena](capturas/atlas24/arena.png) |

[Medición corta en llvmpipe](tests/atlas24-tiempos.txt) con 3 hilos, calidad 2, 360 × 504, 8 cuadros de calentamiento y 18 medidos por destino. Incluye simulación, dibujo y lectura de imagen. La prueba de Encuentros solo abarca la aproximación. El pico de memoria residente del proceso estuvo entre 382 y 394 MiB. No se han medido los FPS, el consumo ni la estabilidad térmica en el Galaxy S25 FE.

| Vista | Media en ms | P95 en ms | FPS |
| --- | ---: | ---: | ---: |
| Tierra | 29,58 | 34,27 | 33,81 |
| Saturno | 34,15 | 36,54 | 29,28 |
| Andrómeda | 48,36 | 62,12 | 20,68 |
| Orión | 111,54 | 126,88 | 8,97 |
| Encuentros | 13,60 | 16,77 | 73,51 |

## Reproducción

[Pruebas de CPU](tests/atlas24-cpu.txt) · [Ciclo de vida Vulkan](tests/atlas24-vulkan.txt) · [Lectura de partículas](tests/atlas24-impacto.txt)

Con C++20, zlib, Vulkan, glslangValidator y FFmpeg instalados, ejecuta desde la raíz del repositorio lo siguiente. La última orden requiere un dispositivo Android de pruebas conectado y el entorno de compilación Android.

```sh
tools/test_cpu.sh
tools/build_capture.sh build/v24
tools/film_atlas.sh build/v24
g++ -std=c++20 -O2 -Inative tests/impact24.cpp native/{physics,renderer}.cpp -lvulkan -lz -pthread -o build/v24/impact
build/v24/impact build/v24/spv
ST_VERSION_CODE=24 tools/test_atlas.sh
```

Para usar exactamente los módulos de la compilación Android, pasa `app/build/generated/spirv` como segundo argumento a `tools/film_atlas.sh` tras compilar la APK. Revisa visualmente las capturas de `build/atlas-probe`. El éxito del comando de instrumentación solo confirma que se guardaron los archivos.
