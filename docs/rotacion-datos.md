# Rotación de los cuerpos del atlas

[rotation.hpp](../native/rotation.hpp) recibe el índice de `Catalog::solar`. Los índices 14–18 corresponden a las [lunas pastoras](pastoras.md) añadidas por separado. La época de los ángulos es JD 2461041.5 TDB, el 1 de enero de 2026 a las 00 h TDB, a 9 496.5 días de J2000. El argumento de tiempo se mide en días desde esa época.

| Índice | Cuerpo | ID NAIF | Giro sidéreo (d) | Día solar medio (d) | Fase inicial (rad) |
| ---: | --- | ---: | ---: | ---: | ---: |
| 0 | Sol | 10 | 25.379995 | 27.275226 | 2.811815 |
| 1 | Mercurio | 199 | 58.646146 | 175.938438 | −0.801289 |
| 2 | Venus | 299 | −243.018484 | −116.750473 | 2.354684 |
| 3 | Tierra | 399 | 0.997270 | 1.000000 | 1.754000 |
| 4 | Marte | 499 | 1.025957 | 1.027491 | −0.957825 |
| 5 | Júpiter | 599 | 0.413538 | 0.413578 | −1.251560 |
| 6 | Saturno | 699 | 0.444009 | 0.444028 | −2.942817 |
| 7 | Urano | 799 | −0.718333 | −0.718317 | 1.458686 |
| 8 | Neptuno | 899 | 0.665262 | 0.665270 | −2.580130 |
| 9 | Luna | 301 | 27.321662 | 29.530589 | −1.961805 |
| 10 | Plutón | 999 | −6.387223 | −6.386773 | 0.067026 |
| 11 | Ceres | 2000001 | 0.378090 | 0.378176 | −2.913010 |
| 12 | Vesta | 2000004 | 0.222589 | 0.222626 | −1.318822 |
| 13 | 1P/Halley, precesión aproximada | — | −3.700000 | −3.700494 | 0.000000 |
| 14 | Metis | 516 | 0.294779 | 0.294799 | −2.271685 |
| 15 | Pan | 618 | 0.575039 | 0.575070 | 0.066969 |
| 16 | Prometeo | 616 | 0.612986 | 0.613021 | 2.344173 |
| 17 | Cordelia | 706 | −0.335033 | −0.335029 | 1.570431 |
| 18 | Galatea | 806 | 0.428745 | 0.428748 | 2.014125 |

El signo representa el sentido respecto del polo adoptado. La duración es el valor absoluto. En el Sol la columna solar indica el período sinódico visto desde la Tierra. Los valores redondeados de esta tabla permiten comprobar el código y no expresan la precisión observacional.

## De los datos IAU a la escena

Se utilizó el archivo de constantes planetarias [JPL/NAIF pck00011.tpc](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/pck/pck00011.tpc) con SHA-256 `3dff7b1dbeceaa01f25467767d3fa25816051c85d162d1edf04acb310ee28bb1`. Contiene los modelos de orientación de la IAU con los coeficientes activos y las versiones antiguas comentadas. La [documentación de TIPBOD](https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/C/cspice/tipbod_c.html) describe el sentido de la matriz. Los cálculos se hicieron fuera del dispositivo con SpiceyPy 8.4.0.

1. Para cada identificador salvo Tierra y Halley, evaluar `tipbod("J2000", id, 9496.5 * 86400)`. Las filas 0 y 2 de la matriz dan los vectores inerciales del meridiano cero ecuatorial y del polo, respectivamente. Así se incluyen en la fase de partida los términos periódicos del PCK.
2. Transformar ambos vectores ecuatoriales `(x,y,z)` al sistema eclíptico de [catalog.py](../tools/catalog.py) mediante `(x, z cos ε − y sin ε, −y cos ε − z sin ε)` para ε = 23.439291111°. El eje Y apunta al norte de la eclíptica y X al equinoccio de referencia.
3. Calcular el período como 360 dividido por el coeficiente lineal de `BODY<id>_PM`, expresado en grados por día. Si el polo queda en el hemisferio eclíptico sur, invertir simultáneamente polo y período. Esto conserva el giro físico de Plutón. El PCK ya asigna signo negativo a Venus, Urano y Cordelia.
4. Con el polo resultante P, construir `E = normalize(P × Z)` y `B = P × E`. Para el vector del meridiano M, la fase inicial es `atan2(M·B, M·E)`. La orientación a tiempo t avanza `2π t / período` con reducción modular en doble precisión. El polo y la velocidad se mantienen fijos durante la navegación.

El día solar medio se aproxima mediante `1 / (1 / giro − 1 / órbita)`. Se usan años orbitales heliocéntricos medios de [JPL Solar System Dynamics](https://ssd.jpl.nasa.gov/planets/phys_par.html) y los períodos aproximados de la base SBDB para [Ceres](https://ssd-api.jpl.nasa.gov/sbdb.api?sstr=1&phys-par=1), [Vesta](https://ssd-api.jpl.nasa.gov/sbdb.api?sstr=4&phys-par=1) y [Halley](https://ssd-api.jpl.nasa.gov/sbdb.api?sstr=1P&phys-par=1). En los satélites se toma el año de su planeta. La distancia al Sol, la excentricidad y la inclinación hacen que la duración entre tránsitos reales varíe. Para la iluminación instantánea debe emplearse la dirección geométrica del Sol.

## Particularidades y límites

- **Mercurio.** La resonancia 3:2 se aplica al día solar medio. Se completan tres giros durante dos órbitas. La posición sigue procediendo de la efeméride independiente del atlas.
- **Tierra.** Para mantener la coherencia con los mapas y el anclaje existentes se conservan 0.99727 días, la fase 1.754 rad, el polo `(0, 0.917482, −0.397777)` y un día solar de 24 horas. Esta convención omite UT1, el movimiento polar y las correcciones de orientación terrestres.
- **Sol y gigantes.** Son referencias cartográficas. El plasma solar y las atmósferas presentan rotación diferencial. En Neptuno se adoptó el valor vigente de este PCK, 541.1397757°/día. La tabla divulgativa de JPL recoge otro período de 0.67125 días.
- **Halley.** El núcleo tiene una rotación compleja. Se visualiza una componente de precesión de unos 3.7 días alrededor de la dirección de momento angular AR 6°, Dec −61° de Belton et al., según [Schleicher et al. (2015)](https://arxiv.org/abs/1506.05392). La fase cero es ilustrativa. Su órbita retrógrada tiene signo negativo. La tabla no predice qué cara del cometa se verá en otro retorno.
- **Pastoras.** Las tasas de giro del PCK son independientes de la aproximación orbital circular de la escena. Pueden acumular pequeñas diferencias con respecto al movimiento sincrónico perfecto.
- **Luna.** Se fija el polo de la época. La rotación media y la órbita no uniforme producen libración óptica. Esta tabla por sí sola no propaga la precesión del polo ni la libración física variable.

En la escena, las cinco pastoras orientan su meridiano hacia el planeta en la órbita circular de [shepherds.hpp](../native/shepherds.hpp). Sus fases tabuladas sirven de referencia y el bloqueo sustituye esas fases para evitar deriva.

## Comprobaciones

Se compiló un consumidor C++20 y se verificaron la norma de los polos, los límites angulares y la repetición tras un período con fechas positivas y negativas del catálogo. Para las 17 entradas calculadas con el PCK, el error máximo en norma euclídea al reconstruir el vector del meridiano inicial desde la tabla C++ fue de 1.3 × 10⁻¹² frente a CSPICE.

Con [DE440s](https://ssd.jpl.nasa.gov/ftp/eph/planets/bsp/de440s.bsp) se proyectó el vector geométrico Luna–Tierra sobre el marco lunar de esta tabla. Las siguientes coordenadas subterrestres son anteriores a cualquier corrección física adicional de la escena.

| Días desde la época | Longitud (°) | Latitud (°) |
| ---: | ---: | ---: |
| 0 | −1.2784 | −6.5551 |
| 7 | 6.9375 | 0.7450 |
| 14 | −0.3492 | 6.6348 |
| 21 | −5.3589 | 0.0791 |
| 28 | −0.5812 | −6.6743 |
| 56 | 1.1172 | −6.4894 |
