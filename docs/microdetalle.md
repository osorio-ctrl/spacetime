# Microdetalle de las superficies

Las vistas de paisaje y las de cuerpos del atlas comparten `shaders/landscape_micro.glsl`. El detalle fino se genera en coordenadas del material para que permanezca sobre la misma ladera durante la rotación de la cámara. Es una reconstrucción visual procedural. Las alturas físicas, el radio de colisión, la solución hidráulica y las texturas científicas mantienen su escala original.

## Escala y filtrado

El shader estima el ancho de un píxel sobre el material a partir de la distancia al impacto, el campo de visión y la resolución interna. Lo divide por el coseno del ángulo de incidencia en valor absoluto, con un mínimo de 0,15 para limitar la corrección en el horizonte. Es una aproximación isotrópica.

Una retícula tridimensional rotada aporta valores mediante interpolación cúbica de ocho esquinas con identificadores enteros. Las derivadas analíticas de cada banda dan pendientes locales en unidades de celda. Las frecuencias consecutivas se separan por un factor de cuatro. La mezcla cambia suavemente con el logaritmo de la huella del píxel. Se atenúa la banda base hasta suprimirla a 0,41 celdas por píxel. El perfil mínimo usa una o dos evaluaciones según la transición de escala y los demás añaden una banda gruesa.

| Material | Unidad del shader | Frecuencia base | Uso |
|---|---|---:|---|
| Terreno local | metro | 0,85 | Grano de roca y arena, pendiente tangencial atenuada por humedad |
| Agua local | metro | 0,64 | Ondulación movida por viento y variación de espuma |
| Suelo planetario y lunar | radio del cuerpo | 180 | Albedo y normales de iluminación |
| Mar terrestre | radio terrestre | 1100 | Crestas y brillos modulados por el viento |
| Gigantes gaseosos | radio del cuerpo | 48 | Filamentos alargados en las bandas de nubes |
| Fotosferas | radio estelar | 128 | Brillo de gránulos en movimiento |

En los gigantes se toma una profundidad óptica representativa para el detalle. La integración volumétrica principal sigue determinando la opacidad. Los tamaños relativos de la granulación solar y de los remolinos son artísticos. El filtrado limita la frecuencia nominal de las bandas y puede persistir aliasing en reflejos y siluetas.

## Comprobación

Compilación de `scene.frag` y `landscape.frag` con `glslangValidator -V` y validación con `spirv-val`. Comparación de capturas Vulkan fuera de pantalla con llvmpipe a 280 × 420, calidad 2. Para repetir las vistas, compilar el capturador con `tools/build_capture.sh`, usar `--advance 21 --warmup 1 --frames 1 --dt .05` y aplicar los siguientes gestos.

| Vista | Argumentos adicionales |
|---|---|
| Ladera | `--gesture 27 4 0 --gesture 3 1.5 0` |
| Cascada | `--gesture 27 2 0 --gesture 3 .96 0` |
| Júpiter | `--gesture 15 6 0 --gesture 3 1.985 0` |
| Sol | `--gesture 15 1 0 --gesture 3 1.414 0` |
| Marte | `--gesture 15 5 0 --gesture 3 1.414 0` |
| Luna | `--gesture 15 10 0 --gesture 3 1.41 0` |
| Montañas terrestres | `--gesture 27 11 0` |

Estas capturas verifican la salida del renderizador de escritorio. Quedan pendientes la estabilidad temporal al navegar en Android y el coste en la GPU del Galaxy S25 FE.
