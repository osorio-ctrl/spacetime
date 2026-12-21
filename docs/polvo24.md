# Poblaciones estelares dentro del gas y las galaxias

Las nebulosas y los discos resueltos contienen puntos luminosos con posiciones tridimensionales fijas en coordenadas del objeto. El primer plano se desplaza más que el fondo cuando la cámara viaja lateralmente. La rotación del objeto arrastra también su población. El atlas observado, los sistemas individuales visitables y esta representación de estrellas no resueltas tienen funciones distintas. Estos puntos son procedurales, carecen de identificador de catálogo y no se pueden seleccionar individualmente.

## Recorrido de los rayos

`shaders/stellar_volume.glsl` intersecta la envolvente esférica y recorre las celdas cruzadas por el rayo con el algoritmo DDA tridimensional. Un hash entero de la celda, el tipo y la semilla proporciona la posición, el color y el brillo del candidato. La cámara, el reloj y el número de fotograma no intervienen en el hash. La marcha avanza simultáneamente por los ejes que empatan en una arista.

* El nivel general usa 17 celdas por radio. El nivel fino usa 68 y se desvanece a 0,24 radios del observador. Se omite en calidad baja. La marcha limita cada nivel a 78 pasos.
* El campo de una galaxia se comprime en su eje polar. Los brazos logarítmicos, el bulbo central y el ruido espacial a dos escalas modulan el brillo para producir asociaciones y zonas oscuras. La distancia de cada estrella al rayo se evalúa en el espacio sin comprimir.
* La anchura óptica tiene un mínimo relacionado con la huella del píxel y un límite angular durante la aproximación. El brillo y el color son ilustrativos. La extinción aproxima la profundidad óptica anterior a la fuente mediante la fracción de columna recorrida.
* La integración HDR de `nebulae.frag` protege las superficies de primer plano mediante intersecciones rayo–esfera y reduce la exposición del gas cuando la cámara entra en la nube. Se conserva un fondo celeste lejano de menor intensidad. El cuásar mantiene su propia representación de plasma.

El método evita guardar una lista completa de puntos en RAM. El límite de pasos y el filtro de una sola celda pueden recortar halos en las fronteras o atenuar puntos subpíxel. El perfil de brillo no constituye una medición fotométrica ni una reconstrucción de densidades observadas.

## Reproducción en Linux

```sh
tools/build_capture.sh build/polvo24/main
for zoom in 0 1 2
do
    build/polvo24/main/render --shaders build/polvo24/main/spv \
        --gesture 28 7 0 --gesture 3 "$zoom" 0 --advance 60 \
        --width 450 --height 320 --warmup 1 --frames 1 \
        --out build/polvo24/orion-"$zoom".png
done
```

Se puede comprobar el paralaje añadiendo `--gesture 2 0.03 0` antes del avance y comparando la imagen con la correspondiente a idéntica aproximación. Las pruebas de este módulo usan Vulkan por software en Linux. La carga térmica y el coste en el Galaxy S25 FE quedan por medir.
