# Validación y estado de la entrega

Consulta el [vestuario de Ellen y sus pruebas de movimiento](vestuario26.md) de la versión 0.1.26.

Consulta el [estudio de personajes y la validación de ambas versiones](personajes25.md) de la versión 0.1.25.

Consulta el [Atlas libre, las pruebas de viaje y los límites de la versión 0.1.24](atlas24.md).

Consulta el [descenso terrestre, los aeropuertos y las pruebas de vida urbana](ciudad-viva.md) de la versión 0.1.23.

Consulta las [pruebas de rotación, ciclo de luz y vistas lunares](ciclos.md) de la versión 0.1.22.

Consulta la [cobertura de ciudades y la validación de la versión 0.1.21](ciudades.md).

Consulta las [capturas y mediciones de los cielos planetarios](cielos.md) para la versión 0.1.20.

Consulta las [pruebas de las nuevas nebulosas, M87* y el viaje de escala](viaje.md) para la versión 0.1.19.

La [validación de los cinco destinos del cielo profundo](nebulosas.md) corresponde a la versión 0.1.18.

La [validación de Tierra dinámica y escalas del universo](tierra.md) corresponde a la versión 0.1.17.

Consulta la [validación del atlas, relieve, clima y menú](atlas.md) para la versión 0.1.16. Se conservan a continuación los resultados de las versiones anteriores.

La [compilación local 0.1.4](impactos.md) incorpora impactos con transferencia de momento, cambios térmicos, una supernova y visión nocturna. [Registro de la firma y compatibilidad](tests/impact-apk.txt).

La [versión 0.1.3](formacion.md) añade el disco protoplanetario revisado con el vídeo, nuevos gestos y [verificación de compatibilidad](tests/apk-013.txt). Las capturas iniciales y la muestra de rendimiento del emulador de las secciones siguientes corresponden a la versión anterior.

## Paquete de distribución inicial

La compilación de distribución de `org.spacetime` contiene la actividad Kotlin, un ELF AArch64 de 64 bits con segmentos alineados a 16 KiB, nueve módulos SPIR-V y los datos locales. Se comprobó la firma APK v2 RSA de 3072 bits con `apksigner`, el ZIP con `zipalign`, la actividad de lanzamiento con `aapt2`, los módulos con `spirv-val` y la coincidencia de los recursos contra el árbol de fuentes. [Registro](tests/apk.txt) y [suma SHA-256](../dist/SHA256SUMS).

La firma de la APK y las pruebas del motor en Linux no acreditan el funcionamiento de la compilación ARM64 en un teléfono. **No se tuvo acceso a un Samsung Galaxy S25 FE**. No se atribuyen al dispositivo los tiempos o el consumo del emulador o de Linux.

## Emulador Android

![Captura original de Android 11, x86_64, SwiftShader](tests/android-v3.png)

La captura anterior es una lectura de pantalla por ADB en una instalación real de la variante de depuración x86_64, versión de prueba 3. La ventana se inició sin barras persistentes. El primer arranque falló al consultar los insets antes de crear la ventana. Se corrigió el orden de inicialización. Una segunda ejecución permitió aislar un bloqueo del controlador Goldfish con la memoria mapeada. En Android con SwiftShader, la carga utiliza ahora comandos de hasta 64 KiB. El resto de los dispositivos mantiene el envío por memoria mapeada. [Prueba en Android y capturas de gestos](tests/android.md) · [Diagnóstico y reproducción](tests/android-submit.md).

SurfaceFlinger registró 22 presentaciones en 11,946 s en una pantalla de 360 × 640. La media fue de 1,76 FPS, con intervalos de 462,87 ms en p50 y 1 328,12 ms en p95. Se midieron 50 235 KiB de PSS y 155 080 KiB de RSS. Esta prueba usa emulación por software TCG sin KVM y SwiftShader. El sensor térmico virtual no permite estimar la temperatura de un teléfono.

## Galería del motor Vulkan

Las ocho imágenes siguientes proceden de la lectura del framebuffer Vulkan mediante el ejecutable C++ de Linux, con Mesa llvmpipe por CPU. Se utilizaron el contenido de `assets` y los módulos SPIR-V de la APK. Se verificó que estos archivos permanecieron idénticos tras corregir el inicio de la actividad. La cámara y el simulador son los mismos que enlaza Android. Se utilizó una pantalla virtual de 540 × 960, calidad alta, 32 768 partículas y pasos de 50 ms. [Comandos reproducibles](../tools/capturas.sh) y [registro de las capturas](tests/capturas.txt). Se pueden ejecutar con `tools/capturas.sh` en un equipo con los requisitos de [Vulkan](vulkan.md).

| Aproximación | Disrupción | Sagitario A* | Sistema Solar |
| --- | --- | --- | --- |
| ![Estrella y disco](capturas/encuentro.png) | ![Gas a los 6,6 s](capturas/marea.png) | ![Centro galáctico](capturas/sagitario.png) | ![Sistema Solar](capturas/sistema.png) |

| Tierra | Luna | Vía Láctea | Andrómeda |
| --- | --- | --- | --- |
| ![Tierra](capturas/tierra.png) | ![Luna](capturas/luna.png) | ![Vía Láctea](capturas/via-lactea.png) | ![M31](capturas/andromeda.png) |

La comparación inicial se basó en las cuatro capturas facilitadas. Tras recibir el archivo de vídeo se analizó [la formación del disco y su evolución](formacion.md). El primer render presentaba una sombra central contaminada por el bloom y líneas de un píxel con dientes de sierra. Se redujo la contribución del resplandor en siluetas opacas y se sustituyeron las líneas por cintas con perfil suave. En las imágenes nuevas se distinguen el centro oscuro, el arco de luz asimétrico y el flujo de partículas. La trayectoria, la orientación de la cola y la profundidad aparente del pozo difieren de la referencia. El Sol se ve más pequeño al mantener las proporciones físicas. La estructura de las galaxias es aproximada.

## Pruebas numéricas y de renderizado

| Ensayo | Resultado comprobado |
| --- | --- |
| 100 órbitas, Verlet y paso adaptativo | Error relativo máximo de energía 5,18 × 10⁻⁹ |
| Barnes–Hut y fuerza directa sobre 1 024 cuerpos | Diferencia relativa L2 de 0,004252 |
| Anclaje a la Tierra durante 401,71 días | Deriva máxima de posición relativa 1,12 × 10⁻¹⁶ UA |
| Selección, liberación, rotación y cambio de unidades | 10 000 giros de cámara y viaje de ida y vuelta a 2,106 × 10⁹ pc sin valores no finitos |
| Efemérides de Tierra y Luna | Diferencia máxima frente a la evaluación independiente de DE440s de 6,04 × 10⁻⁸ km en las muestras |
| Fluido en Vulkan, 240 pasos a 1/30 s | 223 capturas entre 16 384 partículas de gas, distancia RMS al centroide de 0,589 a 4,269 unidades entre 1 y 8 s |
| Ciclo de renderizado con las capas de validación | 64 fotogramas en ocho escenas, cambios de perfil, tamaño y malla. Sin errores de validación en Linux |
| Distribución | Dos APK ARM64 verificadas, prueba de integridad en Kotlin y dos pushes a un receptor Git local. Reemplazo de la variante x86_64 mediante ADB |

Los resultados completos están en [CPU](tests/cpu.txt), [integración Vulkan](tests/final-lifecycle.txt), [gas GPU](tests/final-particles.txt) y [actualizaciones](actualizaciones.md). Los errores de evaluación de los polinomios no equivalen a errores observacionales.

## Rendimiento y alcance

El barrido de 10 000 a 1 000 000 de partículas a 360 × 640 se hizo sobre CPU con una versión previa del renderizador. Los tiempos incluyen la lectura síncrona de la imagen. Las muestras de 20 fotogramas abarcan desde 27,94 ms de media con 10 000 partículas hasta 333,80 ms con un millón. La carga de la máquina variaba. Véase el [registro del barrido](tests/vulkan-benchmark.txt). El millón de partículas es una prueba de esfuerzo fuera de Android.

Para la captura de disrupción con el motor final a 540 × 960 se midieron 132 fotogramas con llvmpipe, 58,44 ms de media, 100,88 ms en p95 y 200 352 KiB de RSS máximo del proceso. El recíproco de la media equivale a 17,11 FPS, incluyendo lecturas síncronas. La simulación avanzó con paso fijo, independiente del tiempo real. No es una medición de presentación en Android. Se requieren pruebas sostenidas en el S25 FE para determinar FPS, tiempos de presentación, consumo, memoria, comportamiento térmico y autonomía. Los objetivos de 30, 60 y 120 FPS permanecen abiertos.

## Limitaciones pendientes

- **Cobertura científica**. La selección incluye 14 cuerpos del Sistema Solar, 320 exoplanetas, 48 578 estrellas y 84 004 fuentes de SDSS. No constituye un mapa completo del universo observable. Faltan muchos satélites y cuerpos menores, mapas de polvo y la capa Planck (la capa disponible es WMAP), cargas DESI y NED e identificación científica de filamentos, cúmulos y vacíos cosmológicos.
- **Escala y superficies**. Hay cambios de representación visibles y estrellas de catálogo de precisión limitada. Faltan el streaming regional progresivo, una caché con LOD jerárquico en disco, paquetes externos, terreno en cube-spheres con quadtree y texturas observacionales de más planetas.
- **Física**. La malla es artística. La lente y el disco son aproximaciones. El método local de gas es PIC con presión aproximada. Faltan SPH/DFSPH, magnetohidrodinámica, transporte radiativo, jets físicos, evolución estelar completa y simulaciones calibradas de supernovas, estrellas de neutrones y nebulosas en expansión. Los experimentos de colisión emplean eyección idealizada.
- **Renderizado y rendimiento**. La reproyección usa dos muestras y puede parpadear al desplazarse. No hay tablas relativistas precalculadas, oclusión completa del gas, compactación por cómputo ni integración de Swappy. El ajuste dinámico usa señales de temperatura y tiempos de fotogramas con umbrales sin calibrar. No se han validado todos los gestos multitáctiles en hardware.
- **Distribución**. La versión 0.1.4 se firmó localmente y la 0.1.12 se [firmó y publicó con GitHub Actions](tests/firma-actions.txt). El [historial del canal](actualizaciones.md) distingue las publicaciones manuales de las automáticas. Se verificaron por separado la descarga por HTTPS en la JVM y el [instalador interactivo con archivos locales en Android](tests/android.md). Queda pendiente el recorrido completo con la APK ARM64. Android requiere autorización del usuario para instalar desde una fuente externa.
