# Sistemas binarios y triples

Los modos 14 a 18 son experimentos con condiciones iniciales sintéticas, separados del atlas observado. Sus órbitas, tiempos de transferencia, temperaturas y escalas de dibujo son estimaciones. Las cifras siguientes describen el modelo. Ninguna de estas escenas identifica un sistema catalogado.

## Unidades y geometría

`native/binaries.hpp` expone las masas en masas solares, las distancias en unidades locales U y las velocidades en U por segundo de simulación. El tiempo recorre ciclos de 30 segundos y conserva el exceso de un paso que cruza el final del ciclo. Los cuerpos se mueven en el plano XZ con momento orbital hacia +Y. En las parejas, el objeto 1 empieza sobre el eje +X respecto al objeto 0 y su velocidad tangencial relativa apunta hacia −Z. El índice coincide con el identificador durante toda la vida del cuerpo.

| Modo | Sistema y masas iniciales en M☉ | Longitud de 1 U | Separación y periodo iniciales |
| --- | --- | --- | --- |
| 14 | Estrella caliente de 2,05 y donante de 0,95 | 3,1 R☉ | 2,8 U en 5,4 s |
| 15 | Agujeros negros de 36 y 20 | 2,6 GM/c² para M = 56 M☉ | 4,231 U y periodo instantáneo de 1,91 s |
| 16 | Púlsar de 1,48 y estrella de 0,74 | 1 R☉ | 3,9 U en 8 s |
| 17 | Pareja roja y amarilla de 0,60 y 1,05 con tercera estrella azul de 3,10 | 0,4 ua | 0,83 U interiores y 4,28 U exteriores. Periodo exterior inicial de 17 s |
| 18 | Enana blanca de 1,12 y donante de 0,62 | 1 R☉ | 2,35 U en 5 s |

Las órbitas estelares se inicializan en coordenadas de Jacobi. Al añadir cada objeto se trasladan los anteriores sin cambiar sus posiciones relativas y se corrigen las velocidades para que el centro de masas quede en reposo. La constante gravitatoria en unidades locales se obtiene de G' = 4π² a³/(M P²) para la órbita de referencia de la tabla. Para convertir segundos de simulación a segundos físicos del movimiento orbital hay que multiplicar por √(G' U³/(G M☉)), con U en metros. El modo 15 tiene su propio reloj relativista.

Los modos 14, 16, 17 y 18 evalúan todas las fuerzas gravitatorias por parejas y las integran por Velocity Verlet con un paso máximo de 1/240 s. La pareja 14 tiene dos planetas exteriores a 7,8 y 10,9 U. En el modo 17 se sitúan a 10,95 y 12 U respecto al centro de masas del conjunto al incorporarlos. La estabilidad observada durante 30 segundos deja sin determinar la evolución a largo plazo. Las órbitas no se fuerzan a permanecer circulares.

Para hacer visibles los cuerpos pequeños se aumentan los radios de representación, especialmente los planetas, la enana blanca, el púlsar y los componentes de la triple. Las estrellas del modo 17 utilizan una estimación de radio térmico R/R☉ = (M/M☉)^0,8. Los planetas suman la irradiación de cada estrella mediante T⁴ = (1 − A) Σ Tᵢ⁴ (Rᵢ/dᵢ)² / 4, con albedo de Bond A = 0,3 y redistribución uniforme. El púlsar es una masa puntual con temperatura superficial ilustrativa de 650 000 K. La rotación aparente del haz y la radiación son recursos de visualización. El modelo omite magnetohidrodinámica, frenado magnético y estructura interna.

## Transferencia de masa y nova

Para la donante 1, con q = M₁/M₀ y separación d, el radio equivalente del lóbulo de Roche sigue la aproximación de Eggleton.

```text
x = q^(1/3)
R_L = 0,49 d x² / (0,6 x² + ln(1 + x))
Ṁ = Ṁ₀ exp(clamp((R₁/R_L − 1)/0,018, −48, 3))
```

La tasa se inspira en la dependencia exponencial del desbordamiento con la altura de escala. Se eligieron una altura efectiva de 1,8 % del radio del lóbulo y tasas base de 3 × 10⁻⁴ y 1,54 × 10⁻⁶ M☉ por segundo de simulación para los modos 14 y 18, respectivamente. Esto comprime la evolución de la envoltura respecto al periodo orbital. El gas se transfiere en el paso de integración. La corriente luminosa representa ese proceso sin participar dos veces en la gravedad.

En cada transferencia se conserva el centro de masas de la pareja, su velocidad y el momento angular orbital. Para masas nuevas M' se calcula s = M₀ M₁/(M'₀ M'₁), multiplicando la separación relativa por s² y la velocidad relativa por 1/s. Este cierre supone una órbita casi circular y permite intercambio de energía con el gas. En el modo 14 se usan leyes de potencia indicativas para la evolución térmica y radial de los dos astros.

En el modo 18 se acumula una envoltura de masa m en la enana blanca. La presión basal se calcula en SI mediante P = G M m/(4πR⁴). El radio físico procede de la relación de masa y radio de Nauenberg, R = 0,0112 R☉ √(1/u − u), donde u = (M/(1,44 M☉))^(2/3). El umbral ilustrativo de 1,4 × 10¹⁸ Pa dispara una sola ignición por ciclo. Se supone una fracción inicial de hidrógeno del 70 %, quema del 8 % de ese hidrógeno con eficiencia 0,007 y eyección isotrópica del 72 % de la envoltura. El indicador `energy` es la energía liberada tras descontar el coste gravitatorio de expulsión, dividida por 6 × 10³⁸ J. Se conserva la estrella. El umbral simplifica la dependencia real con composición, transporte radiativo, degeneración y temperatura. La temperatura posterior es una curva de enfriamiento ilustrativa.

## Inspiral y fusión

El modo 15 integra analíticamente la fórmula de Peters para órbitas circulares. Con masa total inicial M, η = M₀ M₁/M², x = a c²/(G M), τ = t físico c³/(G M) y k = 64η/5 se obtiene

```text
dx/dτ = −k/x³
x⁴ = x₀⁴ − 4kτ
φ = 2(x₀^(5/2) − x^(5/2))/(5k)
```

Se adopta x₀ = 11 y cada segundo de simulación avanza 120 unidades de τ. La velocidad combina las componentes radial y tangencial derivadas de estas expresiones. El contacto se establece cuando x = 2, la suma de radios de Schwarzschild de ambas masas. La aproximación cuadrupolar pierde precisión en el campo fuerte y extrapolarla hasta ese contacto es una elección visual. Se omiten espines, excentricidad, retroceso y evolución de la métrica en relatividad numérica.

El remanente conserva el identificador 0 y queda en reposo en el baricentro. La fracción de masa radiada 0,048 (4η)² es una estimación ilustrativa. `energy` expresa la pérdida equivalente en unidades de 2,2 M☉ c². Sus valores sirven para modular efectos dentro de ese modo y no permiten comparar directamente el brillo de una nova con el de una fusión.

## Pruebas reproducibles

```bash
mkdir -p build/tests
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Inative tests/binaries.cpp -o build/tests/binaries
build/tests/binaries
```

El ensayo recorre 29,99 s en pasos externos de 0,01 s y prueba además el reinicio, la pausa, el baricentro, los momentos lineal y angular cuando corresponden, los radios orbitales planetarios y la ley de Peters. Los resultados medidos en el anfitrión Linux fueron los siguientes.

| Modo | Resultado |
| --- | --- |
| 14 | La donante transfirió 0,0212985 M☉ |
| 15 | Contacto a 10,3678 s y masa final 53,7329 M☉ |
| 16 | Máximo error relativo de energía orbital de 2,12 × 10⁻¹¹ |
| 17 | Máximo error relativo de energía orbital de 2,24 × 10⁻⁶ y distancia máxima de 12,0362 U |
| 18 | Ignición a 9,96833 s. Al aumentar el radio de la donante un 1 % se adelantó a 5,69167 s. Al reducirlo un 25 % no hubo ignición en 12 s |

Estos ensayos cubren la dinámica de CPU. Las imágenes, el rendimiento y la respuesta de la aplicación requieren pruebas independientes.

## Referencias

- [Eggleton, 1983, *Approximations to the radii of Roche lobes*](https://doi.org/10.1086/160960).
- [Ritter, 1988, *Turning on and off mass transfer in cataclysmic binaries*](https://ui.adsabs.harvard.edu/abs/1988A%26A...202...93R/abstract).
- [Nauenberg, 1972, relación masa-radio de enanas blancas frías](https://ui.adsabs.harvard.edu/abs/1972ApJ...175..417N/abstract).
- [Townsley y Bildsten, 2004, equilibrio térmico e ignición en enanas blancas acretoras](https://ui.adsabs.harvard.edu/abs/2004ApJ...600..390T/abstract).
- [Peters, 1964, *Gravitational Radiation and the Motion of Two Point Masses*](https://doi.org/10.1103/PhysRev.136.B1224).
- [LIGO y Virgo, 2016, GW150914 como referencia del orden de magnitud de masa radiada](https://doi.org/10.1103/PhysRevLett.116.061102).
- [Holman y Wiegert, 1999, límites de estabilidad de planetas en sistemas binarios](https://doi.org/10.1086/300695).
