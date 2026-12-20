# Entrada atmosférica en gigantes

`native/entry.hpp` sigue una nube de fragmentos como un único cuerpo balístico. El radio visible de cada planeta vale 1. La roca inicial tiene radio visual 0,065 y masa normalizada 1. Parte de (−0,95, 1,15, 0,95) con velocidad (0,217, −0,249, −0,012) multiplicada por el factor de entrada. El reloj usa segundos de simulación y vuelve al inicio a los 14 s.

## Modelo

La aceleración exterior es −μ **r** / |**r**|³. Para radios menores que 1 continúa como −μ **r**, campo de una esfera homogénea. El cruce del nivel de nubes no activa ninguna colisión. La densidad relativa crece como ρ₀ exp((1 − *r*) / *H*). Se limita el exponente a 15 por estabilidad. Las alturas efectivas están exageradas para que la entrada sea visible.

| Planeta | Tipo | μ en radios³/s² | *H* en radios | ρ₀ relativa |
| --- | --- | --- | --- | --- |
| Júpiter | 6 | 0,0148 | 0,028 | 1,00 |
| Saturno | 7 | 0,0077 | 0,031 | 0,89 |
| Urano | 8 | 0,0143 | 0,027 | 1,08 |
| Neptuno | 9 | 0,0184 | 0,026 | 1,14 |

Los parámetros gravitatorios aproximan la escala de GM/R³ de cada gigante con unos 200 segundos físicos por segundo visual. Los demás parámetros son elecciones de simulación. El radio gráfico de la roca exagera su tamaño y no establece una masa real. El perfil exponencial omite las capas de composición, los vientos, el transporte radiativo y los cambios de fase.

La presión dinámica *q* = ρ v² / 2 determina la ruptura. Cuando supera 0,008, la fracción intacta decae con tasa 6 ln(*q*/0,008). Para una fracción fragmentada *F* y masa balística *m*, el área efectiva es *A* = *m*^(2/3) (1 + 8 *F*). La nube presenta más área al flujo y se frena. Los subpasos duran como máximo 1/240 s. Después del impulso gravitatorio, se aplica frenado cuadrático dividiendo la velocidad por 1 + 0,43 ρ *A v* Δ*t* / *m*.

La pérdida de masa combina ablación proporcional a 9 ρ *A v*³ y mezcla de partículas finas proporcional a 0,55 *m*^(2/3) *F* √ρ. La masa incorporada al gas deja de contarse como proyectil. El depósito acumulado incluye tanto el frenado de la masa superviviente como la energía cinética del material incorporado. El cálculo evita restar energías casi iguales durante subpasos muy cortos. `gravityWork` registra el trabajo gravitatorio sobre la masa balística en cada impulso.

La intensidad local del destello se deriva de la tasa de depósito y decae con una constante de 0,42 s. El calentamiento de la roca depende del flujo incidente. Hasta 16 puntos entre los radios 1,2 y 0,95 conservan el rastro en el gas y se enfrían con constante de 3,2 s. Los índices de brillo son adimensionales. Este modelo ilustra la secuencia de entrada, ruptura y mezcla. No permite predecir temperaturas, profundidades de deposición o potencias reales.

## Prueba de CPU

```sh
mkdir -p build
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Inative tests/entry.cpp -o build/entry-test
build/entry-test
```

Se ensayaron 204 trayectorias en Linux con GCC y también con ASan y UBSan. Para cada planeta se aplicaron 51 factores de velocidad entre 0,8 y 1,3, en pasos de 0,01. Se verificaron el cruce de capas por el hemisferio frontal, el orden de los eventos, la desintegración, la dependencia con la velocidad, el enfriamiento del rastro y el reinicio. Con intervalos de 0,1 s se verificó además la ausencia de destellos prematuros hasta 2,1 s a velocidad nominal.

| Planeta a velocidad nominal | Cruce de 1,12 (s) | Máximo de emisión (s) | Radio del máximo | Cruce de 0,95 (s) |
| --- | --- | --- | --- | --- |
| Júpiter | 2,492 | 3,100 | 0,99670 | 3,675 |
| Saturno | 2,533 | 3,192 | 0,99649 | 3,792 |
| Urano | 2,492 | 3,100 | 0,99776 | 3,767 |
| Neptuno | 2,467 | 3,058 | 0,99697 | 3,708 |

El máximo error absoluto del balance entre energía cinética inicial más trabajo gravitatorio y energía cinética restante más depósito fue 8,11 × 10⁻¹⁶ unidades. Este control verifica la contabilidad de los impulsos discretos. La precisión numérica de ese balance no representa la exactitud astrofísica del modelo.
