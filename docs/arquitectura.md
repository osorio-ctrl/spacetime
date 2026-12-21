# Visita al centro urbano

Las ciudades generadas incluyen tres manzanas de arquitectura original. La latitud y la longitud orientan la selección de materiales, remates de los campanarios y arbolado. La semilla de la ciudad determina la distribución de plantas, los cuadros, la altura del tejado y otros detalles. El trazado de las tres manzanas se mantiene para facilitar la exploración. Es una interpretación artística sin correspondencia comprobada con edificios reales de cada localidad. Los escaneos y los barrios importados conservan sus propios datos.

Las coordenadas locales están en metros. El eje Y apunta hacia arriba y el norte corresponde a Z negativa. Desde el centro de cada calle, las entradas se ven al mirar al norte desde el sur de la manzana.

| Lugar | Centro X, Z | Acceso y recorrido |
| --- | --- | --- |
| Plaza | −45, 0 | Rodea la fuente en −45, 8 y sube al pórtico de la iglesia en −45, −5. La nave tiene bancos, pasillo central y altar. Hacia el este se encuentra el monumento de anillos. |
| Galería | −45, 90 | Entra por −45, 101. Los pasos entre los paneles conducen al fondo. Las esculturas, el techo de vigas y los paisajes en relieve están construidos con geometría tridimensional. |
| Vivienda | 45, 90 | Entra por 45, 97. A la izquierda están la sala y los libros, a la derecha el comedor. Dos pasos a ambos lados del cuadro llevan al dormitorio y a la cocina. El camino de tierra cruza el jardín. |

## Implementación y comprobación

`native/urban.hpp` reserva las manzanas y utiliza una secuencia aleatoria independiente para cada edificio. `native/civic_arch.hpp` construye los interiores, los objetos y la vegetación sobre el terreno local. Cada uno de los ocho paneles de cubierta de la galería mide 7 × 11,5 × 0,41 m y pertenece a un grupo de movimiento distinto, del 112 al 119. Las vigas permanecen fijas. Los materiales emisivos incluyen los colgantes del comedor y la iluminación lineal del museo.

La prueba se ejecuta desde la raíz del proyecto.

```sh
mkdir -p build/civicart
g++ -std=c++20 -O2 -Inative tests/civic_arch.cpp -o build/civicart/civic_arch
build/civicart/civic_arch
```

En Linux, las siete variantes ensayadas sumaron entre 42 696 y 52 076 triángulos por conjunto de tres manzanas. La prueba revisa los índices y el área de los triángulos, cuenta los vértices de cada panel y comprueba que una línea horizontal a altura de cámara atraviese el centro de ambas entradas. El resultado cubre esas semillas y esas trayectorias.

A pie, `native/walking.hpp` divide el barrio en celdas de ocho metros y comprueba los obstáculos al nivel de las rodillas y los hombros. Las puertas son huecos en los muros. Los objetos muy bajos, las piezas sueltas y los vehículos pueden atravesar al observador. La fuente muestra chorros geométricos parabólicos y un material de agua con ondulación. El caudal y la presión carecen de simulación hidráulica propia. El arte y la decoración se generan en el dispositivo sin descargar imágenes.

## Prueba visual con Vulkan

Con el compilador de GLSL, Vulkan y las dependencias del proyecto instaladas, el siguiente comando genera vistas de la plaza, la galería y la vivienda de la primera ciudad.

```sh
tools/build_capture.sh build/civicart
for i in 7 8 9
do
    build/civicart/render --shaders build/civicart/spv \
        --gesture 30 1 0 --gesture 30 -"$i" 0 \
        --out build/civicart/preset"$i".png --width 560 --height 370 --frames 1 --warmup 1
done
```

El mapa de sombras estático excluye las piezas móviles. Por ello el suelo de la galería puede recibir luz solar entre las vigas con la cubierta aún colocada.
