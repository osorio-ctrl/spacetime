# Temperatura y huellas de impacto

Las escenas experimentales 6, 8, 11 y 12 separan la energía localizada del calentamiento medio del planeta. La CPU entrega al sombreador la normal de contacto, la edad desde el choque, la intensidad térmica inicial local, el calentamiento global ya enfriado y el radio relativo de la cuenca. Las intensidades están normalizadas entre cero y uno. Los perfiles de roca son materiales procedurales de los experimentos.

| Modo | Superficie | Respuesta visual |
| --- | --- | --- |
| 6 | Basalto pardo oscuro | La colisión planetaria puede encender fisuras lejanas si eleva el calor medio. |
| 8 | Roca gris cálida | El impacto del asteroide deja un fondo vitrificado oscuro y un borde de material levantado. |
| 11 | Regolito claro | Los pequeños impactos dejan cicatrices individuales con enfriamiento independiente. |
| 12 | Roca gris azulada | La mayor resistencia cambia el radio y el calor entregados por la física para el mismo proyectil que en 8. |

La distancia local es la longitud de la cuerda entre la normal del punto visible y la del impacto, dividida por el radio relativo del cráter. El alcance del resplandor superficial se limita a 1,75 radios de cráter. El destello directo se extingue a 1,82 radios en proyección y se atenúa cuando el contacto queda oculto. El bloom posterior puede difundir parte de esa luz más allá del borde.

El calor local sigue una relajación exponencial con tiempo característico de 0,42 + 4,9 R + 1,6 H segundos de simulación, donde R es el radio relativo y H el calor inicial. La superficie incandescente se retrae durante el enfriamiento. Las grietas globales comienzan a emitir cuando el calor medio supera 0,34 y alcanzan la intensidad máxima a 0,88. Este calor procede de la CPU y se aplica una sola vez. Los fragmentos emplean su propia temperatura.

El sombreador admite hasta ocho huellas anteriores y la del impacto más reciente. Tras apagarse, cada una sigue modificando el albedo mientras figure en el historial del simulador. En el lado sin iluminación pueden quedar ocultas hasta que vuelva la luz o se active la visión nocturna. La pausa conserva la edad térmica.

El sombreado modifica color y brillo sin desplazar la malla de colisión. Son aproximaciones gráficas de fusión, vitrificación y enfriamiento. Los coeficientes no proceden de ensayos mineralógicos. No se calculan la propagación tridimensional del calor, la hidrodinámica de la corteza ni temperaturas espectrales del vapor.
