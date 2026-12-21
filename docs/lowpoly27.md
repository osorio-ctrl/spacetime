# Luna y Sol · 0.1.27

En **☰ → Personajes**, vuelve a abrir ☰ y selecciona **Mujer low poly** u **Hombre low poly**. Cada opción tiene un único diseño estático. La cámara admite giros, desplazamiento, zoom y los encuadres Retrato, Cuerpo, Mano y Perfil. Las vistas Color y Malla usan los mismos polígonos.

![Frente, tres cuartos, perfil y espalda](capturas/lowpoly27/vistas.jpg)

Luna usa trenzas, gorra bicolor, chaqueta universitaria con un tigre en la espalda, pañuelo, falda plisada y zapatillas altas. Sol adapta la ropa urbana de la primera referencia a una silueta masculina, con gorra, camiseta ancha, bandolera, pantalón cargo y zapatillas de suela gruesa. Las referencias aportadas incluyen obras atribuidas en las capturas a JoyfulChase y Kathy Díaz (Priichu). Los rostros, colores, estampados y detalles en ángulos sin referencia son interpretaciones propias. Los modelos se construyeron desde cero.

![Retratos](capturas/lowpoly27/rostros.jpg)

## Geometría

| Modelo | Polígonos editables | Triángulos en Android y GLB |
|---|---:|---:|
| Luna | 2.911 | 6.375 |
| Sol | 2.673 | 5.834 |

Se usan piezas independientes, colores por cara y sombras de dos tonos fijas. La vista de malla conserva los bordes de los polígonos originales. El GLB usa colores lineales por vértice y KHR_materials_unlit. El archivo editable de Blender conserva los grupos de objetos y los polígonos antes de triangular. Los personajes se diseñaron para inspección visual. Algunas piezas superpuestas, como ojos, costuras y bordados, se apoyan sobre otras superficies. No tienen rig, animaciones, físicas ni variantes de vestuario.

![Mallas](capturas/lowpoly27/mallas.jpg)

## Reproducir

Desde la raíz del proyecto con NumPy, Blender 4.3 y el entorno de captura Vulkan instalado, ejecuta estos comandos.

```sh
python3 tools/lowpoly/build.py
blender -b --factory-startup --python-exit-code 1 -P tools/lowpoly/export.py
tools/test_cpu.sh
tools/build_capture.sh build/v27
tools/lowpoly/capture.sh
```

Los archivos Luna.glb, Sol.glb y SPACETIME-LowPoly.blend se escriben en build/v27. La exportación abre otra vez los tres archivos y verifica los recuentos de triángulos. La prueba nativa comprueba las áreas, índices, cambio de encuadre sin movimiento de vértices, lectura incompleta, vista de malla y regreso al estudio. Las capturas proceden de Vulkan sobre llvmpipe en Linux.
