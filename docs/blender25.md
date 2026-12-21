# Personajes editables en Blender

Desde la raíz del proyecto, con Python 3, un compilador C++20 y Blender 4.3.2 instalado localmente, ejecuta

```sh
python3 tools/export_actors.py
```

Las variables `CXX` y `BLENDER` permiten elegir otros ejecutables. Los valores predeterminados son `g++` y `/usr/bin/blender`. No hace falta instalar módulos de Python ni tener una ventana de Blender abierta.

El programa compila `tools/export_actors.cpp`, evalúa `Studio::build(0)` para ambos personajes vestidos y guarda el resultado en `build/v25/Personajes.blend`. Cada ejecución correcta sustituye ese archivo. Guarda tus ediciones en otra ruta. Los datos intermedios se eliminan al terminar.

## Inspección y pruebas

En Blender, selecciona el objeto Rig en la colección de cada personaje y usa el modo Pose. Activa las superposiciones con Mayús+Alt+Z si quieres ver la estructura. Las articulaciones se encuentran en las posiciones de reposo de `Rig::bind`. Hay 21 huesos por personaje. Los sufijos .L y .R siguen al motor, con .L en X negativa. Las colas finales de cabeza, manos y pies son auxiliares de edición. El cambio de ejes transforma (x, y, z) en (x, −z, y), en metros. Las dos figuras se separan mediante traslaciones de los objetos Rig.

Un segundo proceso de Blender abre el archivo temporal y comprueba el orden de los vértices y caras, cantidades de cuadriláteros y triángulos, posiciones, UV por esquina, material, RGB original, jerarquías, pivotes y pesos normalizados por vértice. También gira el brazo derecho en memoria y comprueba el desplazamiento de un vértice de la mano. Imprime los recuentos calculados a partir de las mallas actuales. La pose de prueba se descarta antes de entregar el archivo.

Para renderizar la vista frontal de ambas figuras desde la línea de órdenes, usa

```sh
/usr/bin/blender -b build/v25/Personajes.blend -o /tmp/personajes- -F PNG -f 1
```

## Alcance

Se exportan las variantes predeterminadas, peinado y vestuario 0, ojos abiertos. La capa RGB conserva el color original por vértice. Vista añade una aproximación del iris y el brillo ocular para Workbench. Flex guarda la flexibilidad de cada vértice. Los UV proceden del motor y pueden superponerse. Los cuadriláteros se recuperan únicamente cuando los dos triángulos coinciden con el registro original. Blender puede elegir otra diagonal interna para representarlos.

El archivo conserva la geometría editable y el modificador Armature. La iluminación, las expresiones, la dinámica del cabello y ropa, los efectos de agua y viento y las animaciones de la aplicación no se transfieren como simulaciones o clips de Blender. El formato es reproducible en contenido, sin garantía de idénticos bytes entre versiones.

## Segunda versión

El GLB de Ellen se abre por separado con `python3 tools/export_ellen.py ellen_joe_v3_maid_zzz_sfm.glb`. El resultado es `build/v25/Ellen.blend`, con las seis mallas, sus texturas empaquetadas y la jerarquía del GLB. El importador desactiva la estimación automática de la pose de enlace y la fusión de vértices. Comprueba la geometría después de guardar y reabrir. En la primera versión, el material Onizaki conserva la textura empaquetada para la vista de materiales. Workbench usa colores de vértice.
