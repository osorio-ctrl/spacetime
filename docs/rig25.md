# Articulación de los avatares adultos

`native/atelier/rig.hpp` comparte los puntos anatómicos y las 21 articulaciones de `mesh.hpp`. Las distancias se expresan en metros, con Y hacia arriba y Z hacia delante. Ambos cuerpos tienen la misma altura de referencia. El pivote del hombro está a 16,5 o 18,6 cm del plano medio según el modelo.

## Movimiento y selección de fase

El controlador recibe la acción solicitada y el tiempo transcurrido en segundos. Genera los movimientos mediante funciones periódicas y cinemática inversa. No usa secuencias de captura de actores ni modelos entrenados.

| Acción | Duración de un ciclo | Comportamiento |
|---|---:|---|
| 0 | Estática | Postura de referencia exacta |
| 1 | 4,60 s | Respiración, desplazamiento del peso y mirada |
| 2 | 1,04 s | Marcha con doble apoyo |
| 3 | 0,72 s | Carrera con fase aérea |
| 4 | 6,40 s | Flexión, rotación del torso y elevación de brazos |

El índice de *motion matching* contiene 64 fases de cada acción. Al cambiar de acción se evalúan las 64 candidatas de la nueva familia. La puntuación combina las distancias cuadráticas entre las posiciones de los tobillos y la pelvis, las velocidades de los pies escaladas a 58 ms y los ángulos de los brazos ponderados por 0,155 m/rad. Se penaliza un cambio de pie de apoyo. Se elige la fase de menor coste y se siguen evaluando los movimientos entrante y saliente durante una transición de 280 ms con interpolación quíntica. Si la acción vuelve a cambiar antes de terminar, se conserva como origen la última postura mezclada.

En la marcha y la carrera la pelvis se mantiene en torno al origen. Los tobillos retroceden a velocidad constante durante el apoyo, como en una cinta de correr. El retorno de cada pie tiene la misma velocidad longitudinal al despegar y al volver al suelo. La altura del tobillo en el apoyo es de 8,8 cm. La rodilla se calcula mediante la intersección de dos esferas con radios iguales a las longitudes del muslo y la pierna. El plano de flexión se obtiene de la postura de referencia. El controlador baja la pelvis progresivamente al acercarse al límite de extensión. Los dedos del pie siguen la orientación del calzado.

`joint` devuelve el pivote en el espacio animado. `transform` transforma un punto absoluto de la malla base mediante el giro y la traslación de un hueso. El mezclado por pesos pertenece al dibujado de la malla. `accel` estima la aceleración de la cabeza sin añadir la gravedad. Se filtra y limita a 38 m/s² para los componentes secundarios. Una pausa o un paso mayor de 120 ms reinician la estimación.

## Pruebas reproducibles

Desde la raíz del proyecto se puede ejecutar el ensayo de CPU.

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Inative tests/rig25.cpp -o /tmp/rig25
/tmp/rig25
```

Se midieron 960 pasos por ciclo en cada uno de los dos cuerpos. La marcha dio un 61,98 % de apoyo por pie y una velocidad virtual de 0,875 m/s. En carrera fueron 36,98 % y 2,508 m/s. Los máximos de aceleración filtrada de la cabeza fueron 10,15 y 23,68 m/s² respectivamente. En la secuencia de cambios a 120 Hz el mayor desplazamiento de cualquier pivote entre pasos consecutivos fue de 4,26 cm.

El ensayo verifica las longitudes articulares, los ejes ortonormales, los puntos de referencia del talón y la puntera, los límites de rodilla y codo, la repetición del ciclo, la selección de fase, las pausas y las interrupciones rápidas. No mide el rendimiento de Android ni descarta que una prenda atraviese la piel. El modelo no resuelve equilibrio físico, colisiones de extremidades, pendientes de suelo ni articulaciones independientes de los dedos de las manos.
