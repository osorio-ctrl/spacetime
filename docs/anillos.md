# Anillos de los gigantes

En el Sistema Solar, la fracción de muestras GPU dedicada al anillo activo crece conforme la cámara se acerca. Entre 18 y 8 radios del planeta la selección pasa de cero a un máximo nominal del 91 %. El resto mantiene el polvo de los cinturones heliocéntricos. Cada identificador conserva su criterio de selección. Hay un fundido breve al cambiar de población.

## Geometría y órbitas

`shaders/rings.glsl` define los polos de giro en la base eclíptica de la aplicación y las bandas radiales relativas al radio medio de cada cuerpo. Se distinguen las zonas principales de Saturno, incluidas las divisiones de Cassini y Encke. También se representan las bandas débiles de Júpiter, Urano y Neptuno. Los perfiles de opacidad, las ondulaciones finas y la distribución de los granos son ilustrativos. Varias bandas estrechas se ensanchan para resultar visibles en pantalla.

`shaders/ringdust.glsl` inicializa órbitas circulares levemente inclinadas a partir de la masa del planeta, con velocidad angular igual a la raíz cuadrada de GM dividido por el cubo del radio. Integra por Velocity Verlet en radios del planeta y segundos simulados. Al campo central suma la diferencia de aceleración entre la muestra y el planeta debida al Sol y las lunas cercanas disponibles. Mantiene esta perturbación constante durante los subpasos de un fotograma, de hasta 45 segundos simulados por paso. Las aproximaciones orbitales de las lunas se detallan en [Pastoras](pastoras.md).

Al entrar en el entorno, cambiar de gigante o saltar más de 640 segundos simulados en un fotograma, se reconstruyen las órbitas a partir de la época. Se pierde el historial de perturbaciones en esos saltos. Las muestras carecen de masa y no se simulan colisiones entre ellas, autogravedad, achatamiento planetario ni evolución secular del anillo.

## Apariencia y límites

El renderizador interpola entre polvo de perfil gaussiano y agregados facetados según su radio proyectado. Cada agregado se dibuja en un cuadrilátero orientado hacia el observador con recortes irregulares, relieve procedural y rotación. La luz se atenúa dentro de la sombra del planeta. La proyección descarta los centros ocultos por el planeta activo. La mezcla es aditiva y puede transparentar el fondo al superponerse varios bloques. El tamaño de los agregados está exagerado para visualizar conjuntos de material no resueltos. Las posiciones de granos individuales no se han observado.

Los fragmentos calientes de las escenas de colisión usan también estos perfiles. En las escenas 11 y 12 el calor local modula el brillo y la velocidad de salida, y la extensión de la fuente depende del radio del cráter.

## Verificación

Una prueba aislada en Linux con Vulkan por software, llvmpipe y validación de Vulkan utilizó 32 768 muestras, proximidad máxima y las masas y radios del catálogo. En cada gigante se asignaron 29 799 muestras a los anillos. La lectura del búfer antes y después de un paso de 4 segundos simulados mostró movimiento orbital y valores finitos. La variación radial relativa máxima quedó por debajo de 6 × 10⁻⁸ en ese paso. La prueba no mide estabilidad secular ni rendimiento en Android.

Como referencia para los radios y los nombres de los anillos se puede consultar el [PDS Ring-Moon Systems Node](https://pds-rings.seti.org/). La convención de polos sigue las orientaciones aproximadas J2000 de la [IAU](https://doi.org/10.1007/s10569-017-9805-5), transformadas al sistema de ejes del catálogo. El polo de Urano se invierte para definir el sentido orbital mediante la regla de la mano derecha.
