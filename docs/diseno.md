# Diseño del motor

## Hilos y datos

La actividad inmersiva crea un `SurfaceView` y superpone un único control, el ojo que activa la visión nocturna. Envía gestos a la cola de un `HandlerThread` dedicado a la simulación y el renderizado. Cada fotograma usa `Choreographer` y presentación FIFO. La lectura y la descompresión inicial de los recursos se ejecutan en ese hilo de trabajo. El arranque puede mostrar negro hasta que se crean las tuberías de Vulkan. Las descargas de actualizaciones tienen un ejecutor independiente. El cálculo de presión y partículas reside en la GPU.

En CPU, `Catalog` y `physics::Sandbox` mantienen estados separados. `World` adapta esos estados a entidades con clave estable, posición, velocidad, masa, radio y tipo. Construye un bloque de cámara y hasta 32 cuerpos destacados para el shader por píxel. Los puntos de catálogos viajan por un búfer de almacenamiento independiente. No se ha implantado un ECS general con consultas de componentes.

## Navegación y escala

Las posiciones principales y los cuaterniones de cámara usan doble precisión. Los objetos destacados llegan a los shaders después de restar la posición de la cámara. El atlas y el Sistema Solar comparten orientación y origen heliocéntrico. La transición de unidades hacia pársecs ocurre a 2 000 UA y la de vuelta a 1 200 UA cuando el anclaje lo permite. El margen evita oscilaciones en el límite. Los radios conservan sus proporciones. El resplandor y las huellas luminosas subpíxel son ayudas visuales. Los puntos Gaia y SDSS almacenan su posición de catálogo en float32 y tienen menos precisión que los cuerpos principales.

El selector lanza un rayo en el espacio y prioriza la intersección con cuerpos de radio conocido. Los puntos del atlas se consultan mediante octrees. El anclaje utiliza el centro actualizado del cuerpo más un vector rotado por el cuaternión. La aproximación interpola el logaritmo de la distancia. El límite de la cámara anclada está a 1,0001 radios. La cámara libre puede atravesar superficies. La malla es una proyección visual del campo, separada de la integración orbital. Se deforma por suma de potenciales suavizados con amplitudes comprimidas y se difumina con la distancia. Sus ondas y la torsión cerca del agujero son indicaciones visuales, sin unidades de deformación relativista.

## Luz y gas

Los rayos cercanos al agujero usan la ecuación orbital de Schwarzschild en el plano de incidencia y muestreo de un disco con espesor. La rotación añade una corrección visual. El sombreado usa desplazamientos de frecuencia aproximados. No implementa la métrica completa de Kerr, una simulación de magnetohidrodinámica ni tablas de transporte radiativo. El disco es ilustrativo incluso al visitar la posición de Sagitario A*. Se complementa con el [gas simulado](particles.md) y las [escenas de gravitación](physics.md).

La Tierra y la Luna usan mosaicos NASA y filtrado por nivel de detalle. El relieve lunar modifica las normales de iluminación. Se aproxima la luz transmitida en el limbo y la sombra mutua de Tierra y Luna. Saturno incluye un plano de anillos con sombra. El resto de los planetas recibe texturas sintéticas y las nubes son procedurales. La geometría de las superficies se intersecta con rayos sobre una esfera. Aún falta terreno teselado por parches y datos de altitud de alta resolución para navegación rasante.

## Adaptación móvil

La actividad solicita al sistema una tasa de refresco compatible hasta 120 Hz, con reducción por estado térmico. Cada 120 fotogramas el motor evalúa la media móvil de intervalos. Ajusta la escala de render entre 0,40 y 0,94, la calidad de los rayos y el historial temporal. Los presupuestos de partículas son 10 000, 16 384 y 32 768. En los experimentos se actualizan al reiniciar para evitar crear o destruir artificialmente gas a mitad de un encuentro. El perfil bajo desactiva la segunda imagen de la reproyección. El sistema puede ignorar la solicitud de refresco. Los perfiles son heurísticos y queda pendiente calibrarlos en un Galaxy S25 FE.

## Herramientas consideradas

| Tecnología | Decisión |
| --- | --- |
| Three.js | Útil para ensayar encuadres en navegador. La aplicación usa directamente la superficie de Android. |
| WebGPU y WGSL | Los grupos de recursos y pasos de cómputo son referencias útiles. Mantener además WGSL exigiría validar una segunda ruta de sombreado. |
| Niagara de Unreal Engine | Se adoptó la separación entre actualización de partículas y dibujo. Integrar Unreal añadiría otro motor y otro ciclo de vida. |
| Houdini | Adecuado para simular volúmenes de referencia y comparar presión, disipación y vorticidad. No se incluyen cachés de animación. |
| Blender | Útil para comprobar materiales y escala de mapas de altura. Los recursos cartográficos se preparan directamente con Python. |
| OpenSpace y Cosmic Atlas | [Estudio del atlas, licencias y diferencias](atlas-references.md). |

Estas decisiones son una evaluación técnica de integración. No se midió el rendimiento relativo de esos programas.
