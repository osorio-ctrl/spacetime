# Acceso a la costa desde el globo

Con la Tierra anclada, centra una costa y acerca la cámara con dos dedos. Cuando el destino del zoom queda por debajo de 1.025 radios terrestres, el motor busca primero una ciudad, un distrito cartografiado, un vuelo de dron o una pista. Si no encuentra ninguno, consulta la máscara de agua. Un ejemplo comprobado en Big Sur está en 36.4° N, 121.91308594° O.

En una costa detectada se abre la simulación hidráulica de playa. El pellizco amplía o reduce primero la vista local. Al alejarse por encima del factor 1.32, el motor vuelve al globo con la misma dirección de cámara y el mismo giro terrestre. Esta salida automática se reserva para la playa alcanzada desde el globo. Si se abre directamente desde las escenas, conserva sus controles locales.

El relieve de la playa y la evolución de las olas pertenecen al **modelo experimental** de la aplicación. La selección geográfica y las componentes del viento proceden de los datos empaquetados. No se reconstruye la playa concreta ni se comprueba que la orilla sea arenosa. Una costa rocosa también puede abrir la simulación.

## Cómo se elige el destino

- [landing.inl](../native/landing.inl) transforma la dirección de la cámara al marco terrestre, incluyendo la rotación sidérea y el giro manual. El detector de costa solo se ejecuta al entrar en una zona sin un destino local prioritario.
- [coast.hpp](../native/coast.hpp) interpola la cobertura de agua de [NOAA ETOPO2v2c](relieve.md) en `oceans.map`. Cada celda de la malla de 1024 × 512 representa la fracción de 64 muestras bajo la cota cero. Se considera costera una mezcla de entre el 20 % y el 80 % de agua.
- Para descartar depresiones interiores bajo el nivel del mar, se busca una componente de al menos 768 celdas conectadas por sus ocho vecinos con cobertura mínima de 64/255. Se permite el paso por el antimeridiano y se limitan las filas en los polos. El límite es una heurística específica de esta resolución. Se eligió por encima de las 663 celdas del mayor componente aislado de esta máscara, en la región del Caspio. La búsqueda termina al alcanzar el límite.
- En el interior de la tesela SRTM N36W122 de Big Sur, se exige además que el vecindario de 5 × 5 muestras de `sites.rgba` contenga cotas positivas y cotas de cero o inferiores. Si el recorte saldría de la tesela se usa el criterio global.
- La activación inicia el escenario hidráulico 1. Se muestrean las componentes este y norte del [viento histórico](meteorologia.md) en el punto visitado para inicializar el modelo de agua.

Lejos de Big Sur, una celda ocupa aproximadamente 39 km de norte a sur. Pueden activarse transiciones a kilómetros de la orilla, y algunas islas pequeñas y estrechos carecen de resolución suficiente. El mapa mide altura relativa al nivel del mar. La conectividad reduce falsas detecciones sin proporcionar una clasificación hidrográfica completa.

## Prueba reproducible

Desde la raíz del proyecto se puede compilar y ejecutar la prueba de CPU con los datos reales de la APK.

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Inative tests/coast.cpp native/physics.cpp native/catalog.cpp native/world.cpp -lz -o /tmp/spacetime-coast
/tmp/spacetime-coast
```

[La prueba](../tests/coast.cpp) pasó en Linux. Verifica la costa, el océano abierto, zonas interiores, el Caspio y la diferencia entre orilla, montaña y mar en Big Sur. Una máscara de prueba adicional comprueba la continuidad en ±180° y los polos. Con gestos de la API nativa comprueba el acceso al agua, la ampliación local, la restauración de la cámara y del giro, el acceso manual independiente, la prioridad de Bombay en una celda mixta y el ascenso desde una calle hasta la vista terrestre. No mide rendimiento ni gestos físicos en el Galaxy.
