# Frontera de sistemas virtuales

`native/frontier.hpp` construye un sistema por dirección entera de 64 bits con signo. Hay 2⁶⁴ direcciones posibles. El programa genera la que se solicita y no necesita almacenar las anteriores. Al volver a la misma dirección y época se reproducen los mismos cuerpos y órbitas. La secuencia de números se obtiene con SplitMix64. Las funciones trigonométricas de plataformas diferentes pueden introducir variaciones de redondeo.

Todos los registros se marcan como `Provenance::Procedural`. Las coordenadas pertenecen a un espacio virtual separado. Los nombres A, B y C se reutilizan dentro de cada sistema. No identifican fuentes del catálogo científico.

## Coordenadas y jerarquía

`select(index)` elige la dirección. `origin()` devuelve el baricentro del sistema, situado entre 30 y 450 pc del origen virtual. `system(days)` devuelve posiciones absolutas en pc, velocidades en pc por día, radios en pc y masas en kg. El día cero es una época propia del modelo. Se calculan las órbitas en unidades astronómicas y doble precisión. La traslación en pársecs se aplica una vez al final.

Las primeras posiciones contienen una, dos o tres estrellas. El índice `firstPlanet()` señala el primer planeta templado. El nombre `host` identifica al padre orbital inmediato y `hostIndex` señala la estrella que aporta la iluminación principal, incluso para una luna.

Cada órbita elíptica se evalúa con la ecuación de Kepler *E* − *e* sen(*E*) = *M*. La velocidad se obtiene de la derivada analítica. La fase se reduce por el período antes de resolver la ecuación para limitar la pérdida de precisión en fechas lejanas. Se tiene en cuenta el desplazamiento reflejo del planeta por sus lunas y de la estrella por el conjunto planetario. En un triple, la tercera estrella y el baricentro de la pareja interior describen una órbita amplia. Las separaciones de las compañeras se eligen en función de la órbita planetaria más extensa.

## Propiedades físicas y límites

Se emplean relaciones aproximadas de secuencia principal. En unidades solares, *R* = *M*^0,8 y *L* = *M*⁴ para masas de 0,43 en adelante. A masas inferiores se usa *L* = 0,23 *M*^2,3. La temperatura efectiva se calcula como 5772 (*L* / *R*²)^(1/4) K y permite estimar el color estelar.

Además de mundos rocosos cálidos o fríos de tipo 14 y gigantes de tipos 6 a 9, cada estrella recibe deliberadamente un planeta rocoso de tipo 12 a una distancia cercana a √*L* UA. Se estima su temperatura de equilibrio con albedo 0,30, redistribución uniforme del calor y un incremento de 33 K por efecto invernadero. Los demás cuerpos usan albedos simplificados. El cálculo omite el clima tridimensional y la irradiación secundaria de estrellas lejanas. La selección favorece mundos templados para la exploración. No implica que sean habitables ni que su frecuencia sea representativa.

Las órbitas vecinas se separan usando el radio de Hill mutuo, calculado con el promedio de los semiejes mayores y la raíz cúbica de la razón entre la masa combinada de ambos cuerpos y el triple de la masa central. Para los planetas exteriores se exige un margen de nueve radios mutuos entre apoastro interior y periastro exterior. Las lunas de tipo 13 se colocan fuera del límite de Roche fluido y dentro de una fracción del radio de Hill del planeta en el periastro. Son condiciones iniciales conservadoras para órbitas analíticas. No se integran perturbaciones seculares, resonancias, migración ni evolución estelar. Las comprobaciones no prueban la estabilidad a largo plazo de un sistema real.

## Verificación

```sh
mkdir -p build
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Inative tests/frontier.cpp -o build/frontier-test
build/frontier-test
```

La prueba de CPU pasó con GCC en Linux, tanto con optimización como con ASan y UBSan. Se comprobaron 4096 direcciones consecutivas, de −2048 a 2047, en tres épocas. También se comprobó la repetición de direcciones en los dos extremos de los enteros de 64 bits, la posición a diez mil millones de días y la concordancia de velocidades con diferencias finitas en una submuestra.

| Medición | Resultado |
| --- | --- |
| Sistemas simples, binarios y triples | 2283, 1226 y 587 |
| Mayor número de cuerpos por sistema | 28 |
| Temperatura estimada de candidatos templados | 281,77–293,72 K |
| Separación radial mínima de cuerpos con el mismo padre | 9,449 radios de Hill mutuos |
| Menor distancia lunar en unidades del límite de Roche | 1,753 |
| Mayor distancia lunar en unidades del radio de Hill | 0,2444 como cota superior |
| Error máximo de posición del baricentro | 3,95 × 10⁻¹⁴ pc |
| Error máximo de velocidad del baricentro | 1,14 × 10⁻²⁴ pc/día |
