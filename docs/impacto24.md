# Rotura y reacreción en los experimentos de impacto

Los ensayos 6, 8, 11 y 12 utilizan unidades internas con G = 1. La CPU sigue los cuerpos masivos. Cuando hay una colisión registra la posición, la velocidad y el tamaño del proyectil con respecto al remanente después del retroceso. Guarda también la posición y el radio del blanco antes de fusionarse. La presentación interpola la posición y el radio del remanente durante 0,32 segundos simulados.

El sistema de partículas de la GPU reutiliza los campos `gas` y `wake` del bloque uniforme en estos cuatro modos. El primero contiene desplazamiento y radio del proyectil. Las entradas 0 y 1 del segundo guardan velocidad relativa y masa del proyectil, desplazamiento y radio del blanco. Las entradas 2 a 9 contienen las normales y edades de hasta ocho caídas recientes de fragmentos masivos.

## Material en vuelo

Se entrelazan grupos de 32 partículas para conservar el reparto al cambiar de calidad.

* Ocho muestrean el volumen original del proyectil. Continúan avanzando a la velocidad de contacto hasta que un frente de compresión alcanza cada punto. La distancia a la cara de contacto y la velocidad incidente fijan el retardo de rotura.
* Otras ocho forman cortinas de roca con velocidades a ambos lados de la velocidad de escape. La componente tangente del impacto orienta las corrientes y su amplitud depende de la energía y la extensión del cráter.
* Siete representan partículas incandescentes rápidas y cinco representan polvo con arrastre. La luz disminuye al enfriarse. Las estelas se proyectan a partir de la velocidad relativa a la cámara.
* Las cuatro restantes representan proyecciones secundarias breves en los lugares donde los fragmentos de la CPU vuelven al planeta. En la lluvia de meteoros se usan las cicatrices de impactos anteriores.

La integración de los granos libres usa velocidad Verlet a 90 pasos por segundo simulado con gravedad central suavizada. A su regreso conservan el lugar y el instante de contacto para producir un resplandor de enfriamiento. Los pequeños penachos secundarios usan una aproximación local de aceleración constante. Las trayectorias no se calculan para los objetos del atlas.

La GPU representa luminosidad y volumen aparente. Los trazadores carecen de masa y no se suman al balance de cuerpos de la CPU. La distribución angular, el frente de rotura y el enfriamiento son aproximaciones visuales. No se resuelven colisiones entre granos, fractura continua del sólido ni transferencia radiativa de un vapor opaco. El destello de una partícula menor no abre otro cráter. Las nuevas colisiones de meteoros reinician la nube principal y conservan penachos breves de los impactos anteriores.

En los modos binarios 14 y 15 hay trazadores adicionales de la corriente entre estrellas y de los discos. El flujo entre estrellas se curva en el plano orbital. A medida que las masas de los agujeros negros confluyen, las órbitas visuales individuales pasan al disco compartido alrededor del baricentro. Estos trazadores son analíticos.

## Prueba reproducible

Con Vulkan de escritorio, el directorio completo de SPIR-V del motor y la raíz del repositorio como directorio de trabajo se puede ejecutar

```sh
g++ -std=c++20 -O2 -Inative tests/impact24.cpp native/physics.cpp native/renderer.cpp -lvulkan -lz -o /tmp/impact24
/tmp/impact24 build/living/spv
```

El directorio de shaders debe estar recompilado para la versión probada. Se leen los estados de 10 000 muestras GPU, se verifican sus valores finitos, la envolvente del proyectil al toque, su expansión posterior, los eventos secundarios, la pausa y el reinicio. La lectura en Vulkan de escritorio sobre llvmpipe (LLVM 19.1.7) produjo los siguientes recuentos.

| Modo | Dentro del proyectil al contacto | En vuelo a +0,42 s | Depositadas a +4,58 s | Máximo de secundarias |
| --- | ---: | ---: | ---: | ---: |
| 6 | 2504 | 5288 | 4321 | 936 |
| 8 | 2504 | 5113 | 5211 | 936 |
| 12 | 2504 | 4999 | 5508 | 936 |
| 11 | 2504 | 4398 | 3459 | 56 |

Los tiempos se cuentan desde el primer contacto. En el modo 11 hay varias colisiones durante la prueba. El recuento de depositadas incluye estados ya enfriados. Ningún recuento expresa una fracción de masa. También pasaron las pruebas físicas de `tests/physics.cpp`. Estas verificaciones no miden el rendimiento de un dispositivo Android.
