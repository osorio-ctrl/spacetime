# Dinámica de los experimentos

`native/physics.cpp` mantiene los experimentos en memoria independiente del catálogo. Los números de escena corresponden a `Frame::state[0]`. Las magnitudes de cada experimento son adimensionales, con *G* = 1. La unidad de longitud en la escena 0 es el radio visual de la sombra del agujero negro. El tiempo que aparece aquí es el de simulación. El disco de formación planetaria se reinicia a los 32 segundos simulados. El reloj de la órbita excéntrica completa ciclos de 30 segundos y conserva la trayectoria. Los impactos 6, 8, 11 y 12 admiten integración continua hasta el reinicio manual. El experimento de agregación dura 23 segundos. Los demás experimentos se reinician a los 18 segundos.

| Escena | Condiciones iniciales y evolución |
| --- | --- |
| 0 | Encuentro parabólico de una estrella de masa 0,18 y radio 0,85 con un objeto compacto de masa 32. Se calcula el momento angular específico para alcanzar un periastro de 1,9 desde la posición (6, 0, −6). |
| 3 | Disco de 8 núcleos y 22 semillas menores en torno a una estrella de masa 16 y radio 0,60. Las órbitas son progradas y las colisiones producen acreción. |
| 4 | Dos estrellas de masa 7 se aproximan con parámetro de impacto distinto de cero. En el contacto se genera un remanente compacto y 30 fragmentos. |
| 5 | Nube de 31 grumos fríos con rotación y velocidad radial inicial hacia una protoestrella de masa 2,4. |
| 6 | Choque oblicuo entre un planeta de masa 1 y otro de masa 0,23, en presencia de una estrella de masa 36. El contacto genera 18 fragmentos y un remanente. |
| 7 | Dos núcleos de masa 6, cada uno rodeado de 15 objetos estelares. Las mareas intercambian o expulsan cuerpos. Modelo de pequeña escala de un encuentro entre sistemas gravitatorios. |
| 8 | Un asteroide de masa 0,012 incide sobre el planeta de masa 1. Se mide el cambio de órbita alrededor de la estrella. |
| 9 | Una estrella aislada de masa 14 expulsa 2 unidades de masa en 30 fragmentos tras 3 segundos simulados. |
| 10 | Planeta de radio 0,65 en órbita excéntrica con distancias extremas de 2 y 13 unidades a una estrella de radio 0,8. |
| 11 | Lluvia de nueve meteoros sobre el mismo planeta. Las colisiones son inelásticas y locales. |
| 12 | El mismo proyectil que en 8 impacta en un planeta de masa 1,65 y radio 1,07 con mayor resistencia del material. |
| 13 | [Agregación de cuatro enjambres de asteroides y relajación de la forma](aggregate.md). |

## Integración

Cada cuerpo se representa en doble precisión. Se usa el potencial de Plummer con longitud de suavizado ε = 0,15. Para un desplazamiento **d** hacia un cuerpo de masa *m*, la contribución a la aceleración es *m* **d** / (|**d**|² + ε²)³ᐟ².

El integrador Velocity Verlet aplica dos medios impulsos, antes y después del desplazamiento. El paso máximo es 1/120 s. Se reduce al 5,5 % del menor tiempo característico de caída libre o cruce local si este valor es menor. Con hasta 24 cuerpos se calculan los pares directamente. Para conjuntos mayores se usa un octree Barnes–Hut con ángulo de apertura 0,45, monopolos y hojas de hasta cuatro cuerpos salvo en celdas muy pequeñas o degeneradas. Se resta la aceleración residual del centro de masa de todo el conjunto. El paso variable y la aproximación por monopolos introducen errores de energía y momento angular.

Los contactos se comprueban por solapamiento después de cada paso en el conjunto local, de hasta 32 cuerpos. Una fusión suma las masas, lleva el remanente al centro de masa con la velocidad correspondiente y acumula el momento angular relativo como espín sin resolver. La energía cinética de movimiento relativo se disipa. En 4 y 9 los fragmentos salen en pares opuestos con velocidades distribuidas alrededor de la velocidad de escape. La fracción expulsada y la energía de lanzamiento se prescriben. El resultado es ilustrativo. No se resuelven reacciones nucleares, ecuaciones de estado ni transporte radiativo.

## Impactos, satélites candidatos y cambio de órbita

Los experimentos 6 y 8 empiezan a una distancia de √656 de la estrella. La velocidad inicial del planeta es tangencial, de módulo √(37/√656). El multiplicador de velocidad, entre 0,8 y 1,35, escala la velocidad relativa del proyectil antes de integrar. Se corrige el movimiento global para dejar el centro de masa en reposo. Las pruebas de repetición conservan el factor al comenzar el ciclo siguiente. La interfaz de la aplicación usa de 0,8 a 1,3 según la posición del toque. En el primer contacto, `eventNormal` apunta del blanco al proyectil y `eventEnergy` registra la energía cinética relativa *K* = μ |Δ**v**|² / 2 con μ = *m₁m₂* / (*m₁* + *m₂*).

Se parametriza la masa expulsada como el menor valor entre 0,08 *M* y 0,135 *K R* / *M*, donde *M* y *R* representan la masa y el radio de la fusión antes de expulsar material. La masa se reparte entre 18 grumos. Se modela el choque sin resolver las capas internas del planeta. Las velocidades de salida contienen componentes tangenciales y radiales, con poblaciones alrededor de la velocidad circular, por debajo de ella y por encima de la de escape. El remanente retrocede y recibe el espín necesario para conservar el centro de masa, el momento lineal y el momento angular del conjunto. La gravedad sigue actuando sobre los grumos y estos pueden volver a chocar.

El coste estimado de lanzamiento, `eventCost`, suma la energía cinética relativa de los fragmentos y el retroceso del remanente en el marco baricéntrico, el trabajo de elevar cada fragmento desde la superficie del remanente en un potencial puntual y la rotación del remanente como esfera uniforme con *I* = 2 *m r*² / 5. La prueba exige que ese coste sea menor que *K*. Por separado, comprueba que la energía mecánica del sistema de partículas más la rotación del remanente disminuya al chocar. No se sigue la energía interna, la vaporización ni la energía de ligadura de cada sólido.

El semieje mayor osculante con respecto a la estrella se estima como *a* = 1 / (2 / *d* − |**v**|² / (*M*ₛ + *m*)), usando distancia y velocidad relativas y la masa actual del planeta. Su valor inicial es 25,6125. Un fragmento cuenta como candidato a luna si en los últimos cinco segundos conserva energía orbital específica negativa respecto del remanente, con suavizado, y se mantiene dentro del radio de Hill instantáneo *d* (*m* / (3 *M*ₛ))¹ᐟ³. Este filtro no garantiza estabilidad secular. La selección excluye los trazadores visuales de la GPU.

| Escena | Factor | Contacto (s) | *K* | Coste | *a* tras choque | *a* al final | Candidatos |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 6 | 0,80 | 3,575 | 0,24124 | 0,10165 | 19,8996 | 19,7785 | 6 |
| 6 | 1,00 | 2,942 | 0,32248 | 0,14168 | 19,3647 | 19,2136 | 6 |
| 6 | 1,35 | 2,233 | 0,50734 | 0,23399 | 18,6878 | 18,4260 | 5 |
| 8 | 0,80 | 3,308 | 0,02584 | 0,00314 | 24,9660 | 24,9462 | 6 |
| 8 | 1,00 | 2,683 | 0,03624 | 0,00438 | 24,8572 | 24,8318 | 6 |
| 8 | 1,35 | 2,008 | 0,05984 | 0,00716 | 24,6812 | 24,6386 | 6 |

Las seis pruebas usan intervalos de 1/120 s. En cada caso seis fragmentos terminaron fuera del radio de Hill con energía positiva respecto al planeta y el remanente recuperó masa por acreción. La tabla usa la configuración de ensayo de 18 segundos. El [ensayo de 120 s](impactos.md) usa la integración continua de la aplicación.

La función `Sandbox::candidateMoon(index)` aplica el criterio instantáneo por índice de cuerpo. La prueba sigue los identificadores de cada fragmento para verificar la duración de la captura. Un segundo barrido ensaya 56 factores por escena, desde 0,80 hasta 1,35 en incrementos de 0,01, con intervalos variables de 10 a 49 ms. En las 112 ejecuciones de 6 y 8 hubo fragmentos ligados al superar los 17,8 s. La escena 12 superó el mismo barrido en otras 56 ejecuciones, con coste máximo de 0,02947 veces la energía cinética relativa. El máximo cociente entre el coste estimado y la energía cinética de impacto fue 0,46161 en la escena 6 y 0,12163 en la escena 8.

## Meteoros, resistencia y calor

En la escena 11 se calculan las condiciones iniciales mediante integración hacia atrás desde nueve puntos de encuentro propuestos en el campo del planeta y la estrella. Al aumentar el factor de velocidad se recalculan las trayectorias de salida para acortar el vuelo nominal y cambiar la rapidez de entrada. A partir del inicio se integran todas las masas. Un impacto solo ocurre si hay contacto. Al desviar las velocidades en la prueba de control desaparecen los primeros eventos. Cada meteoro aporta masa, momento y espín al planeta. Los nueve cuerpos no generan nuevos fragmentos masivos. La CPU registra el impacto actual y conserva la posición angular, hora, energía, intensidad y radio de cráter de los ocho anteriores.

Las escenas 6, 8 y 11 adoptan resistencia específica *Y* = 0,08, capacidad térmica relativa *C* = 1 y tiempo de enfriamiento *τ* = 11. En 12 estos parámetros son 0,40, 1,8 y 16. La masa expulsada también se reduce multiplicando el rendimiento por 0,08 / *Y*. A igual proyectil, el resultado refleja diferencias de gravedad, tamaño y material.

Para cada impacto primario se estima la energía disponible al restar de *K* el coste de eyección o el aumento de energía de giro si el proyectil queda adherido. Se multiplica por 0,45 + 0,55 cos² θ, donde θ es el ángulo de incidencia respecto a la normal. La respuesta térmica adimensional *D* se obtiene dividiendo esta energía por *C* (0,6 *M*² / *R* + *Y M*), con la masa y el radio del blanco antes del impacto. La suma acumulada *H* de esas contribuciones se enfría de forma exponencial con tiempo característico *τ*.

- La intensidad de destello local es 1 − exp(−2,2 *D*^(0,23)).
- El radio relativo del cráter es el menor de 0,70 y 0,58 *D*^(0,27).
- La emisión global es 1 − exp(−12 max(0, *H* − 0,095)). Por debajo del umbral no se aplica brillo térmico a todo el planeta.

Estas relaciones visuales son aproximaciones adimensionales. No predicen temperaturas en kelvin ni profundidades de excavación. La reacreción de grumos secundarios contribuye a la masa y el espín, sin sobrescribir el registro del impacto primario.

| Escena, velocidad nominal | Impacto (s) | Intensidad local | Emisión global inicial | Radio relativo de cráter |
| --- | --- | --- | --- | --- |
| 6 | 2,942 | 0,783 | 0,729 | 0,378 |
| 8 | 2,683 | 0,643 | 0 | 0,238 |
| 11 | 9 impactos entre 1,000 y 13,558 | 0,273–0,349 | 0 | 0,060–0,085 |
| 12 | 2,592 | 0,519 | 0 | 0,159 |

Las pruebas usan pasos de 1/120 s y factores 0,8, 1 y 1,35. En las tres lluvias se registraron nueve impactos en orden, con conservación de masa, momento lineal y momento angular dentro de 10⁻⁹ unidades. No hubo emisión global en 8, 11 ni 12. En 6 disminuyó tras el choque y se extinguió en menos de 19 segundos simulados.

## Supernova y órbita excéntrica

En la escena 9 el inicio de la explosión es prescrito. La energía cinética inicial expulsada es 16,36515 y se almacena en `eventEnergy`. La dirección +Z en `eventNormal` sirve como referencia gráfica para este evento esférico. El remanente compacto de masa 12 y los fragmentos se integran gravitacionalmente tras la eyección.

En la escena 10 se deduce la velocidad tangencial en el apoastro igualando las energías en ambos extremos de la órbita en el potencial suavizado. El periastro medido fue 2,000045 a los 15 s y la distancia a los 30 s volvió a 13. La separación mínima supera la suma de los radios, 1,45. Al completar cada ciclo se conserva la precesión del potencial suavizado para evitar saltos de posición.

## Formación planetaria

La escena 3 parte de ocho bandas de alimentación. El núcleo de cada banda contiene el 64 % de la masa local. El resto se distribuye entre dos o tres semillas con radios orbitales vecinos e inclinaciones pequeñas. La diferencia de velocidad angular entre órbitas determina el desfase inicial que favorece los encuentros. Tras la inicialización, todas las posiciones y fusiones dependen de la gravedad y los contactos. Los núcleos mantienen los identificadores 1 a 8.

Las masas y volúmenes iniciales se eligieron para mostrar cuatro cuerpos rocosos interiores y cuatro gigantes exteriores. Son condiciones sintéticas destinadas a ilustrar la acreción. No permiten predecir cuántos planetas producirá un disco de gas real. Los radios de contacto son deliberadamente grandes respecto al tamaño de las órbitas para hacer visible el crecimiento durante el ciclo. Los radios de representación y el polvo visual se calculan por separado.

En el último paso antes del reinicio, con pasos externos de 1/60 s, las distancias de los cuatro planetas interiores a la estrella fueron 1,70, 2,39, 3,10 y 3,93 unidades. Sus radios de contacto oscilaron entre 0,145 y 0,198. Los cuatro exteriores terminaron a 4,80, 5,81, 6,86 y 7,70 unidades, con radios entre 0,294 y 0,410. La estabilidad comprobada se limita a los 32 segundos simulados.

## Disrupción de marea

El indicador de pérdida de cohesión *D* evoluciona por la diferencia entre el autovalor radial del gradiente gravitatorio y la autogravedad de la estrella. Si *r* es la separación entre centros, *M* la masa del agujero y *m*, *R* la masa y radio estelares,

```text
λ = M (2r² − ε²) / (r² + ε²)^(5/2)
dD/dt = (1 − D) sqrt(max(0, λ − m/R³))
```

La CPU conserva el cuerpo estelar como estimación del centro de masa de todo el material. El renderizador atenúa el núcleo visible y los trazadores GPU pierden cohesión al crecer *D*. Los trazadores no devuelven fuerza a la CPU. *D* parametriza la pérdida de cohesión y no mide una fracción de masa observada. El encuentro usa dinámica newtoniana suavizada, sin geodésicas relativistas. La lente y el disco luminoso son aproximaciones visuales independientes.

## Reproducción de las pruebas

Desde la raíz del repositorio, en Linux con GCC 14.2 y C++20,

```sh
mkdir -p build
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Inative native/physics.cpp tests/physics.cpp -o build/spacetime-physics
build/spacetime-physics
```

Se ejecutó también con `-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined`. Ambas ejecuciones finalizaron sin errores. Los resultados corresponden al módulo nativo compilado para Linux. No miden los fotogramas por segundo de la APK.

| Prueba | Resultado medido |
| --- | --- |
| 100 órbitas circulares con ε = 0,014 y factor adaptativo 0,012 | 52 358 pasos. Errores relativos máximos de energía 5,18 × 10⁻⁹ y de radio 7,20 × 10⁻⁵. |
| Barnes–Hut frente a suma directa con 1024 cuerpos | Norma L2 relativa del error de aceleración de 0,004252. |
| Disrupción de marea | Periastro medido 1,900084 a los 2,616667 s. A los 5 s, *D* = 0,983784. Al invertir la velocidad inicial de la estrella, *D* permanece en cero durante esos 5 s. |
| Formación planetaria con intervalos de entrada de 1/30, 1/60, 1/90 y 1/120 s | En las cuatro ejecuciones se produjeron 22 fusiones entre los 2,67 y los 23,07 s. Los ocho núcleos crecieron y mantuvieron su órbita prograda hasta el reinicio. |
| Diez experimentos con reinicio, pasos externos de 1/60 s | Error absoluto de masa menor de 5,7 × 10⁻¹⁴ y de momento lineal menor de 4,5 × 10⁻¹⁴. El mayor cambio absoluto de momento angular fue 0,002802 en la escena 5. |
| Casos degenerados | Se comprobaron el conjunto vacío, un cuerpo aislado y 128 masas coincidentes. |

Los resultados de energía orbital excluyen choques y explosiones. La prueba de Barnes–Hut evalúa el campo gravitatorio. Las 1024 masas de esa prueba no corresponden a los trazadores del sistema de partículas de la GPU.

## Referencias

- Barnes y Hut (1986), [A hierarchical O(N log N) force-calculation algorithm](https://doi.org/10.1038/324446a0).
- Swope et al. (1982), [A computer simulation method for the calculation of equilibrium constants for the formation of physical clusters of molecules](https://doi.org/10.1063/1.442716).
- Rees (1988), [Tidal disruption of stars by black holes of 10⁶–10⁸ solar masses in nearby galaxies](https://doi.org/10.1038/333523a0). La ley de pérdida de cohesión de esta aplicación es una aproximación propia.

## Pruebas de navegación con el catálogo empaquetado

```sh
mkdir -p build
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Inative tests/camera.cpp native/world.cpp native/catalog.cpp native/physics.cpp -lz -o build/spacetime-camera
build/spacetime-camera
```

El programa lee `app/src/main/assets/catalog.bin`, envía gestos a `World` y examina los vectores que se transfieren al renderizador. El paso sintético de 1/60 s y el encuadre de 1080 × 2340 permiten repetir la prueba. Estas cifras no son una medición del rendimiento de pantalla.

| Comprobación | Resultado |
| --- | --- |
| 10 000 rotaciones de cámara libre | Error máximo de la base ortonormal tras convertirla a precisión simple de 9,38 × 10⁻⁸. |
| Selección por rayo, anclaje y seguimiento de la Tierra durante 401,71 días simulados | Variación máxima de posición relativa de 1,12 × 10⁻¹⁶ UA. |
| Aproximación al suelo terrestre | La cámara se detuvo a 1,0001 radios del centro. |
| Ida y vuelta del Sol a distancias cosmológicas | Dos conversiones entre UA y pársecs, distancia máxima de 2,106 × 10⁹ pc. Factor máximo de cambio entre pasos consecutivos de 1,22141. |
| Anclaje a Sagitario A* | Distancia de 24,0000006 radios para un objetivo de 24. |

También se comprobaron la pausa, el giro local, la traslación, la cuadrícula, el seguimiento lunar y la continuidad de la posición al liberar la cámara. Se ejecutaron ambas suites con GCC y sanitizadores de memoria y comportamiento indefinido. Antes del ajuste del disco a 32 segundos se repitieron con el NDK r27c para API 29 x86-64 y enlace estático sobre el kernel de Linux. Las pruebas ejercitan la lógica nativa, sin pasar por el reconocedor táctil de Android ni por Vulkan.
