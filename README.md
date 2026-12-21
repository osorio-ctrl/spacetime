# [Descargar SPACETIME para Android · APK ARM64](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/Spacetime.apk)

**Canal experimental** · Android 10 o posterior · Vulkan 1.1 · [Versión, bytes, SHA-256 y revisión](https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/version.txt) · [Pruebas y límites](docs/validacion.md)

**Ciudades de papel · 0.1.37** · [Recorrido, escaneos y límites](docs/maquetas37.md)

En **☰ → Ciudades** visita **Casa con altillo**, **Biblioteca de los arcos** y **Estación elevada**. Repite una categoría de interior para descubrir otro local o abre **Maquetas de escaneos 3D** para explorar las nueve reconstrucciones.

![Casas, altillo, biblioteca y estación en el Atlas](docs/capturas/maquetas37/atlas.jpg)

**Luna y Sol · 0.1.36** · [Ciclos de cuerpo entero y controles](docs/luna31.md)

La caminata y la carrera de ambos personajes tienen 12 dibujos completos por vista. En **☰ → Jugar con Luna**, desliza el mando hasta la mitad para caminar o hasta el borde para correr. Arrastra el fondo para ver el cambio de apoyo desde otro ángulo.

![Luna y Sol en cuatro fases de la caminata](docs/capturas/luna36/paso.jpg)

**El Atlas de papel · 0.1.35** · [Recorrido, física y pruebas](docs/papel35.md)

Entra en **☰ → Ciudades → Puente y canal** para ver el cielo ilustrado y sus reflejos. En **Interior de una casa** busca el libro desplegable sobre la mesa. En **Jugar con Luna** puedes recorrer la avenida entre autos y banderolas de papel.

![La plaza vista junto a la banderola de papel](docs/capturas/papel35/pennant.jpg)

En **Acciones** puedes dirigir los gestos de ambos personajes o practicar la defensa contra el amago del mafioso. Aleja la cámara con dos dedos para volver al vuelo.

![Luna y el mafioso conversan en una calle del Atlas](docs/capturas/luna31/atlas.png)

**Hora punta · Personajes 2D · 0.1.30** · [Hoja de modelo y vestuario](app/src/main/assets/papel/modelos.png)

Abre **☰ → Personajes 2D** para ver la discusión entre la policía y el mafioso. Pulsa **Diálogo** y toca el bocadillo para pasar a la siguiente réplica. Pulsa **Ficha** para ver las seis vistas o **Mafioso** y **Policía** para estudiar cada traje. Usa dos dedos para ampliar y arrastra para recorrer la imagen. La flecha superior izquierda regresa al menú.

![Los protagonistas de papel en la avenida al atardecer](docs/capturas/papel30/calle.jpg)

El escenario usa un [fondo](app/src/main/assets/papel/avenida.png) y un [recorte transparente de los dos protagonistas](app/src/main/assets/papel/duelo.png), con sombras y reflejos calculados en el lienzo. Las ilustraciones se generaron para esta escena a partir de las referencias facilitadas. La pose es fija y el diálogo es opcional. Esta vista local funciona sin conexión y pausa el motor 3D mientras está abierta.

**Sol · 0.1.29**

En **☰ → Personajes → ☰ → Hombre low poly**, Sol tiene una silueta más recta, con hombros de 43,6 cm y caderas de 30,6 cm. La camiseta sigue el contorno del torso. Luna conserva su modelo y sus encuadres de la versión 0.1.28.

![Sol de frente, de perfil y de espaldas en Blender](docs/capturas/sol29/sol.jpg)

Para generar solo a Sol, ejecuta `python3 tools/lowpoly/build.py --sol` y después `blender -b --factory-startup --python-exit-code 1 -P tools/lowpoly/export.py -- --sol`. Los archivos `Sol.blend` y `Sol.glb` quedan en `build/v29/`.

**Personajes low poly · 0.1.28** · [Luna y Sol, vistas y mallas](docs/lowpoly28.md)

En **☰ → Personajes**, abre ☰ y elige **Mujer low poly** u **Hombre low poly**. Los dos modelos son estáticos.

![Luna y Sol](docs/capturas/lowpoly28/vistas.jpg)

**Ellen · Vestuario 0.1.26** · [Vídeo del motor](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/vestuario26/vestuario.mp4) · [Modelos, pruebas y límites](docs/vestuario26.md)

En **☰ → Personajes**, selecciona **Ellen · V2**. Vuelve a abrir ☰ y elige **Vestuario**. Los cinco conjuntos nuevos y el traje original se muestran sin cola.

| Gato estelar | Cuentos del bosque | Monarca | Roble | Hojas de otoño |
|---|---|---|---|---|
| ![Gato](docs/capturas/vestuario26/000000.png) | ![Bosque](docs/capturas/vestuario26/000001.png) | ![Monarca](docs/capturas/vestuario26/000002.png) | ![Roble](docs/capturas/vestuario26/000003.png) | ![Parka](docs/capturas/vestuario26/000004.png) |

**Personajes · 0.1.25** · [Ver Ellen V2 en movimiento](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/personajes/ellen.mp4) · [Modelos, capturas, créditos y verificación](docs/personajes25.md)

Entra en **☰ → Personajes** y abre ☰ otra vez para seleccionar **Ellen · V2**. Usa **Estático** para ver la postura original o **Malla** para revisar los triángulos.

| Ellen · V2 | Perfil | Topología | Mujer · V1 | Hombre |
|---|---|---|---|---|
| ![Ellen](docs/capturas/personajes/e0.png) | ![Perfil](docs/capturas/personajes/e1.png) | ![Triángulos](docs/capturas/personajes/e5.png) | ![V1](docs/capturas/personajes/f00.png) | ![Hombre](docs/capturas/personajes/f10.png) |

**Atlas libre · 0.1.24** · [Vídeo del motor Vulkan · 39 s](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/atlas24/viaje.mp4) · [Guía, capturas de Android, pruebas y límites](docs/atlas24.md)

Al abrir verás la Tierra. Separa los dedos sin girarla para descender a São Paulo. Júntalos para volver al espacio. Haz doble toque en el vacío para volar libremente y sobre un cuerpo para seguirlo. En **☰ → Nebulosa**, acércate al centro de Orión hasta ver su sistema estelar simulado. Vuelve a acercarte para seguir un planeta.

| Atlas en Android | Desde la calle | Orión | Impacto | Fusión |
| --- | --- | --- | --- | --- |
| ![Atlas](docs/capturas/atlas24/menu.png) | ![Calle](docs/capturas/atlas24/calle.png) | ![Orión](docs/capturas/atlas24/orion.png) | ![Impacto](docs/capturas/atlas24/impacto.png) | ![Fusión](docs/capturas/atlas24/fusion.png) |

El menú se capturó en el emulador. Las cuatro vistas siguientes proceden del motor nativo en Linux. Hay 20 tipos de encuentros en zonas procedurales. El estado de los cuerpos se conserva en una caché durante la sesión. La superficie usa parches locales y algunos cambios de escala aún se perciben.

## Versiones anteriores

**De la órbita a la calle · 0.1.23** · [Vídeo de 34,5 segundos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/urbano/viaje.mp4) · [Guía, capturas Android y pruebas](docs/ciudad-viva.md)

En **☰ → Ciudades → Modelos urbanos** busca São Paulo. Elige **Empezar en órbita** y separa los dedos para bajar, o prueba **Descenso automático**. Explora la plaza, la galería y una casa por dentro. Desde la avenida, activa la lluvia o un tornado. En **Aeropuertos** busca `LEMD` para visitar una pista de Barajas.

| Plaza | Galería | Vivienda | Canal | Pista | Tormenta |
| --- | --- | --- | --- | --- | --- |
| ![Iglesia](docs/capturas/urbano/plaza.png) | ![Escultura](docs/capturas/urbano/galeria.png) | ![Sala](docs/capturas/urbano/casa.png) | ![Lanchas](docs/capturas/urbano/canal.png) | ![Despegue](docs/capturas/urbano/pista.png) | ![Viento](docs/capturas/urbano/tornado.png) |

Fotogramas de Vulkan en Linux. Se usan coordenadas de localidades y datos de [16.355 pistas](docs/aeropuertos.md). Los barrios de estas vistas son interpretaciones procedurales. Las [rutinas de los habitantes invisibles](docs/vida.md) influyen en el tráfico y la demanda eléctrica durante la sesión.

**Día y noche · 0.1.22** · [Vídeo de 31,5 segundos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/ciclos/viaje.mp4) · [Cómo explorar y pruebas](docs/ciclos.md) · [Períodos y fuentes](docs/rotacion-datos.md)

Abre **☰ → Cielos → Atardecer y noche** para probar los cinco cielos nuevos. En **Sistema Solar → Luna desde la Tierra**, observa cómo cambia la iluminación de la misma cara a lo largo del mes. Elige **Controles → Día y noche** para recorrer un día solar medio del cuerpo seleccionado en un minuto de simulación.

| Parque | Altocúmulos | Farolas | Río | Avenida | Luna |
| --- | --- | --- | --- | --- | --- |
| ![Cielo rosado](docs/capturas/ciclos/parque.png) | ![Cielo azul y Luna](docs/capturas/ciclos/claro.png) | ![Luz del ocaso](docs/capturas/ciclos/farola.png) | ![Reflejos](docs/capturas/ciclos/rio.png) | ![Tráfico](docs/capturas/ciclos/avenida.png) | ![Luna](docs/capturas/ciclos/luna-045.png) |

Fotogramas del motor Vulkan en Linux. Las vistas del parque, las farolas, el río y la avenida son entornos generados en la Tierra.

**Ciudades de la Tierra** · [Vídeo de 36 segundos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/ciudades/viaje.mp4) · [Cobertura, capturas y pruebas](docs/ciudades.md)

Abre **☰ → Ciudades** y elige entre ocho vistas de fotogrametría de dron, tres barrios cartografiados y 7.292 localidades con arquitectura generada. Puedes pasar de la vista aérea a la calle y volver a la órbita. Los datos viajan en la APK.

| Berlín · dron | Flatiron · mapa | Calle simulada | Obra simulada |
| --- | --- | --- | --- |
| ![Neukölln](docs/capturas/ciudades/manzana.png) | ![Manhattan](docs/capturas/ciudades/flatiron.png) | ![Calzada](docs/capturas/ciudades/centro-calle.png) | ![Grúa](docs/capturas/ciudades/obras.png) |

Capturas de Vulkan en Linux. La cobertura de dron se limita a los lugares documentados. Los barrios y las localidades tienen distintos niveles de reconstrucción.

**Cielos planetarios** · [Ver el recorrido de 23 segundos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/cielos/viaje.mp4) · [Cámara, planetas y pruebas](docs/cielos.md)

Abre **☰ → Cielos**. Elige la hora violeta, la luz dorada sobre el mar o un frente de nubes sobre la pradera. Para probar la misma luz en otro planeta, ancla primero la cámara a ese mundo y vuelve a **Cielos**.

| Crepúsculo | Hora violeta | Nubes doradas | Frente de lluvia | Cúmulos |
| --- | --- | --- | --- | --- |
| ![Crepúsculo](docs/capturas/cielos/azul.png) | ![Hora violeta](docs/capturas/cielos/violeta.png) | ![Mar](docs/capturas/cielos/oro.png) | ![Frente](docs/capturas/cielos/frente.png) | ![Cúmulos](docs/capturas/cielos/cumulos.png) |

Vistas locales simuladas. Los fotogramas provienen del motor Vulkan en Linux.

**Mano de Dios, Pilares de la Creación y viaje al fondo de microondas** · [Ver el vídeo de 35 segundos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/cosmos/viaje.mp4) · [Galería, controles y pruebas](docs/viaje.md)

Abre **☰ → Catálogo celeste → Nebulosas, remanentes y cuásares**. La **Mano de Dios** de Chandra y los **Pilares de la Creación** de Webb tienen entradas independientes. Pulsa **Otra nebulosa procedural** para generar una variante. En **Atlas → Escalas del universo → Viaje al fondo de microondas**, separa los dedos para pasar de la Vía Láctea a la red cósmica y la última dispersión. Júntalos para volver.

| Mano de Dios | Pilares | Orión | Red cósmica | Fondo con lente artística |
| --- | --- | --- | --- | --- |
| ![Púlsar](docs/capturas/cosmos/hand.png) | ![M16](docs/capturas/cosmos/pillars.png) | ![M42](docs/capturas/cosmos/orion.png) | ![Filamentos](docs/capturas/cosmos/web.png) | ![Radiación primordial](docs/capturas/cosmos/cmb.png) |

Fotogramas del motor Vulkan en Linux. [Datos y estimaciones](docs/nubes-gigantes.md) · [Fuentes de la Mano de Dios](docs/mano.md) · [Microdetalle en superficies](docs/microdetalle.md)

**Cinco destinos del cielo profundo** · [Ver el recorrido de 20 segundos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/nebulosas/vuelo.mp4) · [Fuentes, pruebas y capturas de Android](docs/nebulosas.md)

Abre **☰ → Catálogo celeste → Nebulosas, remanentes y cuásares**. Arrastra para rodear cada objeto y pellizca para atravesar las capas de gas. El atlas ubica cada centro con datos astronómicos y reconstruye el volumen de forma ilustrativa.

| Reloj de Arena | Anillo del Sur | Cuásar 3C 273 | Pa 30 | Hélice |
| --- | --- | --- | --- | --- |
| ![MyCn 18](docs/capturas/nebulosas/1.png) | ![NGC 3132](docs/capturas/nebulosas/2.png) | ![Núcleo activo](docs/capturas/nebulosas/3.png) | ![Remanente](docs/capturas/nebulosas/4.png) | ![NGC 7293](docs/capturas/nebulosas/5.png) |

Fotogramas del motor Vulkan en Linux. El vídeo usa la cámara del simulador y se reproduce a 18 imágenes por segundo.

**Tierra dinámica y escalas del universo** · [Vídeo del motor Vulkan](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/tierra/tierra.mp4) · [Guía, pruebas y mediciones](docs/tierra.md) · [Fuentes y licencias](docs/sources.md)

Toca las tres líneas de la esquina inferior izquierda y abre **Tierra dinámica**. En **Terremoto y tsunami**, observa la retirada y el avance del mar alrededor de las rocas. En **Río, cascada y lago**, gira la cámara para ver la corriente desde arriba. La tormenta eléctrica contiene destellos.

| Tierra dinámica | Playa y oleaje | Río, cascada y lago | Red cósmica |
| --- | --- | --- | --- |
| ![Menú](docs/capturas/tierra/menu-land.png) | ![Costa](docs/capturas/tierra/menu-land-1.png) | ![Salto](docs/capturas/tierra/menu-land-2.png) | ![Filamentos](docs/capturas/tierra/menu-cosmos-4.png) |

Capturas del emulador Android. En **Atlas → Escalas del universo** puedes recorrer cinco distancias desde la Vía Láctea hasta el horizonte observable. Las regiones de relleno y la radiación primordial se generan en 3D. [Cómo distinguir las observaciones de los modelos](docs/cosmos.md).

**Atlas, relieve y clima** · [Vídeo de los fenómenos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/atlas/clima.mp4) · [Recorrido y capturas](docs/atlas.md)

En **Sistema Solar** elige la Tierra y abre **Controles → Horizonte u órbita**. En **Clima y mapas** puedes recorrer cuatro días de nubes de MODIS, ver vegetación y registros de fauna o visitar un fenómeno simulado. El ojo de la derecha activa la visión nocturna. En **Nuevos mundos** se generan sistemas por dirección. En **Laboratorio → Visitar fenómeno** se ensaya un evento según el cuerpo seleccionado. **Volver al atlas** recupera la posición y la época anteriores.

**Entrada atmosférica** · [Vídeo de Júpiter y Neptuno](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/gas.mp4) · [Gestos, modelo y pruebas](docs/gigantes.md)

Toca con tres dedos en el tercio izquierdo al abrir la aplicación. El asteroide se hunde en Júpiter y deja una estela de gas caliente. En el Sistema Solar puedes hacer el mismo gesto al seguir a Júpiter, Saturno, Urano o Neptuno.

| Aproximación | Destello | Estela | Dispersión |
| --- | --- | --- | --- |
| ![Roca](docs/capturas/gas/gas0.png) | ![Entrada](docs/capturas/gas/gas2.png) | ![Vapor](docs/capturas/gas/gas3.png) | ![Nubes](docs/capturas/gas/gas8.png) |

Capturas de la aplicación en el emulador Android.

**Rocas, mundos y estrellas** · [Ver los 70 segundos del recorrido](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/evolucion.mp4) · [Recorrido por los experimentos](docs/evolucion.md)

| Anillos de Saturno | Lluvia de meteoros | Acreción | Dos agujeros negros |
| --- | --- | --- | --- |
| ![Anillos](docs/capturas/evolucion/saturn-50.png) | ![Cráteres](docs/capturas/evolucion/rain-135.png) | ![Formación](docs/capturas/evolucion/collapse-3.png) | ![Binaria](docs/capturas/evolucion/inspiral-26.png) |

Fotogramas del motor Vulkan en Linux. Desde la disrupción de marea, desliza tres dedos seis veces a la derecha para la lluvia, ocho para la agregación y diez para la fusión de agujeros negros. Para descender a los anillos, ve al Sistema Solar, toca cinco veces con tres dedos en el centro y vuelve a tocar con tres dedos a la derecha.

**Impactos y luz** — [Vídeo de cuatro experimentos](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/impactos.mp4) · [Resultados y capturas de Android](docs/impactos.md)

Desde el agujero negro, desliza tres dedos a la derecha una vez para ver la órbita de hielo y fuego, dos para ver la supernova, tres para el asteroide y cinco para el choque entre planetas. Cada deslizamiento cambia una escena. Toca el ojo de la esquina inferior derecha para explorar el lado oscuro.

| Hielo | Asteroide | Material fundido | Nebulosa |
| --- | --- | --- | --- |
| ![Hielo](docs/capturas/impactos/hielo.png) | ![Choque](docs/capturas/impactos/asteroide.png) | ![Grietas](docs/capturas/impactos/lava.png) | ![Gas](docs/capturas/impactos/nebulosa.png) |

Fotogramas del motor nativo en Linux a 432 × 768. Los experimentos usan condiciones iniciales sintéticas y conservan el atlas científico por separado.

**Formación planetaria · 0.1.3** — Desliza cuatro dedos hacia arriba para ver cómo se enciende la estrella y se forma la espiral. [Vídeo del motor Vulkan](https://raw.githubusercontent.com/osorio-ctrl/spacetime/main/docs/capturas/formation.mp4) · [Capturas y comparación con la referencia](docs/formacion.md)

En **☰ → Gravedad y estrellas → Disrupción de marea** se abre el encuentro a pantalla completa. Puedes seguir la estrella hasta que el campo de marea la disperse, alejarte con la cámara o cambiar de escena. La navegación y el catálogo base funcionan sin conexión. El icono es una interpretación artística de Sagitario A*.

<table>
<tr><td><img src="docs/capturas/encuentro.png" alt="Estrella en aproximación al agujero negro"></td><td><img src="docs/capturas/marea.png" alt="Corriente de gas desprendida de la estrella"></td><td><img src="docs/capturas/tierra.png" alt="Tierra con el mapa Blue Marble"></td><td><img src="docs/capturas/via-lactea.png" alt="Reconstrucción visual de la Vía Láctea"></td></tr>
</table>

Estas imágenes se generaron con el motor nativo en Linux y los shaders y datos de la APK, a 540 × 960. [Capturas de Android 11, gestos y prueba del instalador](docs/tests/android.md) · [Galería y protocolo de captura](docs/validacion.md). No se han medido los objetivos de FPS ni la estabilidad térmica en un Samsung Galaxy S25 FE.

## Atajos gestuales opcionales

1. Abre **☰ → Disrupción de marea**. Deja transcurrir unos segundos para ver cómo se extiende la corriente de gas. Mantén dos dedos quietos algo más de medio segundo para ocultar o recuperar la cuadrícula.
2. Desliza tres dedos hacia la izquierda para ir al Sistema Solar. Toca una vez con tres dedos para acercarte a la Tierra. Repite el toque para visitar la Luna. Arrastra un dedo para girar alrededor del objetivo.
3. Otro deslizamiento de tres dedos hacia la izquierda abre la Vía Láctea. Un toque con tres dedos lleva a Sagitario A*. Los toques siguientes recorren otros objetos del atlas.
4. Para volar libremente, toca dos veces un espacio sin objetos. Usa el pellizco, el giro y el desplazamiento con dos dedos.

## Referencia de gestos

| Gesto | Acción |
| --- | --- |
| Arrastrar un dedo | Mirar alrededor en vuelo libre o rotar en torno al anclaje |
| Desplazar dos dedos en paralelo | Trasladarse en el plano de la cámara y liberar el anclaje |
| Separar o juntar dos dedos | Acercarse o alejarse |
| Girar dos dedos | Girar la cámara sobre el eje de visión |
| Doble toque sobre un cuerpo | Seleccionarlo por rayo, seguirlo y acercarse |
| Doble toque en el vacío | Soltar el objetivo |
| Mantener dos dedos quietos 560 ms | Mostrar u ocultar la malla |
| Deslizar tres dedos a izquierda o derecha | Ir a la escena siguiente o anterior |
| Deslizar tres dedos arriba o abajo | Acelerar o ralentizar el tiempo |
| Tocar con tres dedos | Visitar el siguiente destino del sistema o del atlas. En los experimentos, reiniciar |
| Tocar con tres dedos en un impacto | Reiniciar más lento a la izquierda o más rápido a la derecha |
| Tocar el ojo con luna | Activar o desactivar la visión nocturna |
| Tocar con cuatro dedos | Pausar o continuar |
| Deslizar cuatro dedos arriba o abajo | Abrir la formación planetaria o volver a la disrupción de marea |
| Deslizar cuatro dedos en horizontal | Girar visualmente la superficie del objeto anclado |

## Escenas y procedencia

| Identificador interno | Escena | Modelo |
| --- | --- | --- |
| 0 | Disrupción de marea | Encuentro físico local, gas en GPU y lente gravitacional aproximada |
| 1 | Sistema Solar | DE440s y Horizons, mosaicos de la Tierra y la Luna, polvo ilustrativo |
| 2 | Atlas | Gaia DR3, SDSS DR18, NASA Exoplanet Archive y objetos de referencia. Estructuras de gas y morfología galáctica ilustrativas |
| 3 | Disco protoplanetario | Acreción de cuerpos en órbita |
| 4 | Choque de estrellas | Colisión, remanente y eyección experimental |
| 5 | Colapso gravitacional | Agregados con atracción y acreción |
| 6 | Impacto planetario | Colisión oblicua, lava y fragmentación en órbita estelar |
| 7 | Encuentro galáctico | Dos sistemas ligados y trazadores en movimiento |
| 8 | Impacto de asteroide | Retroceso y fragmentos ligados o libres |
| 9 | Supernova | Explosión a los 3 segundos, remanente compacto y nebulosa |
| 10 | Hielo y fuego | Órbita excéntrica con irradiación y temperatura variables |
| 11 | Lluvia de meteoros | Calentamiento localizado y memoria de cráteres |
| 12 | Planeta resistente | Respuesta del material a la energía depositada |
| 13 | Agregación | Fusión por contacto y redondeo por presión |
| 14 | Binaria | Trasvase de masa con dos planetas exteriores |
| 15 | Agujeros negros | Inspiral y fusión aproximadas con plasma y chorros |
| 16 | Púlsar | Haz giratorio de una estrella de neutrones |
| 17 | Sistema triple | Estrellas roja, amarilla y azul, dos planetas |
| 18 | Nova | Ignición de la capa acretada por una enana blanca |
| 19 | Gigante gaseoso | Núcleo rocoso y captura de gas |
| 20 | Enana roja | Acreción protoestelar y umbral ilustrativo de fusión |
| 21 | Entrada atmosférica | Ablación, iluminación del gas, ocultación y estela térmica |

La formación planetaria se reinicia cada 32 segundos simulados. Los modos 6, 8, 10, 11 y 12 continúan sin reinicio automático de la órbita. La agregación dura 23 segundos, los sistemas múltiples 30 y los experimentos de captura de gas 24. La entrada atmosférica dura 14 segundos. Los demás experimentos duran 18 segundos. Los experimentos se pueden abrir desde el atlas y conservan el catálogo original. Las efemérides comienzan el 1 de enero de 2026 TDB. El recorrido del Sistema Solar sigue Tierra, Luna, Marte, Júpiter, Saturno, Urano, Neptuno, Mercurio, Venus y Sol. La Tierra, Marte y la Luna usan elevaciones medidas y detalle ilustrativo. Los demás relieves son simulados. La escala física se conserva en el atlas para los cuerpos con radio conocido. Los puntos de luz, halos, malla y símbolos de fuentes distantes se amplifican para hacerlos visibles.

**Datos de uso no comercial.** La selección de Gaia está sujeta a CC BY-NC 3.0 IGO de ESA. Consulte [fuentes, atribuciones y licencias](docs/sources.md) antes de redistribuir el paquete. La [documentación del motor](docs/vulkan.md) identifica la licencia MIT de Vulkan Memory Allocator. No se incluyen credenciales ni claves de firma.

## Compilar y verificar

Con JDK 17, SDK 35, NDK 27.2.12479018 y CMake 3.22.1, desde el directorio del repositorio se puede ejecutar lo siguiente.

```bash
tools/build_android.sh debug
tools/test_cpu.sh
./gradlew :app:testDebugUnitTest
```

La APK inicial 0.1.1 está en [dist/Spacetime.apk](dist/Spacetime.apk?raw=1). El enlace de cabecera entrega la versión más reciente de la rama `updates`. Para instalarla, Android puede solicitar permiso para la fuente del archivo. La instalación y las actualizaciones usan el instalador del sistema. Cada envío a `main` activa [Android ARM64](https://github.com/osorio-ctrl/spacetime/actions/workflows/android.yml). Una vez superadas las pruebas y verificada la firma, GitHub Actions publica una nueva APK. Al volver al primer plano, la app consulta el canal con un límite de una consulta correcta por hora durante el mismo proceso.

- [Compilación, firma y medición en Android](docs/compilacion.md)
- [Distribución continua y controles del actualizador](docs/actualizaciones.md)
- [Arquitectura, navegación y herramientas evaluadas](docs/diseno.md)
- [Pipeline científico y licencias](docs/sources.md) · [Referencias del atlas](docs/atlas-references.md)
- [Renderizador y mediciones Vulkan](docs/vulkan.md) · [Gravitación y cámara](docs/physics.md) · [Gas y partículas](docs/particles.md)
- [Ensayos, capturas y trabajo pendiente](docs/validacion.md)
