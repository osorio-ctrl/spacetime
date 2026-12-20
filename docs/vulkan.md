# Motor Vulkan y reproducción de pruebas

## Ruta de renderizado

El núcleo de Android y el banco de pruebas de Linux comparten `native/renderer.cpp`, la cámara, las simulaciones y el código GLSL. La diferencia de salida importa al interpretar las mediciones. Android presenta con una cadena de intercambio FIFO y Linux copia la imagen RGBA8 a memoria del anfitrión. El programa de captura escribe un PNG directamente con zlib.

1. La selección de dispositivo requiere Vulkan 1.1, una cola gráfica con cómputo, soporte de presentación en Android y formato HDR con mezcla y filtrado lineal. La prioridad es RGBA16F. B10G11R11F es una alternativa de menor precisión sin canal alfa, con pérdida de la máscara de oclusión de las partículas y la cuadrícula. Solo se probó la ruta RGBA16F en Linux.
2. La cámara usa doble precisión en CPU. La GPU recibe el bloque `Frame` con coordenadas de objetos relativas a la cámara. Las estrellas de catálogo usan un búfer adicional. La Tierra y la Luna comparten una textura sRGB con 12 niveles de detalle disponibles para el muestreo.
3. En la escena de disrupción de marea el primer despacho genera una malla de densidad y momento a partir del gas. El segundo integra o actualiza las partículas. En las otras escenas se omite el primer despacho. Las barreras ordenan lectura, escritura y reutilización de ambos búferes.
4. En una sola pasada HDR se dibujan la escena por píxel, las cintas trianguladas de la cuadrícula y los cuadriláteros de las partículas y el catálogo estelar. La mezcla aditiva pondera los fragmentos por el alfa del destino para reducir su visibilidad sobre objetos opacos. La prueba en el sombreador de vértices descarta cuadriláteros fuera de la vista. El dibujo indirecto es instanciado y la CPU escribe la cantidad total de instancias. No hay compactación de instancias mediante cómputo.
5. Cuatro reducciones sucesivas producen la pirámide de brillo. El posprocesado aplica antialiasing temporal, bloom, exposición, mapeo tonal y tramado en una pasada de resolución completa. Los perfiles medio y alto alternan dos imágenes HDR con desplazamientos subpíxel opuestos. El sombreador reproyecta las direcciones según la rotación y rechaza muestras por cambios de brillo, silueta, paralaje, escena y cuadrícula. El método estima el paralaje con la distancia de enfoque. No utiliza vectores de movimiento por píxel. Pueden persistir parpadeos durante desplazamientos rápidos.
6. En calidad baja se libera la segunda imagen HDR y se desactiva el desplazamiento temporal. Un cambio de tamaño o de número de imágenes espera a la cola antes de reconstruir las vistas y actualizar los descriptores. Esta operación puede producir un salto puntual en el tiempo de cuadro. Hay dos juegos de comandos y uniformes, con una valla por juego y un semáforo de fin por imagen de presentación.

El asignador es [Vulkan Memory Allocator 3.2.1](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator/blob/v3.2.1/include/vk_mem_alloc.h), © 2017–2025 Advanced Micro Devices, Inc., licencia MIT incluida al inicio de `native/third_party/vk_mem_alloc.h`. Los 32 MiB reservados para el estado de partículas permiten ensayos de hasta 1 048 576 muestras sin reasignación. Aumentar la carga en la prueba no cambia el presupuesto de partículas en Android.

## Atlas y superficies en 0.1.16

Tres imágenes adicionales RGBA8 lineales usan los enlaces 8 a 10. Los canales contienen alturas de Tierra, Luna y Marte con nubosidad base, anisotropía de WMAP con fracción marina, verdor y registro de fauna, y cuatro fechas MODIS. Se prepara cada textura una sola vez al crear el dispositivo. Las lecturas de disco y los envíos se hacen en el hilo de renderizado. El bloque uniforme ocupa 3952 bytes. Se parametriza la superficie por entidad y se resta el anclaje antes del paso a precisión simple.

El desplazamiento geométrico se resuelve por [intersección radial del rayo](terreno.md). Una esfera interior conservadora permite omitir el cálculo del fondo detrás de ciertos planetas opacos. En la cuadrícula, cada una de las 258 líneas se dibuja como una instancia. Cada segmento usa cuatro esquinas distintas y seis índices en lugar de recalcular las dos esquinas compartidas. Sigue habiendo 192 segmentos por línea. El búfer de índices ocupa 2304 bytes. La eficiencia efectiva de la caché de vértices depende del controlador.

## Pruebas de Linux

Se necesitan C++20, zlib, los encabezados de Vulkan, el cargador, un controlador Vulkan 1.1 y glslangValidator. La prueba de validación necesita también las capas de Khronos. Desde la raíz del repositorio se puede ejecutar lo siguiente.

```bash
tools/build_capture.sh
build/capture/render --shaders build/capture/spv --scene 0 --frames 5 --out escena.png
build/capture/render --shaders build/capture/spv --scene 1 --gesture 10 0 0 \
  --dt 0.1 --warmup 21 --frames 2 --out tierra.png

g++ -std=c++20 -O2 -Inative tests/render_lifecycle.cpp \
  native/{renderer,world,catalog,physics}.cpp -lvulkan -lz -pthread -o build/capture/lifecycle
VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation \
VK_LAYER_ENABLES=VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT \
build/capture/lifecycle build/capture/spv
```

La prueba de ciclo de vida completó las ocho escenas, 64 cuadros por ejecución, sin mensajes de validación en Linux con Mesa 25.0.7 y la capa de Khronos 1.4.309. Se comprobó tanto con glslangValidator como con los binarios SPIR-V de Gradle optimizados por glslc en el NDK 27.2.12479018. Comprueba que la salida sea opaca, tenga contraste y cambie tras una rotación y una conmutación de cuadrícula. Alterna escalas 1 y 0,73, los tres perfiles y ambos juegos de comandos. Verifica que el perfil bajo libere memoria HDR. [Registro de la prueba](tests/vulkan-lifecycle.txt).

## Ensayo de carga

**Estas cifras corresponden a llvmpipe por CPU en Linux. El rendimiento y la estabilidad térmica del Galaxy S25 FE siguen sin medir.** El entorno tuvo una cuota de cuatro CPU compartidas con otras tareas. El controlador fue Mesa 25.0.7, LLVM 19.1.7 de 256 bits. Esta serie se midió con glslangValidator durante la integración, antes de los últimos cambios en el sombreador de escena y el catálogo. La escena 0 se ejecutó a 360 × 640, resolución interna completa, calidad 2, cuadrícula activa y paso fijo de 1/60 s. Cada fila es una ejecución independiente de cuatro cuadros de calentamiento y veinte medidos. Se contabilizó la simulación, el envío, la espera síncrona de finalización y la lectura de cada imagen. La compilación de sombreadores, la carga y la codificación PNG quedan fuera del tiempo por cuadro.

| Partículas | Media ms | p95 ms | FPS medios | RSS máximo KiB |
| ---: | ---: | ---: | ---: | ---: |
| 10 000 | 27,94 | 30,31 | 35,79 | 166 624 |
| 16 384 | 37,80 | 67,31 | 26,45 | 169 752 |
| 32 768 | 41,74 | 45,50 | 23,96 | 175 976 |
| 65 536 | 58,69 | 70,63 | 17,04 | 185 632 |
| 100 000 | 72,34 | 80,03 | 13,82 | 193 824 |
| 250 000 | 169,98 | 244,32 | 5,88 | 221 236 |
| 500 000 | 333,92 | 390,36 | 2,99 | 263 480 |
| 1 000 000 | 333,80 | 420,40 | 3,00 | 271 184 |

[Registro completo](tests/vulkan-benchmark.txt). VMA registró 58 485 856 bytes de asignaciones activas por ejecución. El RSS corresponde al proceso completo, incluido el controlador. La variación de carga compartida y la corta duración impiden extrapolar la relación entre partículas y FPS. El millón de muestras se probó como límite de carga fuera de pantalla, sin habilitar esa cantidad para la aplicación. En los escalones superiores se comprobó que el paso anterior acabara con p95 inferior a 900 ms y RSS por debajo de 512 000 KiB para limitar el ensayo en esta máquina.

```bash
for n in 10000 16384 32768 65536 100000 250000 500000 1000000
do
  build/capture/render --shaders build/capture/spv --scene 0 --width 360 --height 640 \
    --warmup 4 --frames 20 --particles "$n" --out - || break
done
```

Se repitieron los tres primeros tamaños con el código actualizado y los [binarios de Gradle del NDK](tests/vulkan-ndk.txt) bajo el mismo controlador de Linux. Se midieron 36,68 ms, 22,90 ms y 27,94 ms de media, respectivamente. La primera prueba tuvo p95 de 79,63 ms. Estas diferencias entre series incluyen la variabilidad del anfitrión y no permiten atribuir una mejora al compilador. Para repetir esta variante tras compilar Android, se usa `--shaders app/build/generated/spirv`.

Para caracterizar el teléfono faltan mediciones sostenidas en cada escena, distribución de tiempos de presentación, consumo de memoria real del dispositivo, frecuencia de refresco, respuesta térmica y estado de la batería. La prueba sin superficie de Linux no ejercita la presentación nativa de Android.
