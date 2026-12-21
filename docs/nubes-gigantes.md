# Siete regiones de gas y polvo

Las entradas 35 a 41 de [nebula_catalog.hpp](../native/nebula_catalog.hpp) prolongan el [catálogo de regiones](objetos-nebulosos.md). Las posiciones de la tabla son ecuatoriales J2000. El código las transforma al mismo sistema eclíptico que `tools/catalog.py`, con el Sol en el origen, Y hacia el norte eclíptico y precisión doble.

| Tipo | Región | AR (°) | Dec (°) | Distancia (pc) | Radio de encuadre (pc) | Diámetro aparente del modelo |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 35 | Pilares de la Creación · detalle de M16 | 274.70070833 | −13.80723056 | 2 000 | 1.20 | 4.13′ |
| 36 | Orión · M42 | 83.8221 | −5.3911 | 414 | 3.70 | 1.02° |
| 37 | Barnard 86 · nube oscura | 270.74220833 | −27.86809167 | 1 840 | 1.35 | 5.04′ |
| 38 | Carina · zona interior de NGC 3372 | 161.2855308 | −59.8667081 | 2 300 | 15 | 0.75° |
| 39 | Laguna · M8 | 270.9219388 | −24.38016663 | 1 300 | 8.5 | 0.75° |
| 40 | Roseta · entorno de NGC 2244 | 97.98149146 | +4.942944483 | 1 500 | 20 | 1.53° |
| 41 | Tarántula · zona interior de 30 Doradus | 84.67648916 | −69.10090003 | 49 600 | 52 | 7.21′ |

El diámetro angular de encuadre se obtiene con `2 atan(radio / distancia)`. Se usa 1 pc ≈ 3.26156 años luz. La extensión de la emisión varía con la banda y la sensibilidad del instrumento. Los radios recortan regiones para exploración y pueden excluir el gas más tenue. La precisión decimal identifica la dirección elegida y no expresa la incertidumbre en el centro físico.

## Cómo se eligieron los centros y las escalas

**Pilares de la Creación.** La [ficha de Webb/NIRCam](https://science.nasa.gov/asset/webb/pillars-of-creation-nircam-image/) sitúa el campo en 18 h 18 min 48.17 s, −13° 48′ 26.03″, a 2 000 pc. Sus ocho años luz de ancho equivalen a un radio de 1.23 pc. La [ficha de Hubble para M16](https://science.nasa.gov/mission/hubble/science/explore-the-night-sky/hubble-messier-catalog/messier-16/) distingue los pilares de cuatro a cinco años luz de altura del conjunto de la nebulosa del Águila de unos 70 × 55 años luz.

**Orión.** Se conserva la misma posición y escala de M42 en `LANDMARKS`. El centro coincide aproximadamente con el [campo de VISTA/ESO](https://www.eso.org/public/images/eso1006a/). [Menten et al.](https://arxiv.org/abs/0709.0485) determinaron una distancia al cúmulo de 414 ± 7 pc por paralaje trigonométrica. El diámetro de alrededor de un grado descrito por [NOIRLab](https://noirlab.edu/public/news/noirlab2424/) equivale a unos 7.2 pc a esa distancia. Las dos entradas de M42 describen el mismo objeto.

**Barnard 86.** La dirección es el centro del [campo de ESO/WFI](https://www.eso.org/public/images/eso1307a/). Los [6 000 años luz propuestos por ESO](https://www.eso.org/public/news/eso1307/) dan 1 840 pc. **La distancia es especialmente incierta.** Esa hipótesis vincula la nube a NGC 6520. [Un análisis de velocidades radiales](https://arxiv.org/abs/1310.7227) cuestiona la asociación. Se eligió una ventana de unos 5′ para la silueta oscura. La extensión molecular completa es mayor. [Carraro et al.](https://arxiv.org/abs/astro-ph/0504439) infieren un radio efectivo de 5.36 ± 0.56 pc en CO bajo el supuesto de una distancia de 2 kpc. La profundidad y el radio del recorte son estimaciones visuales.

**Carina.** Centro de [NGC 3372 en NED](https://ned.ipac.caltech.edu/srs/ObjectLookup?name=NGC%203372) y distancia de [NASA y ESA, Hubble](https://science.nasa.gov/asset/hubble/carina-nebula/). El recorte interior de unos 98 años luz queda entre el ancho de la [panorámica de Hubble](https://science.nasa.gov/mission/hubble/science/explore-the-night-sky/hubble-caldwell-catalog/caldwell-92/) de 50 años luz y el [campo de Chandra](https://chandra.harvard.edu/photo/2011/carina/) de 148 años luz. El [complejo completo observado por VISTA](https://www.eso.org/public/news/eso1828/) supera los 300 años luz.

**Laguna.** Se usa el centro de [M8 en NED](https://ned.ipac.caltech.edu/srs/ObjectLookup?name=M8). La distancia redondea los 1 326 pc del estudio [Gaia-ESO del cúmulo NGC 6530](https://arxiv.org/abs/1903.12176). El radio de 8.5 pc encuadra la parte interior de la región de hidrógeno ionizado de aproximadamente 10 pc de radio descrita por [Tothill et al., sección 2.1](https://arxiv.org/abs/0809.3380).

**Roseta.** El centro sigue al cúmulo [NGC 2244 en NED](https://ned.ipac.caltech.edu/srs/ObjectLookup?name=NGC%202244). Se redondea la distancia de 1 489 ± 37 pc obtenida para toda la región en [el estudio de su población estelar con Gaia](https://arxiv.org/abs/2209.13302). Se adopta el diámetro físico aproximado de 130 años luz de [NOIRLab/DECam](https://noirlab.edu/public/news/noirlab2424/), equivalente a 39.9 pc. Con la distancia adoptada, el encuadre resulta algo más amplio que los 1.3° citados en esa misma ficha.

**Tarántula.** Se sitúa la región [30 Doradus de NED](https://ned.ipac.caltech.edu/srs/ObjectLookup?name=30%20Doradus) en la Gran Nube de Magallanes. Se conserva la distancia de esta galaxia en el atlas, redondeada de los 49.59 kpc determinados con [binarias eclipsantes](https://arxiv.org/abs/1903.08096). Se omite el desplazamiento en profundidad respecto del centro galáctico. El [mosaico de Webb/NIRCam](https://science.nasa.gov/asset/webb/tarantula-nebula-nircam-image/) abarca 7.24′, que a esa distancia dan un radio de 52.2 pc.

## Límites y atribución

Las siete entradas llevan `Provenance::Estimated`. Combinan direcciones documentadas, distancias adoptadas y escalas de encuadre. El valor de masa cero indica ausencia de una masa asignada al volumen. El catálogo no aporta medidas de velocidad ni una reconstrucción tomográfica. La geometría interior, la densidad del gas, la iluminación y los movimientos visuales se generan de forma procedural.

Se reconoce el uso de NASA/IPAC Extragalactic Database (NED), operada por Caltech bajo contrato con NASA, y de resultados publicados de la misión Gaia de ESA y su consorcio de procesamiento DPAC. Esta ampliación incorpora valores numéricos y referencias bibliográficas. Las imágenes de los observatorios enlazadas aquí permanecen en sus sitios de origen.
