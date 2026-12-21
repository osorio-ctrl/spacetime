# El Atlas de papel · 0.1.35

En **☰ → Ciudades → Puente y canal**, mira hacia el horizonte. Al activar el ciclo solar, las nubes y sus reflejos cambian de azul a durazno y violeta. Los barcos conservan su recorrido por el canal.

![Cielo y canal en el motor Vulkan](capturas/papel35/canal.jpg)

En **☰ → Ciudades → Interior de una casa** hay dos lámparas sobre la sala y el comedor. La electricidad del barrio alimenta la iluminación. En la mesa, el lomo de un libro abierto sostiene un velero desplegable.

![Sala, libro y cortinas plegadas](capturas/papel35/home.jpg)

En **☰ → Jugar con Luna**, gira hacia las farolas para ver cómo se doblan los banderines. El enfoque sigue a los protagonistas mientras te mueves. Se conservan los cuadros 2D y los controles.

![Bandera de la plaza](capturas/papel35/pennant.jpg)

![Los dos protagonistas en la avenida](capturas/papel35/luna.jpg)

## Cómo se dibuja

El paso de color común suaviza los medios tonos, enfría las sombras, calienta las altas luces y entinta el lado oscuro del contorno. La intensidad se reduce en el espacio y al usar visión nocturna. Se mantienen independientes el visor de modelos, la interfaz y las ilustraciones fijas. El día despejado y su reflejo comparten un mismo cielo procedural. Con lluvia vuelve gradualmente el banco volumétrico.

Las caras de las maquetas llevan coordenadas de corte independientes de las texturas. Los contornos exteriores revelan la fibra clara del cartón y un trazo interior. Las diagonales de triangulación quedan ocultas. Las tramas de papel, las líneas de vidrios y los motivos impresos se filtran por tamaño en pantalla. El formato de vértice conserva sus 28 bytes. Las mallas fotogramétricas mantienen la textura capturada y reciben el tratamiento de color y grano sin dibujar las aristas de sus triángulos.

## Movimiento y límites

Cada una de las cuatro clases de papel comparte una tira de siete articulaciones. Se integran gravedad, momento de la presión del aire, flexión elástica, amortiguamiento y absorción de agua a 240 pasos por segundo simulado. Los anclajes se mantienen fijos. Se limita el avance a 0,25 segundos por cuadro para evitar picos al reanudar o al acelerar mucho el reloj. Las banderolas, los faldones de los toldos, las cortinas y las faldillas traseras del tráfico usan distintos gramajes y exposición. Las hojas y los recortes de los personajes reciben una fracción de la inclinación.

Los edificios y las carrocerías conservan su estructura rígida. La flexión es una aproximación por tiras con topes. No se simulan desgarros, arrugas permanentes ni autocolisiones generales. Las sombras de la geometría fija se calculan con las piezas en reposo. Los reflejos de los edificios se estiman con el mapa de alturas del barrio.

## Comprobaciones reproducibles

Ejecuta `tools/test_cpu.sh` para comprobar las articulaciones, la pausa, las dimensiones de las mallas, los accesos y el tránsito. La prueba de papel compara 120 segundos simulados a 30 y 60 cuadros por segundo, con y sin ráfagas. Para ver la misma escena en Linux con Vulkan y los recursos locales del juego, ejecuta

```sh
tools/build_capture.sh build/papel
build/papel/render --shaders build/papel/spv --width 1152 --height 648 \
    --gesture 30 5 0 --gesture 30 -10 0 --gesture 31 1 0 \
    --dt 0.04166666666667 --advance 265 --frames 4 --out canal.png
```
