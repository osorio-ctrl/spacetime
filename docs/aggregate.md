# Agregación y redondeo por autogravedad

El experimento 13 usa `native/aggregate.hpp`. Cuatro enjambres de siete asteroides comienzan en reposo baricéntrico conjunto, con velocidades de rotación y contracción. La nube inicial tiene un radio de 4,878 unidades y los radios individuales van de 0,27 a 0,36. La gravedad es newtoniana suavizada, con *G* = 1. Para estos 28 cuerpos el integrador Velocity Verlet suma directamente todas las parejas.

Una colisión inelástica combina masas y volúmenes. El nuevo centro y su velocidad son los del centro de masa. Se conserva el momento angular relativo en forma de espín sin resolver. Se retiene el identificador más antiguo de cada pareja. El cuerpo 0 mantiene su identidad durante todo el proceso.

Para estimar si la gravedad vence la resistencia del material se usa la presión central de una esfera homogénea, *P* = 3 *G M*² / (8 π *R*⁴). La irregularidad *I* empieza en 1 y se combina en proporción a la masa al fusionar dos cuerpos. Si *P* supera 0,021 en las unidades de este experimento, *I* disminuye hacia cero a razón de −*I* (*P* / 0,021 − 1) / 2 por segundo simulado. Al cambiar la masa o el radio cambia la rapidez de relajación. Es una aproximación escalar que omite deformaciones elásticas, rotura y evolución de la porosidad. El radio de colisión sigue siendo el radio equivalente por volumen.

## Prueba reproducible

Desde la raíz del proyecto se puede ejecutar el ensayo de CPU.

```sh
mkdir -p build
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Inative native/physics.cpp tests/aggregate.cpp -o build/aggregate
build/aggregate
```

Con intervalos de 1/30, 1/60, 1/90 y 1/120 s hubo cuatro agregados a los 6 s. La última fusión se registró entre 11,375 y 11,400 s. El cuerpo final alcanzó un radio de 0,971874. A los 18 s su irregularidad era inferior a 0,01. El máximo error absoluto de momento angular fue inferior a 6,2 × 10⁻¹⁶. Se verificó también la conservación del volumen, masa y momento lineal, y el reinicio del experimento a los 23 s. Los intervalos son pasos de prueba de la simulación y no mediciones de rendimiento gráfico.
