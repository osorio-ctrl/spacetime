# Atmósfera terrestre a baja altura

`shaders/weather.glsl` integra una columna atmosférica desde la cámara hasta la primera intersección opaca del terreno. La función `aerial` recibe el origen y el alcance en radios terrestres y calcula las distancias ópticas en kilómetros. Emplea un radio medio de 6371 km.

| Valor de `geo.x` | Vista | Comportamiento |
| --- | --- | --- |
| 0 | Horizonte | Cobertura nubosa, perspectiva aérea y bruma según la humedad |
| 5 | Nubes desde arriba | Capas de agua condensada, claros, sombras sobre el terreno y atenuación del cielo |
| 6 | Tormenta eléctrica | Lluvia inclinada por el viento, canal principal, ramificación e iluminación transitoria del volumen |
| 7 | Arena | Aerosol ocre, remolinos advectados por el viento y granos en suspensión |
| 8 | Nieve | Copos a dos profundidades y aclaramiento de la superficie según la temperatura |
| 9 | Niebla costera | Extinción más intensa sobre el mar y a baja altura |

## Datos y supuestos

El marco local gira con la Tierra. `geo.y` proporciona el tiempo de simulación en segundos. `meteo` aporta la temperatura en grados Celsius, las componentes este y norte del viento en m/s y una humedad relativa entre cero y uno. Los cuatro campos describen las condiciones de referencia alrededor de la cámara. El shader emplea el mapa de alturas y la cobertura base de `reliefMap` junto con la máscara oceánica de `environmentMap`. Las entradas y sus licencias se documentan en [Fuentes](sources.md).

La representación de cada evento es ilustrativa. Los regímenes de las visitas guiadas fuerzan ciertas condiciones, por ejemplo una humedad mínima para la niebla y una cobertura alta para la tormenta. Las estructuras tridimensionales, las descargas y los granos visibles son procedurales. Los datos de superficie no determinan la forma de una nube individual ni la trayectoria de un rayo. El modelo no permite deducir si hubo una tormenta concreta en la fecha y el lugar representados.

## Integración óptica

1. Se recorta el recorrido a una esfera exterior situada a 9 km de altitud, a la distancia del terreno y a una longitud máxima de 178 km. El perfil costero y el de arena acortan el recorrido a 33 km cerca del suelo.
2. Se estima la humedad local y la base de la capa a partir de una muestra geográfica de referencia. La base queda entre 0,75 y 2,8 km sobre el terreno de referencia. Una envolvente vertical modula un campo de ruido tridimensional desplazado por el viento. El perfil superior concentra las muestras entre la base y el techo del banco.
3. En cada intervalo se integran de delante hacia atrás la radiancia dispersada y la transmitancia. Para una extinción local σ y un tramo de longitud Δs, la fracción transmitida es `exp(−σ Δs)`. Se limita Δs a 16 km para impedir que una muestra aislada domine la vista rasante. Una muestra desplazada hacia el Sol aproxima la sombra interna. El terreno usa otra proyección del mismo campo.
4. La precipitación próxima se representa por trazos de cámara con dirección de caída proyectada y atenuación delante de obstáculos. Los copos y gotas no son cuerpos dinámicos del sistema gravitacional. La descarga eléctrica se genera en un plano vertical distante, con un pulso luminoso suave por intervalo de 4,8 segundos y una posición variable. El modo de tormenta incluye destellos de luz.

## Presupuesto y limitaciones

| Perfil | Muestras máximas | Niebla o arena | Capas de precipitación |
| --- | ---: | ---: | ---: |
| Bajo | 5 | 5 | 1 |
| Medio | 8 | 6 | 2 |
| Alto | 11 | 7 | 2 |

Los granos de arena usan una sola capa cercana en todos los perfiles. El recorrido finaliza al descender la transmitancia del 2,4 %. En el perfil bajo se omiten el ruido fino y la muestra adicional de sombra interna. El muestreo escaso puede producir grano o bandas cerca del horizonte. La sombra es aproximada y la integración no resuelve dispersión múltiple. Las dimensiones de las gotas, los copos y el canal eléctrico se amplifican para conservar su visibilidad en una pantalla móvil.

## Verificación

Durante el desarrollo se compiló el módulo con `glslangValidator -V`, se validó con `spirv-val` y se inspeccionaron en Mesa cinco vistas de prueba con los mapas de relieve, océano y nubosidad empaquetados. Se utilizó un material terrestre sencillo para aislar la integración atmosférica. Este control visual no mide el rendimiento sostenido en el Galaxy S25 FE.
