# Lunas en la región de los anillos

`native/shepherds.hpp` produce cinco órbitas circulares aproximadas en el plano del anillo del planeta. Cada cuerpo se identifica con `Provenance::Estimated`. Las coordenadas y velocidades son heliocéntricas en UA y UA/día. El planeta conserva la solución del catálogo base. Las masas pequeñas tienen incertidumbres grandes, especialmente la de Galatea.

| Satélite | Código JPL | Centro JPL | Radio orbital adoptado (km) | Radio medio (km) | GM (km³/s²) | Período ajustado (días) |
|---|---|---|---:|---:|---:|---:|
| Metis | 516 | 599 | 128000 | 21,5 | 0,00250 | 0,2947789043 |
| Pan | 618 | 699 | 133600 | 14,0 | 0,00028 | 0,5750507248 |
| Prometeo | 616 | 699 | 139400 | 43,1 | 0,01071 | 0,6129853578 |
| Cordelia | 706 | 799 | 49755 | 13 | sin valor adoptado | 0,3350361327 |
| Galatea | 806 | 899 | 62000 | 79 | 0,18990 | 0,4287442539 |

Los radios orbitales proceden de [JPL, elementos medios de satélites](https://ssd.jpl.nasa.gov/sats/elem/). Los radios físicos y GM se toman de [JPL, parámetros físicos de satélites](https://ssd.jpl.nasa.gov/sats/phys_par/). Para convertir GM en masa se usa G = 6,67430 × 10⁻²⁰ km³ kg⁻¹ s⁻². Para Cordelia se tomó el radio de 13 ± 2 km de la ficha de Horizons y, al faltar un GM fiable, se supuso una esfera de densidad 1000 kg/m³. Su masa resultante de 9,20 × 10¹⁵ kg es solo una hipótesis para la simulación.

## Fase, movimiento y precisión

Se consultó [NASA/JPL Horizons](https://ssd.jpl.nasa.gov/api/horizons.api) para cada par de códigos de la tabla. Se emplearon `COMMAND='<satélite>'`, `CENTER='500@<centro>'`, `EPHEM_TYPE='VECTORS'`, `VEC_TABLE='2'`, `CSV_FORMAT='YES'`, `OUT_UNITS='KM-S'`, `START_TIME='2026-01-01'`, `STOP_TIME='2027-01-01'` y `STEP_SIZE='1d'`. La salida geométrica emplea el marco eclíptico J2000 y la escala TDB.

Los 366 vectores diarios por cuerpo se convierten de (x, y, z) a (x, z, −y). El polo normalizado n coincide con el de `shaders/rings.glsl`. Con e = normalizar(n × Z) y b = n × e se obtiene la fase proyectada φ = atan2(r·b, r·e). La fase inicial estimada coincide con la proyección del primer vector. Para estimar la frecuencia sidérea se resta la fase lineal con el período de JPL, se desenvuelve el residuo angular y se ajusta su pendiente por mínimos cuadrados con el origen fijo. Así se evita confundir un período medio redondeado o referido al periastro con el giro del vector en un marco fijo.

El error mediano tridimensional frente a las mismas muestras diarias fue de 174 km para Metis, 16 km para Pan, 458 km para Prometeo, 104 km para Cordelia y 394 km para Galatea. Son residuos del ajuste dentro del intervalo de 2026. Fuera del intervalo se extrapola la velocidad angular constante y la fase puede divergir progresivamente. Se omiten la excentricidad, las inclinaciones relativas, la precesión y la retroacción sobre el planeta. La posición absoluta hereda la aproximación de usar el baricentro planetario del catálogo. Estas trayectorias permiten explorar interacciones visuales y carecen de precisión para navegación espacial.
