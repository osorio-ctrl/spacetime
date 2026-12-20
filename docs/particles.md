# Gas y trazadores en Vulkan

## Separación de datos

El catálogo observado reside en el búfer de lectura 5. Las instancias de ese búfer conservan las posiciones de entrada. La magnitud aparente de las estrellas se aproxima comprimiendo el flujo proporcional a $L/d^2$. Las luminosidades y anchos dibujados para muestras espectroscópicas extragalácticas son ilustrativos. Los umbrales de visibilidad dependen de la distancia y el encuadre.

El búfer 1 contiene únicamente material simulado o ilustrativo. Cada registro ocupa 32 bytes, distribuidos en dos `vec4`. Almacena posición, temperatura relativa, velocidad y estado de vida en el experimento de marea. Los demás experimentos reutilizan esos campos para los trazadores. La semilla de cada muestra depende de su identificador. El reinicio es reproducible dentro de una implementación.

| Entorno | Comportamiento de las partículas |
|---|---|
| Disrupción | Los índices pares son gas advectado. Los impares son granos visuales en órbitas circulares con una ondulación vertical. |
| Sistema Solar | Polvo procedural en unidades astronómicas. Las fases avanzan según la ley de Kepler. Se atenúa el brillo en torno a 2,50, 2,82 y 2,96 UA para ilustrar huecos de Kirkwood. |
| Vía Láctea | Distribución ilustrativa de cuatro brazos logarítmicos en el plano galáctico, orientada según el polo y el centro galácticos. |
| Disco, colapso y encuentro | Trazadores de prueba bajo los potenciales dominantes. El encuentro incluye dos poblaciones en sentidos opuestos. |
| Impactos planetarios | La normal y la energía del contacto definen el cono de salida, la velocidad y el brillo de escombros incandescentes, chispas y polvo. |
| Choque estelar y supernova | Los granos coronales siguen la fotosfera antes del evento. Después trazan las capas de choque en expansión. |

## Eyección y caída de material

En los modos 6 y 8, `ejecta.glsl` convierte la edad del impacto y el retardo de emisión por grano en un índice de paso, a razón de 90 pasos por segundo simulado. Cada partícula guarda su posición y velocidad relativas al remanente y el último paso integrado. Las rocas y chispas describen arcos bajo gravedad central suavizada, con Velocity Verlet. El polvo añade arrastre. La absorción al volver a la superficie es irreversible hasta el reinicio. La proyección crea una estela orientada según la velocidad aparente y oculta el material tras el planeta. El enfriamiento exponencial y la luminosidad son aproximaciones visuales.

En los modos 4 y 9 se evalúa el radio de la envoltura en función de los segundos desde el contacto o la explosión. El plasma volumétrico y sus filamentos de partículas comparten la misma ley de expansión. En las cuatro escenas la simulación de CPU conserva el control de los fragmentos masivos. Las partículas visuales carecen de masa y no intervienen en el balance de energía. Sus trayectorias omiten interacciones mutuas y fuerzas de marea de la estrella anfitriona.

Una prueba aislada sobre Vulkan en Linux usó 10 000 partículas, un remanente de parámetros constantes y el mismo instante final de 1 s desde el evento. En los modos 4, 6, 8 y 9 se obtuvo igualdad exacta del búfer de partículas entre 10 y 30 actualizaciones por segundo simulado. Esta comparación no mide FPS ni garantiza igualdad binaria si varía la historia de masa del cuerpo central entre pasos.

## Disrupción de marea

1. La CPU integra el centro de masa de la estrella y el agujero en unidades adimensionales. El radio visual del agujero es 1, su parámetro gravitatorio es 32 y la estrella tiene radio 0,85 y parámetro gravitatorio 0,18. Se trata de un experimento idealizado. No reproduce un suceso observado en Sagitario A*.
2. En cada paso se limpia una malla local de 32³ nodos que sigue al progenitor. `density.comp` distribuye masa unitaria y momento entre los ocho nodos vecinos con pesos trilineales. Usa atómicos de enteros en punto fijo para evitar una dependencia de extensiones de coma flotante. La malla ocupa 512 KiB.
3. Tras una barrera de memoria, `particles.comp` interpola densidad y velocidad. Aproxima un gas isotermo con una aceleración de presión proporcional a $-\nabla\rho/(\rho+1)$ y una relajación hacia la velocidad local. La presión se mantiene constante durante los subpasos de cada fotograma.
4. Cada partícula integra por Velocity Verlet su aceleración en el sistema del agujero. El campo del núcleo estelar se suaviza y debilita según la disrupción calculada por la CPU. Las diferencias de aceleración estiran el gas. Cerca del disco se aplica arrastre hacia una órbita subkepleriana. La disipación y el gradiente de velocidad elevan la temperatura de color. Hay enfriamiento lineal y una frontera absorbente en el radio visual unitario.
5. La etapa de vértices proyecta cuadriláteros instanciados, descarta centros fuera del encuadre y orienta cada estela según la velocidad aparente. El fragmento suma luz con un núcleo gaussiano. El alfa de la escena opaca en HDR con canal alfa sirve de máscara aproximada.

### Alcance físico

La transferencia partícula-malla sigue el principio de *particle-in-cell* con asignación *cloud-in-cell*. Permite aproximar presión y mezcla local sin recorrer todas las parejas. La malla se limita al entorno del progenitor. Fuera de ella sigue actuando la gravedad. Implementar FLIP exigiría almacenar y comparar el campo de velocidades antes y después de la actualización de malla. Aquí no se ha medido un beneficio que justifique ese coste.

No se ha implementado SPH, DFSPH, FLIP, evolución magnetohidrodinámica ni transferencia radiativa del gas. No se resuelve la gravedad mutua entre todos los granos. La materia absorbida no modifica la masa del agujero. El color térmico y el arrastre son fenomenológicos. El radio de captura se fija por visibilidad y difiere del horizonte relativista. La propagación de las partículas luminosas en pantalla usa proyección directa, mientras que la lente del fondo y el disco continuo se resuelven en el shader de escena. La máscara de opacidad carece de la profundidad individual de cada fragmento. El resultado varía con el paso de integración y la resolución de muestreo.

## Prueba reproducible en Linux

Se necesitan C++20, Vulkan con un ICD, glslang y los recursos base del proyecto. Desde la raíz del repositorio se ejecuta lo siguiente.

```sh
mkdir -p build/test-spv
for file in shaders/*.vert shaders/*.frag shaders/*.comp; do
    glslangValidator -V "$file" -o "build/test-spv/$(basename "$file").spv" || exit 1
done
g++ -std=c++20 -O2 -Inative tests/particles.cpp native/physics.cpp native/renderer.cpp -lvulkan -o build/particles-test
build/particles-test build/test-spv 10000
build/particles-test build/test-spv 32768
```

`tests/particles.cpp` ejecuta ambos shaders de cómputo dentro del renderizador Vulkan, avanza 240 pasos de 1/30 s y lee el búfer de estado cada segundo. Comprueba valores finitos, frontera de captura, calentamiento medio, expansión de la nube respecto de su centroide, pausa y reinicio. La captura usa 96 × 96 píxeles para limitar el coste del renderizado durante la prueba.

| Muestras totales | Gas inicial | Dispersión RMS a 1 s | Dispersión RMS a 8 s | Capturadas a 8 s | Resultado |
|---:|---:|---:|---:|---:|---|
| 10 000 | 5 000 | 0,58275 | 4,05641 | 48 | Correcto |
| 32 768 | 16 384 | 0,588725 | 4,26839 | 222 | Correcto |

Medido sobre Vulkan por software en Linux con llvmpipe y LLVM 19.1.7. Estas pruebas comprueban el comportamiento del algoritmo. Quedan pendientes la validación física contra un modelo de referencia, el análisis de convergencia y las mediciones del dispositivo Android.

La prueba también pasó con los shaders compilados mediante `glslc -O --target-env=vulkan1.1` del NDK 27.2.12479018, el renderizador con antialiasing temporal y la capa de validación de Vulkan en Linux. A 8 s se obtuvieron 48 capturas y dispersión 4,05442 con 10 000 muestras, y 223 capturas y dispersión 4,26906 con 32 768. La comparación con la tabla ilustra la sensibilidad de la integración y de la frontera absorbente al redondeo entre compilaciones.
