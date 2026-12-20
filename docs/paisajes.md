# Paisajes locales

Los cuatro escenarios usan coordenadas en metros con Y hacia arriba. La cámara gira alrededor de un punto de interés propio de cada paisaje. El acercamiento modifica el radio orbital. La altura mínima de la cámara sigue la superficie interpolada con un margen de 1,32 m para que la vista pueda acompañar la subida del agua.

| Escenario | Centro de la órbita (X, Y, Z) en m | Distancia inicial |
|---|---|---|
| Costa | −23, 2, −2 | 58 m |
| Río y salto | 0, 4, −13 | 39 m |
| Inundación | −5, 1, −6 | 71 m |
| Derrumbe | −26, 4, 1 | 61 m |

## Geometría e iluminación

El fragment shader de Vulkan lee dos campos de 96 × 96 celdas separados 2 m. El primer centro está en (−95, −95) sobre el plano XZ. El primer campo contiene la cota del lecho, el espesor del agua y las dos componentes horizontales de velocidad. Del segundo se leen la espuma, la humedad del suelo y la turbidez. Las modificaciones del lecho ya están incluidas en la cota.

Cada píxel sigue un rayo en tres dimensiones hasta el primer cruce detectado con la superficie del lecho más el espesor del agua. Una búsqueda por secante acotada precisa el contacto. Las diferencias de cotas en cuatro puntos vecinos determinan la orientación del suelo y del agua por separado. Las sombras y el reflejo se estiman con rayos secundarios cortos sobre el relieve. El agua combina reflexión de Fresnel, absorción espectral dependiente de la profundidad, dispersión por sedimento y una estimación de la luz del fondo. La espuma combina la señal del simulador, el espesor local y las corrientes rápidas. La textura de burbujas se transporta en dos fases para evitar saltos de posición.

La calidad seleccionada permite entre 36 y 54 muestras para el cruce primario, incluido el refinamiento, entre cuatro y seis para la sombra y entre tres y cinco para oclusión del cielo reflejado. Se reduce el contraste del grano fino de roca con la distancia. Estos presupuestos acotan el trabajo por píxel y no constituyen una medida de rendimiento.

## Límites del modelo visual

- Las ondículas de viento, el grano, los estratos de roca y la cobertura vegetal son detalles procedurales. Las relaciones entre estos materiales y la cota, la inclinación y la humedad son ilustrativas.
- La corriente blanca del salto sigue el cauce húmedo y escarpado. La niebla en su base se representa mediante una envolvente analítica. El modelo de altura única impide resolver una lámina de agua separada de la pared o una ola que se pliega sobre sí misma.
- El trazado acotado puede omitir crestas estrechas a ángulos rasantes. El material sumergido se evalúa en la vertical de la columna, sin una segunda intersección refractada. Las reflexiones estiman el cielo y la oclusión del relieve, sin reflejar en detalle cada objeto de la escena.
- El dominio simulado termina en el borde de la cuadrícula. La prolongación de sus cotas hacia la bruma, el horizonte y las nubes son recursos visuales. Los escenarios presentan procesos idealizados y no representan cartografía ni pronósticos de riesgos de un lugar real.

### Viento y bruma

El campo meteorológico aporta viento del este positivo hacia +X, componente norte positiva hacia −Z y humedad relativa. Se proyectan tres ondas cortas en la dirección del viento y su perpendicular, con distintas fases y frecuencias angulares aproximadas por la relación de dispersión en aguas profundas `ω² = g |k|`. La altura y la normal usan las mismas fases. Las amplitudes crecen con el viento y se amortiguan al acercarse al fondo. Son detalles ópticos independientes de la evolución del volumen en el simulador. La humedad regula la bruma y el viento también mueve las nubes. En el derrumbe, la variación firmada de la cota distingue el terreno expuesto de los sedimentos acumulados.
