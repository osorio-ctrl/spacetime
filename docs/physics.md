# Dinámica de los experimentos

`native/physics.cpp` mantiene los experimentos en memoria independiente del catálogo. Los números de escena corresponden a `Frame::state[0]`. Las magnitudes de cada experimento son adimensionales, con *G* = 1. La unidad de longitud en la escena 0 es el radio visual de la sombra del agujero negro. El tiempo que aparece aquí es el de simulación. La formación planetaria se reinicia a los 32 segundos simulados. Los otros cinco experimentos se reinician a los 18 segundos.

| Escena | Condiciones iniciales y evolución |
| --- | --- |
| 0 | Encuentro parabólico de una estrella de masa 0,18 y radio 0,85 con un objeto compacto de masa 32. Se calcula el momento angular específico para alcanzar un periastro de 1,9 desde la posición (6, 0, −6). |
| 3 | Disco de 8 núcleos y 22 semillas menores en torno a una estrella de masa 16 y radio 0,60. Las órbitas son progradas y las colisiones producen acreción. |
| 4 | Dos estrellas de masa 7 se aproximan con parámetro de impacto distinto de cero. En el contacto se genera un remanente compacto y 30 fragmentos. |
| 5 | Nube de 31 grumos fríos con rotación y velocidad radial inicial hacia una protoestrella de masa 2,4. |
| 6 | Impacto de dos planetas de masa 1, con un remanente y 30 fragmentos. |
| 7 | Dos núcleos de masa 6, cada uno rodeado de 15 objetos estelares. Las mareas intercambian o expulsan cuerpos. Modelo de pequeña escala de un encuentro entre sistemas gravitatorios. |

## Integración

Cada cuerpo se representa en doble precisión. Se usa el potencial de Plummer con longitud de suavizado ε = 0,15. Para un desplazamiento **d** hacia un cuerpo de masa *m*, la contribución a la aceleración es *m* **d** / (|**d**|² + ε²)³ᐟ².

El integrador Velocity Verlet aplica dos medios impulsos, antes y después del desplazamiento. El paso máximo es 1/120 s. Se reduce al 5,5 % del menor tiempo característico de caída libre o cruce local si este valor es menor. Con hasta 24 cuerpos se calculan los pares directamente. Para conjuntos mayores se usa un octree Barnes–Hut con ángulo de apertura 0,45, monopolos y hojas de hasta cuatro cuerpos salvo en celdas muy pequeñas o degeneradas. Se resta la aceleración residual del centro de masa de todo el conjunto. El paso variable y la aproximación por monopolos introducen errores de energía y momento angular.

Los contactos se comprueban por solapamiento después de cada paso en el conjunto local, de hasta 32 cuerpos. Una fusión suma las masas, lleva el remanente al centro de masa con la velocidad correspondiente y acumula el momento angular relativo como espín sin resolver. La energía cinética de movimiento relativo se disipa. En 4 y 6 los fragmentos salen en pares opuestos con velocidades distribuidas alrededor de la velocidad de escape. La fracción expulsada y la energía de lanzamiento se prescriben. El resultado es ilustrativo. No se resuelven reacciones nucleares, ecuaciones de estado ni transporte radiativo.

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
| Seis experimentos, pasos externos de 1/60 s hasta reinicio | Error absoluto de masa menor de 1,1 × 10⁻¹⁴ y de momento lineal menor de 4,5 × 10⁻¹⁴. El mayor cambio absoluto de momento angular fue 0,002802 en la escena 5. |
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
