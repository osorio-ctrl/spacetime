# Luna en las calles del Atlas

El acceso **☰ → Jugar con Luna** usa la ciudad generada activa o São Paulo si se viene del espacio. Al completar un descenso sobre una ciudad procedural del Atlas también se activa la cámara de seguimiento. Los recortes comparten terreno y profundidad con la escena Vulkan. Los vehículos que pasan entre el objetivo y la cámara se desvanecen para mantener visible a Luna.

## Controles

- Mientras juegas, el menú y el control de visión nocturna pasan a las esquinas superiores. El mando izquierdo desplaza a Luna respecto de la cámara. Al pasar del anillo interior al borde se activa la carrera. Arrastra fuera del mando para girar.
- **Agacharse** cambia de postura hasta que pulses **Levantarse**. En esa postura el mando mantiene la marcha baja. **Parry** elige la defensa alta o baja.
- En **Acciones → Practicar parry**, espera a que aparezca **¡Ahora!** y pulsa el botón. Un destello turquesa indica una defensa a tiempo. Si fallas a corta distancia, Luna se asusta.
- En **Acciones → Luna** o **Acciones → Mafioso**, elige una familia y una acción. Cuando Luna inicia una interacción social a menos de 3,6 metros, el mafioso responde con un breve retraso.
- Abre el encuadre alejando la cámara con dos dedos hasta salir del seguimiento. Desde ahí puedes continuar el vuelo del Atlas.

## Dibujo y reproducción

La [hoja de modelo](../app/src/main/assets/papel/modelos.png) guía el traje a rayas, las gafas, el uniforme, el cabello y las orejas. Los 144 dibujos generados están ordenados en dos cuadrículas de 12 × 6. Cada celda mide 256 × 320. El [archivo de texturas](../app/src/main/assets/reparto.rgba.z) contiene los píxeles RGBA8 comprimidos con zlib, primero Luna y después el mafioso. El [reproductor](../native/paper.hpp) indexa desde cero por personaje. Un índice negativo refleja la celda. La marcha avanza por distancia recorrida. Las acciones usan tiempos propios.

| Celdas | Contenido |
| --- | --- |
| 0–11 | Marcha y carrera, espalda y frente |
| 12–23 | Transiciones de altura, marcha baja y defensas |
| 24–35 | Conversación, enfado, sorpresas y derrumbe |
| 36–47 | Tristeza, llanto, ironía, gestos y saludos |
| 48–59 | Vehículos, silla, café, comida y teléfono |
| 60–71 | Desplazamiento lateral, reposo y salto |

Son ciclos cortos de animación limitada. Algunas acciones sostienen una pose y reutilizan transiciones o imágenes reflejadas. Puede haber variaciones pequeñas de dibujo entre fotogramas. Subir al auto, conducir y pilotar representan el gesto del personaje. No transfieren el control de un vehículo al jugador. El amago es un ejercicio de sincronización. Las paredes limitan el movimiento y el tráfico aún no colisiona con los personajes.

## Referencias y verificación

Para el apoyo del pie y el cambio de peso se consultó [Animator Island](https://www.animatorisland.com/secret-of-animation-walks-simplified/). La intensidad de las expresiones, las manos y la línea de los hombros se trabajaron con [las seis emociones de Animation Mentor](https://www.animationmentor.com/blog/category/6-basic-emotions/) y [los ejemplos de enfado de Anthony Wong](https://www.animationmentor.com/blog/the-6-basic-emotions-animating-anger-with-pixars-anthony-wong/).

Ejecuta `tools/test_cpu.sh` para comprobar las celdas, etiquetas, movilidad, defensa y salida. Con los APK de depuración e instrumentación instalados, ejecuta `adb shell am instrument -w -e luna yes org.spacetime.test/org.spacetime.OrbitProbe` para comprobar el menú y los controles. La [captura](capturas/luna31/atlas.png) procede del renderizado Vulkan sin interfaz.
