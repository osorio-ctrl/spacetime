# Luna y Sol · 0.1.28

En **☰ → Personajes**, vuelve a abrir ☰ y elige **Mujer low poly** u **Hombre low poly**. La cámara empieza de frente. Puedes girarla con un dedo o elegir Perfil en el menú.

![Luna y Sol de frente y de perfil](capturas/lowpoly28/vistas.jpg)

Los dos modelos estáticos sustituyen las siluetas holgadas de [0.1.27](lowpoly27.md). Luna sigue la referencia deportiva enviada. Sol adapta ese corte a una silueta masculina con camiseta de tirantes. Los dos conservan los hombros al descubierto. La ropa del torso se dibuja sobre el contorno del cuerpo y el borde de los pantalones comparte la sección superior de cada pierna. La ropa forma parte del diseño fijo. Las prendas no se pueden quitar por separado.

![Rostros de frente y de perfil](capturas/lowpoly28/rostros.jpg)

| Modelo | Triángulos | Ancho en los hombros | Ancho de la cabeza con pelo |
|---|---:|---:|---:|
| Luna | 5.152 | 275 mm | 341 mm |
| Sol | 4.790 | 326 mm | 346 mm |

Las medidas corresponden a cortes horizontales del modelo en la parte superior de los brazos y en el pelo sobre las cejas. Son proporciones de diseño. La prueba en el generador detecta aumentos de anchura que alteren la silueta. Las imágenes se capturaron con Vulkan en Linux.

![Mallas](capturas/lowpoly28/mallas.jpg)

Para reconstruir las mallas, abrir y validar el archivo editable de Blender y ambos GLB y repetir las capturas, usa NumPy, Blender 4.3 y el entorno Vulkan del proyecto.

```sh
python3 tools/lowpoly/build.py
blender -b --factory-startup --python-exit-code 1 -P tools/lowpoly/export.py
tools/test_cpu.sh
tools/build_capture.sh build/v28
tools/lowpoly/capture.sh
```

Los archivos se generan en `build/v28`. No se añadieron animaciones ni variantes de vestuario.
