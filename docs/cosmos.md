# Del disco galáctico a la última dispersión

El atlas del modo 2 superpone posiciones de catálogo y una interpretación tridimensional de las zonas entre ellas. La distancia al observador se expresa en pársecs y en la vista cosmológica se interpreta como distancia comóvil. El zoom desplaza la cámara. La simulación no resuelve la evolución temporal del factor de escala, la formación de estructura ni el transporte relativista de la luz.

| Distancia de referencia | Qué representa la imagen |
| --- | --- |
| 50 kpc | Plano de la Vía Láctea, bulbo luminoso, polvo y estrellas en cuatro brazos modelados. |
| 1,48 Mpc | Grupo Local con halos en las posiciones de galaxias del atlas y galaxias de fondo sintéticas. |
| 52 Mpc | Entorno de Virgo, nudos y vacíos de una red procedural. |
| 2,1 Gpc | Red de gran escala y muestra espectroscópica. La huella del sondeo puede apreciarse por su cobertura angular parcial. |
| 14 Gpc | Vista en falso color de un volumen que ilustra la última dispersión de los fotones del fondo cósmico de microondas (CMB). |

## Datos y modelos

Las coordenadas de estrellas y fuentes extragalácticas del búfer de catálogo se mantienen separadas de las partículas de relleno. Estas últimas no tienen identificador de catálogo. El brillo aparente, la exposición y el tamaño angular mínimo se ajustan con fines de visualización. La posición y orientación generales de la Vía Láctea sirven para colocar los brazos logarítmicos y el polvo. Las estrellas de esos brazos, las galaxias de relleno, los colores y los filamentos son ilustrativos. La forma y la densidad de esta red no permiten inferir la existencia de una estructura observada. La reducción de brillo de los conos de sondeo evita que saturen al proyectarse sobre pocos píxeles.

En el universo temprano, los fotones se dispersaban con frecuencia en electrones libres. Cuando se formaron átomos neutros, disminuyó la densidad de electrones libres y los fotones pudieron propagarse a grandes distancias. La expansión desplazó esta radiación hasta la banda de microondas. La capa del visor se centra en el origen del atlas a unos 13,88 Gpc, una aproximación a la distancia comóvil a la última dispersión para un observador terrestre. Es una sección del pasado observable desde aquí. La trayectoria virtual de la cámara permite atravesarla. No representa una pared física ni un límite del espacio.

El shader integra una función gaussiana de visibilidad en una banda entre 0,982 y 1,018 veces ese radio. El espesor está exagerado para percibir el paso a través del volumen. Tres escalas de ruido espacial modulan el contraste entre azul frío y ámbar cálido. Los colores son cualitativos. La capa se genera sin textura y carece de calibración en microkelvin, espectro angular observado o medidas de Planck o WMAP. La emisión de las estrellas se calcula por separado.

Como referencia física se puede consultar [Planck 2018, parámetros cosmológicos, tabla 2](https://arxiv.org/abs/1807.06209) y la [descripción del CMB de la ESA](https://www.esa.int/Science_Exploration/Space_Science/Planck/Planck_reveals_an_almost_perfect_Universe).

## Coste y continuidad

- `shaders/cosmos.glsl` comparte un campo de ondas entre el pase de cómputo y el integrador de volumen. Las intersecciones de dos superficies de nivel trazan los filamentos. Un tercer campo modula los nudos. Cada partícula se acerca a la intersección con uno o cuatro pasos amortiguados de mínimos cuadrados.
- Seis niveles espaciales tienen un radio base de 1,86 Mpc y una razón de 5,5. El renderizador mezcla como máximo dos niveles contiguos. Las posiciones permanecen fijas en cada nivel. La semilla de cada partícula determina cuándo pierde intensidad, cambia de nivel y reaparece. El procedimiento mantiene acotado el número de instancias y permite volver a la misma vista al invertir el zoom. Las subestructuras de niveles distintos no están asociadas objeto a objeto.
- Se integran 10, 15 o 20 segmentos por nivel de la red según la calidad. La capa de fondo utiliza de 3 a 5 muestras por tramo de intersección. Los rayos que no cruzan el volumen se descartan. El modelo atenúa frecuencias por debajo de la resolución angular del píxel.
- Los trazadores resueltos usan un perfil elíptico con brazos y bulbo en `particles.frag`. A gran distancia un trazador puede representar una asociación completa. Las fuentes pequeñas utilizan un perfil gaussiano. El modelo deja de generar trazadores al alcanzar 13,9 Gpc.
