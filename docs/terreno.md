# Relieve planetario

El sombreador [relief.glsl](../shaders/relief.glsl) intersecta cada rayo de la cámara con una superficie cuya distancia al centro depende de la dirección. Una montaña puede sobresalir del limbo y tapar el fondo. El punto de contacto determina la posición de la textura y la inclinación local usada para la luz.

## Datos y escalas

Los tres mapas base tienen 2048 × 1024 muestras equirectangulares. El norte está arriba y la longitud −180° en el margen izquierdo. La textura de alturas utiliza canales lineales UNORM. En la tabla, b representa el byte del canal correspondiente. Los valores interpolados pueden ser fraccionarios.

| Cuerpo | Canal | Elevación en metros | Radio de referencia | Referencia vertical |
| --- | --- | ---: | ---: | --- |
| Tierra | R | (b − 128) × 88 | 6 371 km | Nivel del mar |
| Luna | G | (b − 128) × 88 | 1 737,4 km | Esfera de referencia |
| Marte | B | (b − 72) × 128 | 3 389,5 km | Areoide GMM3 |

La costa terrestre sigue el cero de la malla reducida. El fondo oceánico conserva su altura firmada y la superficie visible del agua queda al nivel del mar. El océano sintético del tipo 12 usa la misma regla. En los demás cuerpos se ven también los valles por debajo del radio de referencia. El archivo [de fuentes](sources.md) detalla la procedencia de los recursos científicos.

Los mapas limitan la precisión espacial y vertical. Una celda en el ecuador abarca aproximadamente 19,55 km en la Tierra, 5,33 km en la Luna y 10,40 km en Marte. Bajo esa escala se añade textura de relieve de origen procedural, atenuada en tierra cerca del mar y ausente en el agua. Las costas pueden diferir de la imagen en color por el remuestreo y las distintas fuentes.

Mercurio, Venus, los cuerpos menores esféricos y los planetas y satélites sintéticos utilizan campos tridimensionales generados con una semilla estable por cuerpo. Los cambios de escala del ruido forman cuencas, divisorias, valles y crestas. En los desiertos se añaden terrazas que siguen las curvas de nivel. En superficies craterizadas se combinan dos tamaños de depresión con reborde. Vegetación y puntos calientes son indicadores visuales del material sintético. No constituyen evidencia de actividad biológica o volcánica.

## Intersección y detalle

Se trabaja en radios del cuerpo a partir de la cámara relativa. La Tierra aplica la inclinación ecuatorial antes de girar en longitud. La normal se devuelve en el marco original mediante las rotaciones inversas. La altura firmada normalizada varía entre −1 y 1. La escala máxima de desplazamiento se fija por cuerpo y nunca supera el 1,2 % de su radio.

1. Dos esferas acotan las alturas admisibles. El cálculo local respecto al punto más próximo al centro reduce la cancelación numérica.
2. En vista frontal se proyecta el rayo sobre esferas sucesivas de altura corregida. Una cota por cada lado impide que el refinamiento salte fuera de la zona posible.
3. Cerca del horizonte se buscan cruces desde delante hacia atrás. Los perfiles de calidad usan 6, 10 o 14 intervalos y refinan la primera entrada detectada. A baja altura se concentran muestras cerca del observador.
4. Para el detalle cercano se interpolan en coma flotante las cuatro muestras vecinas del mapa. Más lejos se usan niveles prefiltrados. Las frecuencias procedurales desaparecen gradualmente cuando dejan de resolverse. En la distancia también se desvanece el desplazamiento geométrico.
5. Las pendientes se estiman en dos direcciones tangentes con diferencias finitas. El perfil alto usa cuatro muestras adicionales de cerca. En el agua la normal sigue la esfera.

Si la cámara queda por debajo de una montaña cerca de la superficie, este sombreador eleva el origen del rayo hasta 0,00004 radios sobre el terreno. Esa separación corresponde a unos 255 m en la Tierra. Es una corrección visual local. La posición de la cámara en CPU, las colisiones dinámicas y la selección táctil conservan sus propios modelos. La aproximación no permite caminar sobre una malla física ni representar cuevas o voladizos. Picos estrechos pueden perderse entre muestras, sobre todo a ras del horizonte.

## Comprobaciones aisladas

Se compiló una etapa de fragmento de prueba con glslangValidator y con glslc del Android NDK, y se comprobó el SPIR-V. En Linux se probó la intersección con Vulkan por software y los canales de alturas empaquetados en una textura lineal. Se inspeccionaron vistas orbitales y rasantes de la Tierra, la Luna, Marte y dos perfiles sintéticos. La prueba empleó iluminación de diagnóstico para aislar las normales. No mide el rendimiento del teléfono.
