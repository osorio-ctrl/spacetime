# Transferencia y fusión en la versión 0.1.24

Este documento actualiza los modos 14 y 15 de [sistemas binarios y triples](binarias.md). Se conservan sus unidades, condiciones iniciales y ciclos de 30 segundos. Ambos experimentos son sintéticos. Las nuevas tasas, la duración de la fase final y el brillo del gas se eligieron para visualizar fenómenos que ocurren en escalas temporales muy distintas. El atlas observado permanece separado.

## Estrella donante y dos planetas

El modo 14 representa un caso de transferencia inestable. El código calcula el radio del lóbulo de Roche por la [aproximación de Eggleton](https://doi.org/10.1086/160960) y el exceso relativo de la donante respecto al lóbulo. El nuevo modelo supone que el gas deposita momento angular en la receptora y su entorno. La separación disminuye junto con la masa de la donante.

Con masa inicial de la donante 0,95 M☉, fracción restante `f` y radio del lóbulo `RL`, se aplican las siguientes leyes ilustrativas.

```text
exceso = (R / RL − 1) / 0,018
pérdida de masa = 0,104 √f / (1 + exp(−exceso))  M☉ por segundo simulado
radio donante ∝ f^0,47
escala de separación A(f) = 0,08 + 0,92 f^0,55
```

Tras cada paso de Verlet, la posición relativa se multiplica por `s = A(f nueva)/A(f anterior)` y la velocidad relativa por `1/√s`. Se recalculan ambas posiciones respecto al centro de masas y ambas velocidades respecto a la velocidad baricéntrica. La diferencia de momento angular orbital pasa al acumulador `spin` de la receptora. Este acumulador engloba el gas y el disco sin resolver. El término constante de A evita una singularidad de masas puntuales dentro de la envoltura. Cuando queda menos de una millonésima de la masa inicial, se suma el resto a la receptora. Los dos planetas conservan sus identificadores y continúan en órbita.

La aproximación permite disipar energía orbital. Omite hidrodinámica estelar, estructura interna, vientos y límites de rotación de la receptora. La corriente luminosa, las partículas trazadoras y el disco visualizan la transferencia sin sumar masa gravitatoria adicional. El brillo del disco disminuye tras la absorción del núcleo. El modo 18 conserva su ley de transferencia e ignición de nova.

## Fusión de agujeros negros

El modo 15 aplica la [ley cuadrupolar de Peters](https://doi.org/10.1103/PhysRev.136.B1224) durante el acercamiento inicial. El cambio de régimen se produce en `x = a c²/(GM) = 6`, a los 9,46043 s. El instante `eventTime` indica el comienzo de la fase final. El modelo de campo fuerte es una interpolación fenomenológica de 4,6 s que iguala la posición y la velocidad relativas al entrar y deja el remanente en reposo al salir.

Si `u` es el tiempo normalizado de esta fase, `k = 64η/5` y `η = M₁ M₂/M²`, se obtiene

```text
q = 2 − 4,6 k × 120 / 6⁴
x = 6 (1 − u)² (1 + q u)
ω = (120 / 6^1,5) (1 − u) (1 + 2,4 u)
progreso = u² (3 − 2u)
```

La fase usa la integral de ω. La masa del secundario desciende con el progreso, mientras el primario incorpora el complemento descontando la fracción radiada `0,048 (4η)²` de la masa total inicial. Los radios siguen las masas. Las velocidades de transporte se reparten respecto al baricentro para evitar un impulso neto. Durante el intercambio de masa, la derivada de la posición individual incluye además el movimiento del centro de masa de cada componente. No se resuelven la métrica dinámica, las formas de onda, el retroceso ni los espines relativistas.

El shader pasa de dos discos truncados a un flujo compartido alrededor del baricentro. La fusión de las siluetas se limita a una zona estrecha de contacto según la separación tridimensional. Una alineación lejana desde la cámara conserva dos siluetas. La emisión transitoria procede del plasma representado. El brillo no mide la energía radiada en ondas gravitacionales.

## Control de calidad

```sh
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Inative tests/binaries.cpp -o /tmp/binaries24
/tmp/binaries24
glslangValidator -V -Ishaders shaders/scene.frag -o /tmp/binaries24.spv
spirv-val /tmp/binaries24.spv
```

Con pasos externos de 0,01 s, el ensayo de CPU midió la absorción del núcleo estelar a los 18,3042 s. La receptora terminó con 3 M☉. Una donante inicial un 35 % menor permaneció separada durante los 23 s probados. La fusión compacta terminó a los 14,06043 s con 53,7329 M☉. Se comprobó el balance de masa y radiación, la continuidad de velocidad y radio en los dos empalmes y la independencia del paso externo en el modo 15. La compilación y la validación SPIR-V verifican el shader por separado de la inspección visual y las mediciones de rendimiento.
