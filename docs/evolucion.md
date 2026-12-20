# Rocas, mundos y estrellas

[APK ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk) · [Película del motor Vulkan](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/evolucion.mp4) · [Pruebas físicas](tests/evolucion-cpu.log)

## Recorrido sin menús

Desliza cuatro dedos hacia abajo para volver al agujero negro inicial. Desde allí cada deslizamiento de tres dedos hacia la derecha avanza una posición en la tabla. Para retroceder, desliza hacia la izquierda. Un toque de cuatro dedos pausa el reloj. En un experimento puedes tocar con tres dedos para repetirlo. Activa la visión nocturna con el ojo inferior derecho.

| Gestos desde el inicio | Escena | Qué observar |
| ---: | --- | --- |
| 1 | Hielo y fuego | La temperatura responde a la distancia a la estrella. |
| 2 | Supernova | Una inyección prescrita de energía expulsa gas y deja un objeto compacto. |
| 3 | Impacto de asteroide | El proyectil modifica la órbita y levanta rocas. |
| 4 | Encuentro galáctico | Dos núcleos perturban sus discos. |
| 5 | Choque gigante | La energía puede encender grietas lejos del impacto. |
| 6 | Lluvia de meteoros | Nueve destellos locales seguidos de enfriamiento y cráteres. |
| 7 | Blanco resistente | El mismo proyectil que en la tercera escena encuentra un planeta más masivo y resistente. |
| 8 | Agregación | Los enjambres se comprimen, chocan y se redondean por autogravedad. |
| 9 | Binaria con transferencia | El gas fluye de una estrella a otra. Aléjate para ver los planetas. |
| 10 | Dos agujeros negros | Sus órbitas se contraen y queda un agujero negro mayor. |
| 11 | Púlsar | El eje del haz magnético gira alrededor del eje de rotación. |
| 12 | Estrella triple | Un par interior y una estrella azul orbitan su baricentro común. |
| 13 | Nova | Una enana blanca acumula material hasta alcanzar la presión de ignición en la capa superficial. |
| 14 | Gigante gaseoso | Un núcleo rocoso captura gas de un disco que se agota. |
| 15 | Protoestrella | Un reservorio más masivo permite cruzar el umbral aproximado de fusión continua de hidrógeno. |

Para los **anillos**, vuelve al inicio y desliza tres dedos una vez a la izquierda. Los toques de tres dedos en el centro recorren Tierra, Luna, Marte, Júpiter, Saturno, Urano y Neptuno. Cuando estés en un gigante, toca con tres dedos en el tercio derecho para descender hasta los bloques. El tiempo solar se ralentiza al acercarse para resolver las órbitas. El gesto vertical de tres dedos permite volver a acelerarlo.

| Anillos | A ras del plano | Cráteres | Planeta resistente |
| --- | --- | --- | --- |
| ![Saturno](capturas/evolucion/saturn-50.png) | ![Bloques](capturas/evolucion/ring-55.png) | ![Impactos](capturas/evolucion/rain-135.png) | ![Impacto local](capturas/evolucion/shield-53.png) |

## Del polvo al cuerpo redondeado

| Cuatro enjambres | Cuerpos en aproximación | Relajación |
| --- | --- | --- |
| ![Nube](capturas/evolucion/collapse-3.png) | ![Agregados](capturas/evolucion/collapse-102.png) | ![Cuerpo redondeado](capturas/evolucion/collapse-176.png) |

En el [modelo de agregación](aggregate.md) el primer contacto no convierte el conjunto en una esfera. El redondeo depende de la relación entre presión central y resistencia del material. A 60 pasos externos por segundo los 28 cuerpos iniciales terminaron de fusionarse a los 11,38 s simulados. Para determinar si el resultado es una luna habría que observar su órbita alrededor de un planeta. La forma por sí sola no determina esa clasificación.

Los [asteroides y fragmentos](asteroides.md) tienen volúmenes convexos giratorios. Las colisiones usan esferas equivalentes. Los [anillos](anillos.md) se componen de polvo y trazadores GPU con perfiles irregulares. Las partículas grandes se amplifican para hacer visible la estructura. Se calcula la gravedad del planeta y la marea solar y de las [lunas cercanas](pastoras.md). La retroacción de cada grano y las colisiones entre granos quedan fuera del modelo.

## Calor, daño local y supervivencia

Se comparan el trabajo disponible tras la eyección, la energía de ligadura, la resistencia y la capacidad térmica efectiva. En la lluvia se registraron nueve impactos entre 1,00 y 13,56 s sin superar el umbral de incandescencia global. A velocidad central, el radio visual de cráter pasó de 0,238 radios del blanco normal a 0,159 en el cuerpo resistente. En el encuentro gigante, el indicador global de emisión alcanzó 0,729 sobre 1. Son números del experimento. Un valor de cero indica que no se encienden fisuras lejanas. El modelo no predice supervivencia biológica, pérdida atmosférica ni extinción. Véanse [física](physics.md) y [respuesta térmica](termica.md).

## Gas y fusión

La captura de una atmósfera requiere gas disponible y enfriamiento. Una nube molecular suficientemente masiva puede formar una estrella. Se ensayan dos condiciones iniciales independientes en `native/envelope.hpp`. Las escalas temporales se comprimen y las tasas se parametrizan para comparar mecanismos.

- El núcleo de 9 masas terrestres comienza con 0,7 masas terrestres de envoltura y 530 de reserva. La tasa de crecimiento depende de la masa y queda limitada por el suministro del disco. También se pierde gas por dispersión. La prueba a los 22 s obtuvo 323,9 masas terrestres, sin fusión de hidrógeno.
- La protoestrella comienza en 0,026 masas solares y se alimenta de 0,115. Al superar 0,075 masas solares se aproxima gradualmente al estado luminoso de una enana roja. La prueba a los 22 s obtuvo unas 0,120 masas solares. El límite real depende de la composición. Un objeto subestelar puede quemar deuterio sin sostener la fusión de hidrógeno. El simulador omite esa combustión y la estructura estelar interna.
- El depósito, la masa acretada y la pérdida se contabilizan por separado. El radio visible, los colores y la densidad del disco son ilustrativos. Los dos ejemplos carecen de transporte radiativo y de hidrodinámica estelar completa.

## Estrellas múltiples y objetos compactos

El [modelo de sistemas múltiples](binarias.md) incluye gravedad mutua, iluminación por varias fuentes, transferencia según el lóbulo de Roche y una aproximación de la pérdida orbital por radiación gravitatoria. La pareja de 36 y 20 masas solares se fusionó a los 10,37 s en la prueba. La fase final es una aproximación y los chorros ilustran un entorno con gas. Los chorros proceden del entorno del disco, fuera del horizonte. El púlsar es una estrella de neutrones magnetizada.

La nova se activó a los 9,97 s. Al reducir el radio de la donante un 25 % dejó de activarse y al aumentarlo un 1 % se adelantó a 5,69 s. Las colisiones estelares, las novas superficiales y el colapso de una estrella masiva tienen mecanismos distintos. La supernova y la eyección del choque estelar son experimentos separados con energía prescrita. No se calcula nucleosíntesis ni se clasifica el destino de toda colisión.

Referencias de contexto incluyen [formación de planetas según NASA](https://science.nasa.gov/exoplanets/how-do-planets-form/), [tipos estelares](https://science.nasa.gov/universe/stars/types/), [estrellas de neutrones](https://science.nasa.gov/universe/neutron-stars/), [GW150914](https://www.gw-openscience.org/events/GW150914/) y [JPL Horizons](https://ssd.jpl.nasa.gov/horizons/). Las masas de la pareja son un ejemplo sintético. La escena no reconstruye una señal observada.

| Transferencia | Antes de la fusión | Después | Púlsar |
| --- | --- | --- | --- |
| ![Disco](capturas/evolucion/transfer-42.png) | ![Dos horizontes](capturas/evolucion/inspiral-26.png) | ![Uno](capturas/evolucion/inspiral-235.png) | ![Haz](capturas/evolucion/pulsar-21.png) |

| Sistema triple | Nova | Gigante | Enana roja |
| --- | --- | --- | --- |
| ![Triple](capturas/evolucion/triple-32.png) | ![Nova](capturas/evolucion/nova-112.png) | ![Gigante](capturas/evolucion/giant-95.png) | ![Enana roja](capturas/evolucion/dwarf-106.png) |

## Reproducción

`tools/test_cpu.sh` ejecuta las pruebas físicas, térmicas y de navegación. Para la película en Linux se ejecutan `tools/build_capture.sh` y `tools/capture_evolution.sh`. Las doce secuencias proceden del [motor Vulkan](tests/evolucion-vulkan.log) en llvmpipe. La película a 360 × 640 se reproduce a 20 fotogramas por segundo. Estos tiempos de reproducción no son mediciones del Galaxy S25 FE. La pausa, la cuadrícula y el ritmo de simulación usan los mismos controles que la aplicación. Para Android se incluye `tools/test_evolution.sh`, destinado a un emulador de pruebas x86-64 desbloqueado.
