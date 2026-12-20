# Cinco regiones del atlas

`native/nebula_catalog.hpp` guarda centros de referencia, distancias y radios de encuadre en pársecs. La ascensión recta y la declinación son ecuatoriales J2000 en grados. El radio describe la región que se explora en el modelo y depende de qué parte de la emisión se quiera mostrar. Las nebulosas carecen de un borde único en todas las longitudes de onda.

| Tipo | Objeto | AR | Dec | Distancia (pc) | Radio (pc) |
| --- | --- | ---: | ---: | ---: | ---: |
| 30 | MyCn 18 · Reloj de Arena | 204.89454167 | −67.38083056 | 2 500 | 0.11 |
| 31 | NGC 3132 · Anillo del Sur | 151.75738650 | −40.43642730 | 754 | 0.20 |
| 32 | 3C 273 · núcleo activo | 187.27791540 | +2.052388333 | 677 300 683 | 0.80 |
| 33 | Pa 30 · remanente de supernova | 13.29666667 | +67.50066667 | 2 300 | 1.10 |
| 34 | NGC 7293 · Hélice | 337.410586 | −20.837122 | 200 | 0.60 |

## Criterios y fuentes

- **MyCn 18.** [NASA y ESA, Hubble](https://science.nasa.gov/asset/hubble/planetary-nebula-mycn18-an-hourglass-pattern-around-a-dying-star/) dan el centro y una distancia redondeada de 2 500 pc. El diámetro elegido corresponde a unos 18″ y encuadra los lóbulos principales dentro del campo de 28″ de las [observaciones infrarrojas de VLT/NACO](https://arxiv.org/abs/1408.4030). El centro de la estructura y la estrella pueden diferir.
- **NGC 3132.** Se usa la dirección de [NASA/IPAC NED](https://ned.ipac.caltech.edu/srs/ObjectLookup?name=NGC%203132) y la distancia geométrica de la compañera brillante según Gaia DR3, 754 pc con incertidumbre de +18 y −15 pc, adoptada por [De Marco et al.](https://www.nature.com/articles/s41550-022-01845-2) y [estudios posteriores](https://arxiv.org/abs/2503.20640). El diámetro de 109″ se aproxima al eje mayor de la región de 1′ × 2′ estudiada con [MUSE](https://arxiv.org/abs/2507.08079).
- **3C 273.** [NED](https://ned.ipac.caltech.edu/srs/ObjectLookup?name=3C%20273) proporciona dirección y corrimiento al rojo heliocéntrico z = 0.158338994. Se estima la distancia comóvil radial como `(c/H₀) ∫₀ᶻ [0.315 (1+t)³ + 0.685]⁻¹ᐟ² dt`, con 64 intervalos de punto medio, c = 299 792.458 km/s y H₀ = 67.4 km/s/Mpc en un modelo plano basado en [Planck 2018](https://doi.org/10.1051/0004-6361/201833910). El resultado físico es aproximadamente 677 Mpc. Los dígitos adicionales permiten reproducir la posición numérica. [GRAVITY](https://arxiv.org/abs/1811.11195) estima una masa central de (2.6 ± 1.1) × 10⁸ masas solares. El radio local de 0.8 pc es una decisión de encuadre para visualizar el gas y el inicio de los chorros. El chorro a gran escala y la galaxia anfitriona quedan fuera. La morfología de un núcleo activo por sí sola no permite identificar un cuásar concreto.
- **Pa 30.** Las coordenadas proceden de [Chandra, NASA](https://chandra.harvard.edu/photo/2024/snr1181/). [Ritter et al.](https://arxiv.org/abs/2105.12384) usan 2.30 ± 0.14 kpc y obtienen 2.2 ± 0.4 pc de diámetro para la emisión a mayor velocidad. El radio sigue esta componente rápida. La emisión más lenta alcanza aproximadamente el doble de esa extensión.
- **NGC 7293.** Se combinan la posición de [NED](https://ned.ipac.caltech.edu/srs/ObjectLookup?name=NGC%207293) y la distancia de unos 650 años luz de [NASA, Webb](https://science.nasa.gov/asset/webb/helix-nebula-nircam/). [ESO, VISTA](https://www.eso.org/public/news/eso1205/) describe un anillo principal de unos dos años luz de diámetro y material mucho más extendido. Los 0.6 pc de radio incluyen el anillo y parte del halo.

Pa 30 y la Hélice son analogías visuales para las referencias cuarta y quinta. La correspondencia de esas imágenes con los objetos concretos sigue sin confirmar. La selección tampoco implica que el núcleo de la tercera referencia sea 3C 273.

## Coordenadas y procedencia

Para distancia D, ascensión recta α y declinación δ, se parte de `(x,y,z) = D (cos δ cos α, cos δ sin α, sin δ)`. Como en `tools/catalog.py`, se rota con oblicuidad ε = 23.439291111° al sistema eclíptico de la aplicación, con Y hacia el norte eclíptico. El resultado es `(x, z cos ε − y sin ε, −y cos ε − z sin ε)`. Las coordenadas se calculan en doble precisión.

Las cinco entradas llevan `Provenance::Estimated` porque combinan posiciones catalogadas, distancias inferidas y radios de encuadre. Una masa de cero indica que no se ha asignado masa al conjunto. El catálogo no codifica velocidades ni la distribución observada tridimensional del gas. La forma, el color y la animación son interpretaciones procedurales. Esta ampliación utiliza valores numéricos publicados y no redistribuye imágenes de observatorios.

Se reconoce el uso de NASA/IPAC Extragalactic Database (NED), operada por el California Institute of Technology bajo contrato con la NASA, y de resultados de la misión [Gaia de ESA](https://www.cosmos.esa.int/gaia), procesados por el consorcio DPAC.
