# Agua y relieve a escala local

`native/landscape.hpp` integra las ecuaciones de aguas someras en la CPU sobre 96 × 96 volúmenes de control cuadrados de 2 m de lado. Cada experimento cubre 192 × 192 m. El índice de una celda es *96 j + i*. Su centro se encuentra en *x* = 2 *i* − 95 m y *z* = 2 *j* − 95 m. El eje +X apunta al este, −Z al norte e Y hacia arriba. El nivel de referencia del mar y del lago es 0 m.

La topografía y los fenómenos son experimentos sintéticos. Las escalas son locales, sin georreferenciación. No se deben usar para estimar peligros naturales, predecir inundaciones reales o diseñar obras hidráulicas.

## Interfaz

- `reset(1..4)` regenera el dominio y devuelve el reloj a cero.
- `wind(este, norte)` fija las componentes del viento en m/s. Cada una se limita a ±90 m/s. El viento predeterminado es 2 m/s al este y 4 m/s al sur. El ajuste se conserva al reiniciar.
- `advance(dt)` recibe segundos simulados, acumula el tiempo fraccionario y consume pasos de 0,020 s. Los estados dependen del tiempo simulado, independientemente de la frecuencia de presentación.
- `pack` y `packExtra` escriben cada uno 9216 elementos de cuatro componentes de precisión simple. Se transfieren unos 288 KiB entre ambos por actualización.

| Componente | Estado principal | Estado complementario |
| --- | --- | --- |
| 0 | Elevación del lecho en m | Fracción visual de espuma |
| 1 | Profundidad de agua en m | Humedad superficial de 0 a 1 |
| 2 | Velocidad media en X, m/s | Turbidez normalizada a concentración volumétrica 0,014 |
| 3 | Velocidad media en Z, m/s | Variación de la elevación desde el inicio, m |

La superficie libre es la suma de la elevación del lecho y la profundidad. En una celda seca se conserva el desnivel del terreno. La humedad residual decae después del retroceso del agua.

## Método numérico

El estado conservado es la profundidad *h* y el caudal por unidad de anchura *h* **u**, con velocidad media verticalmente integrada. En cada cara se reconstruye la columna de agua por encima del mayor de los dos fondos adyacentes. El flujo local de Lax–Friedrichs usa una velocidad de señal igual al máximo local de |uₙ| + √(g h), con *g* = 9,81 m/s². Cada cara aporta la misma cantidad de agua a una celda que la que retira de la otra. La presión hidrostática de referencia se cancela algebraicamente para mantener un lago quieto sobre lecho irregular. Las corrientes rodean los afloramientos rocosos cuando su altura supera la superficie libre.

El momento transversal, la espuma y el sedimento se transportan a favor del flujo. Se añade tensión del viento proporcional a su velocidad al cuadrado y se integra el rozamiento con el fondo de forma semiimplícita. La velocidad se limita a 16 m/s para proteger el paso explícito en celdas casi secas. Las películas de hasta 1 mm retienen el agua y depositan los sólidos en suspensión. Se usa suma compensada para acumular variaciones pequeñas de nivel y de sedimentos.

La capacidad de transporte sube con el cuadrado de la velocidad por encima de un umbral. El exceso de capacidad arranca material de la cubierta erosionable. El exceso de carga lo devuelve al fondo. El volumen se expresa como material compactado equivalente. La roca estructural permanece fija salvo por el desplazamiento tectónico prescrito. El cambio del lecho desplaza la superficie libre sin añadir masa de agua. La espuma responde al flujo a través de saltos de nivel, a la convergencia de velocidades y a la corriente supercrítica. Su disipación y su brillo son aproximaciones visuales.

## Condiciones de los experimentos

| Caso | Evolución física | Condiciones de contorno |
| --- | --- | --- |
| 1. Playa | Oleaje inicialmente en marcha, costa arenosa, acantilado al oeste y rocas que desvían la corriente. | Dos componentes de oleaje de períodos 8 y 5 s entran por el norte. Los otros lados reflejan la corriente. |
| 2. Río | El canal llega al borde en *z* = −18 m, unos 12 m sobre el lago. Se transportan agua, momento y sedimento hacia la poza. La pérdida de altura genera espuma en la recepción. | Aporte de caudal variable por el norte. Canal abierto a nivel de referencia en la salida sur. |
| 3. Tsunami local | Entre 0,6 y 2,2 s se eleva parte del lecho y se hunde otra región. La gravedad propaga el pulso hasta la playa. La inundación, el retroceso y el transporte de sedimentos dependen del flujo. | Nivel de referencia en el borde oceánico norte. Los otros lados son reflectantes. |
| 4. Deslizamiento | Una cubierta inestable sobre una ladera pierde resistencia entre 1,1 y 1,95 s. Cuando la pendiente local supera el umbral de fricción disminuido, el material móvil se transfiere cuesta abajo. Su entrada en el lago desplaza agua. | Cuenca cerrada, sin inyección de agua ni de sedimentos. |

El derrumbe usa una ley de flujo granular limitada por la pendiente que excede el umbral y por el material disponible. El umbral disminuye de 2 a 0,18 en tangente de pendiente. Se prescribe la pérdida de resistencia, sin resolver mecánica de fractura ni presiones intersticiales. En la cascada, la simulación calcula la descarga entre columnas a distinta altura. La forma tridimensional de la lámina en caída libre y las gotas pertenecen a la representación gráfica. El modelo de una columna por celda no resuelve chorros separados, cavitación ni olas que vuelquen sobre sí mismas.

## Verificación

Desde la raíz del repositorio, con GCC en Linux,

```sh
mkdir -p build
g++ -std=c++20 -O3 -Wall -Wextra -Werror -Inative tests/landscape.cpp -o build/landscape
build/landscape --stress
```

La prueba ordinaria pasó también con AddressSanitizer y UndefinedBehaviorSanitizer. Con el binario optimizado se midieron 1800 pasos por escena en un AMD EPYC 9V45 x86-64. Cada medición incluye una actualización de 20 ms simulados y el empaquetado de las dos matrices. Excluye el renderizado, la transferencia a Vulkan y las verificaciones de la prueba. Estas cifras no miden el rendimiento del teléfono.

| Escena | Mediana (µs) | Percentil 95 (µs) | Error de agua (m³) | Error de sólidos (m³) |
| --- | ---: | ---: | ---: | ---: |
| Playa | 175,5 | 230,7 | 0,0001311 | 0,0000106 |
| Cascada | 151,6 | 229,2 | 0,0000682 | 0,0000028 |
| Tsunami | 264,9 | 344,4 | 0,0001408 | 0,0000148 |
| Deslizamiento | 211,5 | 288,0 | 0,0002306 | 0,0002553 |

Los errores son los máximos absolutos muestreados cada 0,2 s durante 36 s, comparando el volumen presente con el volumen inicial más los intercambios netos en los bordes. El volumen de sólidos incluye la cubierta móvil y el material en suspensión. El control de reposo sin viento dio una velocidad residual máxima de 8,76 × 10⁻⁸ m/s. Cuatro segundos procesados juntos o en entregas de 1/120 s produjeron el mismo estado principal.

La roca en (−19, −11) permaneció seca y los alrededores alcanzaron una corriente lateral de 1,37 m/s. La descarga del vertedero a los 8 s fue 35,73 m³/s. El frente del tsunami superó 5 cm de profundidad hasta *z* = 53 m dentro de la franja central de la costa. El lecho descendió hasta 10,98 m y ascendió hasta 5,93 m en la ladera y la zona de depósito. El ensayo prolongado pasó con 160 segundos simulados adicionales por escenario y viento de 85 m/s en cada eje horizontal del mapa.

La reconstrucción hidrostática sigue el principio descrito por Audusse y colaboradores en [A Fast and Stable Well-Balanced Scheme with Hydrostatic Reconstruction for Shallow Water Flows](https://doi.org/10.1137/S1064827503431090).
