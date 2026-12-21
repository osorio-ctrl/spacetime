# Transporte local

`native/transit.hpp` genera geometría en metros con el eje Y vertical, X hacia el este y Z hacia el sur. `city::moveTraffic` calcula traslaciones en función del tiempo acumulado en segundos. Cada vértice guarda un grupo y el sombreador aplica su desplazamiento en la GPU. El grupo cero permanece fijo. Las escenas usan mallas independientes y pueden reutilizar los mismos índices.

## Ciudad procedural

La avenida central dispone de un carril interior por sentido a 1,52 m del eje. Los grupos 1 a 48 reutilizan la carrocería de los coches estacionados y añaden faros y pilotos emisivos. El número de coches visibles responde a la ocupación del barrio. El orden de activación distribuye los coches por la avenida. Cada sentido comparte una velocidad, 10,6 o 11,8 m/s. La elevación sigue el perfil de la calle en el centro del coche.

Las manzanas entre las calles X = 180 y 270 se reservan para un canal. El tablero sigue la calzada transversal de `urban.hpp`. Hay diez puentes de arco, paseos, embarcaderos y lanchas amarradas. El plano de agua se sitúa 4,13 m bajo la cota mínima muestreada en el canal para permitir el paso bajo los puentes. Los grupos 49 a 56 corresponden a ocho lanchas en dos rutas, con un pequeño desplazamiento vertical periódico.

Los recorridos son cinemáticos y cíclicos. El tráfico se renueva en los extremos del tramo y la ocupación puede cambiar por saltos. Los demás vehículos permanecen estacionados. No se calculan desvíos, colisiones, maniobras de atraque ni fuerzas hidrodinámicas sobre los cascos. El oleaje visual pertenece al material de agua.

## Aeródromos

Los registros de `airfields.tsv` suministran el emplazamiento, rumbo verdadero, longitud, anchura, designador, categoría de superficie y bandera de iluminación. La transformación desde una coordenada lateral u y otra longitudinal s es

```
X = u cos θ + s sen θ
Z = u sen θ − s cos θ
```

La franja tiene su centro en el origen. La designación pintada toma los dos números de cabecera disponibles, omite sufijos y usa el rumbo redondeado cuando falta una designación válida. Los acabados se agrupan por palabras clave del catálogo. En la escena de pistas pavimentadas de al menos 1200 × 21 m aparecen una terminal, una torre de control y reactores de dos motores. Las pistas pequeñas, de tierra o de césped usan hangares y una avioneta de ala alta. La indicación de pista iluminada controla las balizas. La clasificación es una convención gráfica.

El modelo visual de despegue acelera hasta el centro y aumenta gradualmente la pendiente hasta un 12 %. El grupo 1 mueve el fuselaje. En el reactor, los grupos 2 a 4 recogen el tren de aterrizaje. La avioneta tiene tren fijo. El ciclo se reinicia después del ascenso. La trayectoria prescinde del cabeceo, aerodinámica y viento. Los edificios, calles de rodaje, aeronaves, paisaje circundante y operaciones son genéricos. Las dimensiones del modelo de avión y la velocidad simulada pueden ser inadecuadas para pistas muy cortas o estrechas. Estos escenarios carecen de validez operacional.

## Verificación

Desde la raíz del proyecto se ejecuta

```sh
c++ -std=c++20 -O2 -Wall -Wextra -Werror -Inative tests/transit.cpp -o /tmp/spacetime-transit
/tmp/spacetime-transit
```

La prueba comprueba índices y grupos, áreas de triángulos, coordenadas finitas y presupuesto geométrico. Muestrea 2101 instantes en la avenida y el canal, con ocupaciones extremas, separación y repetibilidad. Comprueba cuatro pistas, el rumbo, la carrera de despegue, el ascenso y la retracción del tren en los reactores. En la ejecución local se contabilizaron 41 078 triángulos adicionales en el barrio y de 10 213 a 36 540 en esos cuatro aeródromos. Estas cifras describen geometría y no permiten deducir la tasa de fotogramas del teléfono.
