# Vestuario del taller

Las dos figuras adultas comparten una colección de 22 conjuntos originales. El menú de Android asocia cada índice al color de la tela principal. Al cambiar de figura se conserva la elección y se vuelve a calcular el patrón para su anatomía. El comando de prueba del visor para el índice `i` es `--gesture 34 3 i`. El comando `--gesture 34 1 0` elige la figura femenina y `--gesture 34 1 1` la masculina.

| Índice | Nombre | Detalles |
|---|---|---|
| 0 | Campus | Chaqueta azul, solapas marfil y lazo o corbata roja |
| 1 | Café de otoño | Punto tostado, bufanda verde y botas de caña alta |
| 2 | Medianoche | Traje azul oscuro, camisa pizarra y detalles plateados |
| 3 | Día de campo | Peto verde, bolsillo y manga corta |
| 4 | Paseo marítimo | Rayas horizontales, cuello en pico y rojo de contraste |
| 5 | Metro | Cremallera desplazada y ribetes menta |
| 6 | Pastelería | Delantal rosa con orla y bolsillo crema |
| 7 | Béisbol | Camiseta bicolor, dorsal 11 y zapatillas rojas |
| 8 | Biblioteca | Chaleco de rombos, camisa y puños en contraste |
| 9 | Sakura | Cruce diagonal, flor de cinco pétalos y fajín |
| 10 | Cumbre | Chaqueta naranja, canesú oscuro y botas |
| 11 | Bajo la lluvia | Impermeable mostaza, cuello alto y cinturón claro |
| 12 | Galería | Abrigo azul petróleo con doble botonadura |
| 13 | Jardín de té | Túnica verde con rama bordada y manga corta |
| 14 | Festival | Ribetes dobles, adorno geométrico y fajín coral |
| 15 | Estudio | Peto azul, bolsillo tricolor y bajos acampanados |
| 16 | Aeropuerto | Chaqueta con franja clara, pantalón ancho y zapatillas |
| 17 | Atletismo | Bandas diagonales, mangas a rayas y remates lima |
| 18 | Invierno | Chaqueta acolchada, bufanda clara y botas |
| 19 | Escenario | Chaqueta violeta con cola y remates dorados |
| 20 | Pista de hielo | Motivos de diamantes sobre fondo celeste |
| 21 | Ópera | Traje azul noche con lazo y detalles dorados |

## Construcción y límites

`native/atelier/wardrobe.hpp` genera las superficies por secciones transversales, paneles y pliegues. Los perfiles de brazos y piernas proceden de `body.hpp`. Todas las combinaciones incluyen pantalones o medias opacas y calzado. El modelo omite geometría corporal oculta bajo las prendas. Las piezas de sastrería y el calzado incluyen capas superpuestas. Los bordes y las uniones entre capas pueden permanecer abiertos.

Cada vértice sigue uno o dos huesos. Los pliegues de falda comparten las transformaciones de ambos muslos en el centro y se sujetan a la pelvis a la altura de la cintura. El atributo `flex` gradúa la respuesta secundaria del tejido, desde cero en suelas y piezas rígidas hasta 0,70 en el vuelo. La animación aproxima el movimiento de la tela con esa ponderación. Las piernas pueden atravesar una capa exterior en zancadas amplias. También son posibles solapes de puños, cinturones, cuello y accesorios en primeros planos o movimientos extremos.
