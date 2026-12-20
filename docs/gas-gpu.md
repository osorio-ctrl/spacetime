# Vapor y nubes en la atmósfera

En el modo 21, el integrador `Entry` envía al renderizador la trayectoria reciente del proyectil, el calor depositado y el estado de ablación. El cómputo de `shaders/gasmotion.glsl` dedica tres de cada cuatro partículas a las nubes del planeta. Reserva la cuarta para vapor. En el modo 19 se emplea todo el presupuesto en nubes y su visibilidad aumenta con la fracción de gas acumulada.

Las partículas se mueven en coordenadas locales, en radios del planeta. El viento combina rotación, corrientes que dependen de la latitud y remolinos de dos escalas. Las nubes reciben calor de hasta 16 puntos de la estela. El calor aumenta la fuerza ascensional y la turbulencia. El vapor se emite por grupos a lo largo de tramos calientes de la trayectoria, se advecta y pierde intensidad. Las partículas frías regresan al nivel de equilibrio o salen del ciclo. Un paso sin avance del reloj conserva su estado. La integración se subdivide en un máximo de ocho pasos por fotograma.

El shader de vértices oculta los centros de partículas que quedan detrás del volumen opaco del planeta o de la roca. El de fragmentos también recorta el borde proyectado del asteroide con una máscara circular aproximada. Los perfiles gaussianos se estiran según la velocidad proyectada y se suman en el búfer HDR. La contribución se ajusta al número de muestras.

El viento es un campo prescrito. La simulación no resuelve hidrodinámica compresible, reacciones químicas, absorción espectral ni realimentación sobre la trayectoria de la roca. El espesor visible, la fuerza de ascenso y el color se ajustan para la visualización. La termodinámica del proyectil y la representación de sus efectos en el gas son aproximaciones diferentes.

## Verificación en Linux

Una prueba aislada con Vulkan por software, llvmpipe y capa de validación combinó el integrador `Entry` por defecto con los shaders compilados mediante `glslc -O` del NDK para Vulkan 1.1. Se leyeron los búferes cada segundo hasta 13 s, con avances de 0,1 s y 10 000 partículas. Todos los componentes resultaron finitos en las lecturas. Antes del segundo 3 no se detectó vapor. A 5 s había 2 167 muestras de vapor activas, con calor medio normalizado 0,373. A 6 s el radio medio de esa población había pasado de 1,045 a 1,061. A 13 s el calor medio se había reducido a 0,038. La prueba caracteriza la evolución de la población, no sigue un mismo grano ni mide rendimiento móvil.
