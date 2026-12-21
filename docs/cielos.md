# Cielos planetarios · 0.1.20

[Descargar para Android ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Ver el viaje de 23 segundos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/cielos/viaje.mp4)

## Desde la superficie

En **☰ → Cielos**, cada opción abre un paisaje que puedes recorrer y mirar en cualquier dirección. Al entrar desde el laboratorio, desde el espacio libre o desde un cuerpo sin una atmósfera compatible se elige la Tierra. Para volver al planeta, toca **Cielos → Volver a órbita** o haz doble toque.

| Crepúsculo azul | Hora violeta |
| --- | --- |
| ![Nubes oscuras sobre el horizonte naranja](capturas/cielos/azul.png) | ![Luz rosada bajo un cielo cubierto](capturas/cielos/violeta.png) |
| **Nubes doradas** | **Frente de lluvia** |
| ![Reflejos sobre el oleaje](capturas/cielos/oro.png) | ![Borde de la masa nubosa sobre la pradera](capturas/cielos/frente.png) |
| **Cúmulos en cielo azul** | **Marte** |
| ![Cúmulos dispersos](capturas/cielos/cumulos.png) | ![Polvo y halo azul](capturas/cielos/marte.png) |
| **Júpiter** | **Mundo generado** |
| ![Nubes a dos alturas](capturas/cielos/jupiter.png) | ![Terreno rocoso](capturas/cielos/exoplaneta.png) |

Los fotogramas y el vídeo se generaron con Vulkan en Linux, con los mismos shaders de Android. La reproducción del vídeo a 18 imágenes por segundo es una decisión de edición. Las fotografías privadas sirvieron de referencia para el encuadre, la luz y las formas. La aplicación genera cada vista sin necesitarlas.

- Arrastra un dedo para mirar alrededor. Desliza dos para moverte sobre el terreno o gíralos para inclinar la cámara. Pellizca para cambiar el campo visual.
- En **Controles** puedes pausar el viento y la luz mientras mueves la cámara. **Más rápido** y **Más lento** duplican o dividen por dos el ritmo local. Cada perfil empieza en su propia hora con velocidad normal.
- Ancla un planeta en **Sistema Solar**, **Atlas** o **Nuevos mundos** y elige uno de los cinco perfiles. Los accesos rápidos cambian el destino y abren una iluminación de ejemplo.
- La vista local conserva la época orbital durante la visita. El paso a este paisaje es un cambio de escena. El terreno es representativo y carece de correspondencia con una coordenada geográfica concreta.

## Qué se calcula

El reloj local modifica la dirección solar a partir de una altura inicial de −2°, −6°, 3°, 24° o 48°. En el Sistema Solar se usa el sentido y la velocidad relativa de rotación del cuerpo. El arco solar es ecuatorial, acelerado y sin estaciones. La distancia a la fuente determina el flujo inicial y la cámara compensa parte del cambio de exposición.

En `shaders/sky_clouds.glsl`, cada rayo cruza una capa curva de condensación. Un campo de densidad tridimensional con varias escalas se desplaza con el viento. Se acumulan luz y extinción desde la cámara y se muestrea el gas hacia la estrella para sombrear el interior. Se detiene la integración al quedar menos del 1,2 % de transmisión. Los tres niveles usan de 9 a 33 muestras según la calidad y la inclinación. La primera reducción de resolución del búfer HDR atenúa el ruido cerca del horizonte. Las cuatro escenas de agua y terreno reutilizan esta capa con el viento de su cuadrícula.

`shaders/sky_air.glsl` aproxima los colores del amanecer, el crepúsculo y la dispersión atmosférica. Marte tiene un halo azulado y polvo cálido, Venus una cubierta ocre. Júpiter, Saturno, Urano y Neptuno muestran nubes arriba y abajo del observador. Para los exoplanetas se usan hipótesis visuales por semilla. Las alturas de nubes y propiedades ópticas son ilustrativas. El frente de lluvia representa la cubierta nubosa previa a la precipitación. Los perfiles carecen de observaciones meteorológicas en directo y de transferencia radiativa espectral.

`shaders/sky_ground.glsl` calcula colinas, siluetas, hierba, roca y oleaje según el destino y el perfil. Los reflejos del mar aproximan el color del cielo y el brillo de la estrella. Las sombras móviles del suelo son una aproximación independiente de la integración volumétrica.

## Pruebas y límites

El emulador Android 11 x86-64 con SwiftShader, a 360 × 640, abrió el menú, los cinco cielos terrestres y el acceso rápido de Marte. Capturas de la variante de pruebas vistas en orden de navegación.

| Menú | Crepúsculo | Hora violeta | Nubes doradas |
| --- | --- | --- | --- |
| ![Menú](capturas/cielos/menu-skies.png) | ![Crepúsculo](capturas/cielos/menu-sky-1.png) | ![Violeta](capturas/cielos/menu-sky-2.png) | ![Dorado](capturas/cielos/menu-sky-3.png) |

| Frente | Cúmulos | Marte |
| --- | --- | --- |
| ![Frente](capturas/cielos/menu-sky-4.png) | ![Cúmulos](capturas/cielos/menu-sky-5.png) | ![Marte](capturas/cielos/menu-sky-mars.png) |

Las [12 suites de CPU](tests/cielos-cpu.txt) comprueban además la selección del planeta, el flujo, la rotación retrógrada, la pausa, la aceleración del reloj y el regreso a órbita. La [prueba Vulkan en Linux](tests/cielos-vulkan.txt) compara imágenes de destinos y poses, recorre los siete planetas con atmósfera del catálogo solar, dos exoplanetas y un planeta generado. La capa de validación de Khronos no emitió errores durante esa ejecución.

### Tiempos del motor en Linux

[Registro completo](tests/cielos-tiempos.txt) con llvmpipe LLVM 19.1.7 por CPU, tres hilos, 360 × 640, escala interna 1 y módulos SPIR-V de Android. Se midieron 24 fotogramas tras descartar 10 por vista. Incluye lectura de píxeles y excluye la escritura del PNG. La memoria residente máxima incluye el proceso completo. La instalación, fluidez sostenida, memoria y temperatura del Galaxy S25 FE siguen pendientes de medición física.

| Perfil terrestre | Calidad | FPS medios | Mediana (ms) | p95 (ms) | RSS máx. (MiB) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Crepúsculo | 0 | 60,40 | 16,41 | 18,05 | 303,70 |
| Violeta | 0 | 59,08 | 16,71 | 17,78 | 303,57 |
| Dorado | 0 | 54,44 | 17,53 | 22,60 | 303,59 |
| Frente | 0 | 58,97 | 16,91 | 17,66 | 303,57 |
| Cúmulos | 0 | 43,77 | 17,64 | 42,89 | 303,59 |
| Crepúsculo | 2 | 30,63 | 31,17 | 40,14 | 303,73 |
| Violeta | 2 | 32,25 | 30,91 | 32,28 | 303,48 |
| Dorado | 2 | 24,13 | 39,44 | 47,69 | 303,54 |
| Frente | 2 | 29,33 | 33,86 | 35,31 | 303,68 |
| Cúmulos | 2 | 24,37 | 37,11 | 59,07 | 303,20 |

### Repetir las pruebas

Se necesitan las dependencias del README, FFmpeg y las capas de validación de Vulkan. El último comando instala la aplicación de prueba en un emulador x86-64 desbloqueado.

```bash
tools/test_cpu.sh
tools/build_capture.sh build/skies
ST_VERSION_CODE=20 ./gradlew :app:assembleDebug
g++ -std=c++20 -O2 -Inative tests/render_lifecycle.cpp native/{renderer,world,catalog,physics}.cpp -o build/skies/life -lvulkan -lz -pthread
LP_NUM_THREADS=2 VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation build/skies/life app/build/generated/spirv
tools/bench_skies.sh build/skies app/build/generated/spirv
tools/film_skies.sh build/skies app/build/generated/spirv
tools/test_skies.sh
```
