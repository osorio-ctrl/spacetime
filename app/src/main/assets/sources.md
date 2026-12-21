# Catálogo offline, procedencia y límites

El paquete incluye datos de **Gaia DR3 de ESA y DPAC bajo CC BY-NC 3.0 IGO**. Su uso está sujeto a atribución y a la condición de uso no comercial. Para distribuirlo con fines comerciales hay que resolver los permisos de esos datos. Las licencias del código no amplían los derechos sobre los datos. Las instituciones citadas no patrocinan la aplicación.

## Capas ambientales

- **Relieve y océanos.** NOAA National Geophysical Data Center (2006), [2-minute Gridded Global Relief Data (ETOPO2) v2](https://doi.org/10.7289/V5J1012Q), NOAA National Centers for Environmental Information. Consultado el 20 de diciembre de 2026. Se prepararon el campo de alturas y la máscara de océanos con CesiumJS. La malla no garantiza precisión local ni distingue todas las depresiones continentales del mar.
- **Himalaya y Big Sur.** NASA JPL (2013), [NASA Shuttle Radar Topography Mission Global 1 arc second V003](https://doi.org/10.5067/MEaSUREs/SRTM/SRTMGL1.003), NASA LP DAAC. Datos de NASA, USGS y JPL-Caltech obtenidos del [archivo STEP de ESA](https://step.esa.int/auxdata/dem/SRTMGL1/). Las teselas N27E086 y N36W122 se promediaron a 512 × 512 muestras cada una, en metros sobre el geoide EGM96. La versión 3 rellena huecos con datos auxiliares. Se aplica la [política de uso de datos de NASA Earthdata](https://earthdata.nasa.gov/earth-observation-data/data-use-policy).
- **Meteorología.** Kanamitsu et al. (2002), [NCEP–DOE AMIP-II Reanalysis (R-2)](https://psl.noaa.gov/data/gridded/data.ncep.reanalysis2.html), Bulletin of the American Meteorological Society, 83, 1631–1643. El promedio del 20 al 23 de marzo de 2024 contiene temperatura a 2 m, viento a 10 m y humedad relativa calculada a 2 m a partir de temperatura, humedad específica y presión. Los [metadatos de NOAA](https://psl.noaa.gov/cgi-bin/mddb2/mddb2.py?action=getDataset&datasetID=30) no imponen restricciones de uso. Rige la [política de dominio público de NOAA PSL](https://psl.noaa.gov/data/help/). El mapa procesado es una transformación de SPACETIME y carece de carácter oficial.
- **Luna y Marte.** NASA LRO LOLA, Ernie Wright (USRA), Noah Petro (NASA/GSFC) y equipo LOLA, CGI Moon Kit 4720. NASA Mars Global Surveyor, David E. Smith y equipo MOLA, [PDS MGS-M-MOLA-5-MEGDR-L3-V1.0](https://pds-geosciences.wustl.edu/mgs/mgs-m-mola-5-megdr-l3-v1/mgsl_300x/meg016/).
- **Nubosidad y vegetación.** NASA Earth Observatory, Blue Marble, imagen de nubes de Reto Stöckli y Robert Simmon con apoyo del equipo MODIS. NASA GIBS, MODIS Terra, NDVI mensual de 2024 y fracción diurna de nubes del 20 al 23 de marzo de 2024. La luminosidad de Blue Marble y la fracción de cobertura de MODIS son magnitudes distintas.
- **Fauna.** [GBIF](https://www.gbif.org/), observaciones humanas de Animalia de 2024 con licencia [CC0 1.0 por registro](https://creativecommons.org/publicdomain/zero/1.0/). Se conservaron únicamente recuentos agregados, incluidos datos de Artportalen, iNaturalist, Bird Ringing Centre in Sweden, ornitho.cat y ArtenFinder. El resultado depende del esfuerzo de observación y no permite estimar poblaciones.
- **Modelos visuales.** La división en ocho regiones para la deriva continental, los sistemas virtuales y la representación volumétrica de la última dispersión son ilustrativos. El atlas utiliza parámetros cosmológicos para estimar distancias y no incluye un mapa observado de temperaturas del fondo de microondas.

> Data/image provided by the NOAA Physical Sciences Laboratory, Boulder, Colorado, USA, from their website at https://psl.noaa.gov/.

> We acknowledge the use of imagery provided by services from NASA's Global Imagery Browse Services (GIBS), part of NASA's Earth Science Data and Information System (ESDIS).

[Fuentes, licencias y procedimientos reproducibles en el repositorio](https://github.com/osorio-ctrl/spacetime/blob/main/docs/sources.md).

## Reconstrucción

Los archivos de datos ya están incluidos en `app/src/main/assets`. El renderizado funciona sin consultar servicios científicos remotos. Para actualizar los subconjuntos desde el directorio del repositorio, usar Python 3.11 o posterior y una carpeta de caché vacía.

```sh
python3 -m venv build/astro
build/astro/bin/python -m pip install -r tools/catalog-requirements.txt
build/astro/bin/python tools/catalog.py --cache build/catalog-input
build/astro/bin/python tools/catalog.py --cache build/catalog-input --offline
```

El último comando reproduce el procesamiento con los originales descargados. El programa respeta los archivos de caché existentes. El manifiesto `docs/catalog.json` registra URL, consulta y SHA-256 de cada entrada. Las consultas en vivo pueden cambiar según la revisión de los catálogos, las cabeceras que añade Horizons y la selección truncada de cuásares. La versión de referencia para reproducir la APK está en los binarios del repositorio. No se han copiado los catálogos íntegros.

### Marcos de referencia y unidades

- Se usa un sistema diestro con X hacia el equinoccio de J2000, Y hacia el norte eclíptico y Z opuesto al eje eclíptico convencional de longitud 90°. Se aplica la oblicuidad de 23,439291111° a los datos ecuatoriales.
- El Sistema Solar se expresa en UA heliocéntricas. El origen de días es JD 2461041,5 TDB, el 1 de enero de 2026. En el atlas la unidad es el pársec y se desprecia la separación entre el Sol y el baricentro del Sistema Solar. Las masas se dan en kg y las velocidades de las efemérides en UA/día.
- `catalog.bin` contiene una cabecera SPC1, una longitud de 32 bits y un flujo zlib. En orden little-endian siguen las efemérides, los cuerpos de referencia, los sistemas exoplanetarios, los identificadores, los puntos GPU y la astrometría de Gaia. `orbits.bin` añade elementos orbitales con nombre, versión y recuento. Ausencias en la tabla astrométrica y en los elementos opcionales se codifican con NaN. Los cuerpos sin masa conocida usan cero para indicar ausencia.
- En CPU se evalúan los cuerpos principales en doble precisión. Los puntos de catálogo secundarios se proyectan una vez a float32. Dos octrees separados aceleran la selección angular de estrellas y objetos de gran escala. La versión base descomprime el catálogo completo en memoria. Los puntos no sirven para resolver distancias de detalle a una superficie.

## Datos científicos

### NASA/JPL y efemérides

[DE440s](https://ssd.jpl.nasa.gov/ftp/eph/planets/bsp/de440s.bsp), Park et al. (2021), *The JPL Planetary and Lunar Ephemerides DE440 and DE441*, [doi:10.3847/1538-3881/abd414](https://doi.org/10.3847/1538-3881/abd414). Se extraen de los segmentos SPK los polinomios de Chebyshev necesarios para el intervalo 2000–2051 y se evalúan con su derivada. Se resta la posición del Sol. Se resuelven Tierra y Luna con respecto al baricentro Tierra-Luna. Para Marte, los gigantes y Plutón se emplea el baricentro de cada sistema como aproximación al centro del planeta. Se usa [jplephem](https://pypi.org/project/jplephem/) durante la preparación, bajo licencia MIT.

[JPL Horizons](https://ssd.jpl.nasa.gov/horizons/) aporta vectores heliocéntricos de Ceres, Vesta y 1P/Halley a intervalos de cinco días. Se interpolan posiciones y velocidades con Hermite cúbico. Los cálculos se limitan al intervalo cubierto. Para radios y masas se emplean valores redondeados de [JPL, parámetros planetarios](https://ssd.jpl.nasa.gov/planets/phys_par.html), [satélites](https://ssd.jpl.nasa.gov/sats/phys_par/) y las fichas físicas de cuerpos menores. El radio efectivo de [Halley](https://science.nasa.gov/solar-system/comets/1p-halley/) es una estimación esférica de un núcleo irregular. Los ángulos iniciales de rotación de los planetas son ilustrativos. Los datos se transforman a coordenadas del motor. Véanse las [condiciones de JPL](https://www.jpl.nasa.gov/jpl-image-use-policy/).

### NASA Earth Observatory

[Blue Marble Next Generation](https://science.nasa.gov/earth/earth-observatory/blue-marble-next-generation/), agosto de 2004 con relieve y batimetría. Crédito de imagen NASA Earth Observatory, Reto Stöckli y Robert Simmon. Original equirectangular de 5400 × 2700 reducido por Lanczos a 2048 × 1024 RGBA8. Es un mosaico, sin información meteorológica actual. Las máscaras de nubes proceden de mosaicos de NASA. El movimiento y los detalles adicionales creados por los shaders son ilustrativos. Se aplican las [directrices de uso de medios de NASA](https://www.nasa.gov/nasa-brand-center/images-and-media/).

### Luna y relieve de LOLA

[CGI Moon Kit de NASA Goddard Scientific Visualization Studio](https://svs.gsfc.nasa.gov/4720/), Ernie Wright, NASA/GSFC, Arizona State University y MIT. El mosaico de color LROC WAC adaptado para visualización contiene relleno en los polos, donde no hay cobertura de color completa. La altimetría procede del instrumento LOLA de Lunar Reconnaissance Orbiter. El importador parte de TIFF de 5760 × 2880 muestras sin signo, resta el desplazamiento de 10 km y codifica el relieve a 90 m por nivel en el canal alfa de la textura lunar de 2048 × 1024. El shader calcula normales a partir de diferencias centrales sobre ese mapa. El modelo aproxima el acoplamiento de marea orientando el meridiano cero hacia la Tierra en el plano de la eclíptica. La libración queda fuera del modelo. El mapa independiente de elevaciones lunares utiliza una escala de 88 m por nivel.

### Gaia e información estelar

[Gaia DR3](https://gea.esac.esa.int/archive/), Gaia Collaboration et al. (2023), A&A 674, A1, [doi:10.1051/0004-6361/202243940](https://doi.org/10.1051/0004-6361/202243940). [Licencia de ESA](https://www.cosmos.esa.int/web/gaia-users/license) y [texto de CC BY-NC 3.0 IGO](https://creativecommons.org/licenses/by-nc/3.0/igo/).

Se incluyeron 48 578 fuentes únicas de `gaiadr3.gaia_source` con paralaje mayor de 20 mas o G menor de 7, relación señal/ruido del paralaje mayor de 10 y RUWE inferior a 1,4. Se eliminaron duplicados por `source_id` y se ordenaron por magnitud. Las posiciones corresponden a J2016.0. Se usa la inversa del paralaje, sin corrección del punto cero ni de extinción. Se guardan paralaje, G, BP−RP, movimientos propios y velocidad radial cuando se conocen. No se propagan las velocidades de estas fuentes en el tiempo.

Las distancias son estimaciones astrométricas. El brillo se deriva de la magnitud absoluta G con valor solar de 4,67. El color se aproxima mediante una curva BP−RP a temperatura y muestreo de la ley de Planck. El radio visual se estima con la relación de Stefan-Boltzmann usando G como aproximación bolométrica. Estas conversiones son transformaciones de SPACETIME y no constituyen mediciones de radio o luminosidad bolométrica.

> This work has made use of data from the European Space Agency (ESA) mission Gaia (https://www.cosmos.esa.int/gaia), processed by the Gaia Data Processing and Analysis Consortium (DPAC, https://www.cosmos.esa.int/web/gaia/dpac/consortium). Funding for the DPAC has been provided by national institutions, in particular the institutions participating in the Gaia Multilateral Agreement.

### NASA Exoplanet Archive

[Planetary Systems Composite Parameters](https://exoplanetarchive.ipac.caltech.edu/docs/API_PS_columns.html), tabla `pscomppars` para sistemas a menos de 20 pc. Se obtuvieron 320 planetas de 182 estrellas. El archivo combina literatura heterogénea, incluida masa mínima o inferida. Se emplean los radios, masas, distancias, semiejes, períodos, excentricidades, argumentos, inclinaciones y épocas disponibles. Se infieren períodos o semiejes ausentes mediante la tercera ley de Kepler, radios faltantes mediante relaciones heurísticas de masa y radio, y fases de algunos sistemas a partir de tránsitos. Sin información suficiente se adopta órbita circular, de canto o fase cero según el campo ausente. El nodo de referencia se fija en el plano del cielo. La convención del argumento del periastro puede variar entre soluciones de velocidad radial.

Las posiciones planetarias son estimaciones keplerianas sin perturbaciones, etiquetadas `Provenance::Estimated`. No son efemérides verificadas. La orientación, las superficies y las atmósferas desconocidas son ilustrativas. Algunos anfitriones y puntos de Gaia pueden corresponder a la misma estrella, con épocas astrométricas distintas.

> This research has made use of the NASA Exoplanet Archive, which is operated by the California Institute of Technology, under contract with the National Aeronautics and Space Administration under the Exoplanet Exploration Program.

Véanse las [instrucciones de reconocimiento de IPAC](https://exoplanetarchive.ipac.caltech.edu/docs/acknowledge.html).

### Sloan Digital Sky Survey

[SDSS DR18](https://www.sdss.org/dr18/data_access/), [SkyServer](https://skyserver.sdss.org/dr18/), tabla pública `SpecObj`. Crédito al Sloan Digital Sky Survey y sus colaboradores. [Reconocimientos y condiciones de cita](https://www.sdss.org/collaboration/citing-sdss/). Se usan campos numéricos derivados de datos espectroscópicos públicos. No se redistribuyen imágenes del SDSS.

Se incluyeron 44 004 galaxias con 0,001 < z < 0,03 y una muestra limitada a 40 000 cuásares con 0,03 < z < 0,8, todos con `zWarning=0`. Se conservan identificadores y se proyectan las coordenadas ecuatoriales. Las distancias comóviles proceden de integrar 1/E(z) con 64 intervalos, un modelo ΛCDM plano, Ωm = 0,315 y H₀ = 67,4 km/s/Mpc, conforme a [Planck 2018, VI](https://doi.org/10.1051/0004-6361/201833910). Los movimientos peculiares pueden dominar el corrimiento al rojo de objetos cercanos.

Las regiones no cubiertas por el sondeo no demuestran la existencia de vacíos físicos. Los símbolos usan colores y luminosidades artísticos. Los códigos 1 y 3000 del campo de tamaño identifican cuásares y galaxias en el shader y no son radios medidos. Esta muestra no cubre todo el universo observable.

### Objetos de referencia y simulación

La tabla `LANDMARKS` contiene 12 centros de referencia curados a mano con coordenadas ecuatoriales redondeadas y distancias y extensiones representativas. Incluye Sagitario A*, M31, M33, las Nubes de Magallanes, M42, M45, M87, NGC 5139, M1, M51 y M13. El radio de Sagitario A* se deriva de su masa mediante la fórmula de Schwarzschild. Referencias de contraste para las escalas y distancias son [GRAVITY Collaboration, A&A 657, L12](https://doi.org/10.1051/0004-6361/202142465), el [catálogo Messier de Hubble](https://science.nasa.gov/mission/hubble/science/explore-the-night-sky/hubble-messier-catalog/) y los [datos de galaxias del Grupo Local de McConnachie](https://doi.org/10.1088/0004-6256/144/1/4). Los centros designan objetos reales. Sus extensiones no son contornos observados. La morfología, los discos, las nubes de gas y las partículas procedurales son reconstrucciones visuales. La simulación local no altera las efemérides.

## Verificaciones

```sh
mkdir -p build
c++ -std=c++20 -O2 -Inative native/catalog.cpp tests/catalog.cpp -lz -o build/check-catalog
build/check-catalog
```

Se comparan cuatro fechas con valores calculados por separado mediante jplephem sobre el SPK, las velocidades con diferencias finitas y Ceres con una consulta de Horizons fuera de los nodos de interpolación. También se comprueba la selección de puntos por octree y el rechazo de un archivo inválido. En la ejecución Linux de referencia, la diferencia máxima de evaluación de Tierra y Luna fue 6,04 × 10⁻⁸ km y la de Ceres el 1 de enero de 2025 fue 0,0292 km. Son pruebas de evaluación e interpolación, sin afirmar precisión observacional equivalente.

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

## Nubes gigantes y escalas cosmológicas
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

M87* · Masa de referencia 6,5 × 10⁹ masas solares. Event Horizon Telescope Collaboration, 2019, https://doi.org/10.3847/2041-8213/ab0ec7. La sombra y el disco son modelos gráficos. La lente en el fondo de microondas es un efecto artístico. Las nubes de tipo 42 y sus estrellas decorativas son sintéticas.
# La Mano de Dios · MSH 15−52

La «mano» es una nebulosa de viento de púlsar observada en rayos X. PSR B1509−58, también llamado PSR J1513−5908, alimenta la estructura desde la base de la «palma». El atlas adopta la dirección de referencia y la escala angular de la [composición de Chandra e IXPE de 2023](https://chandra.harvard.edu/photo/2023/msh1552/).

| Magnitud | Valor adoptado |
| --- | --- |
| Ascensión recta J2000 | 15 h 13 min 55.52 s = 228.48133333° |
| Declinación J2000 | −59° 08′ 08.8″ = −59.13577778° |
| Distancia heliocéntrica | 4 900 pc, unos 16 000 años luz |
| Ancho angular del campo | 20′ aproximadamente |
| Radio de encuadre | 14.3 pc, unos 46.6 años luz |

La semianchura se calcula como `4 900 pc × tan(10′) ≈ 14.25 pc`. Es un radio de encuadre para la estructura visible, sin atribuir al gas un borde esférico ni al púlsar ese tamaño. La [imagen de Chandra de 2009](https://chandra.harvard.edu/photo/2009/b1509/) da la misma dirección, un campo de 19.6′ y una distancia aproximada de 17 000 años luz. Se ha mantenido el par distancia y campo angular de 2023 para que el encuadre sea coherente. [Romani et al. (2023)](https://doi.org/10.3847/1538-4357/acfa02) adoptan unos 5 kpc.

Para distinguir el centro de referencia del astrométrico, el [catálogo de púlsares ATNF](https://www.atnf.csiro.au/research/pulsar/psrcat/) registra para J1513−5908 una posición de 15 h 13 min 55.811 s, −59° 08′ 09.60″ en la época MJD 55336. La diferencia proyectada es de unos 2.4″, pequeña frente a los 1 200″ de ancho del campo.

## Interpretación visual

El [estudio polarimétrico de Romani et al.](https://arxiv.org/abs/2309.16067) describe dos arcos luminosos al norte del púlsar, un chorro de al menos 5′ hacia el sur y filamentos al noroeste que forman el pulgar y los dedos. La polarización de la radiación sincrotrón aporta información sobre la orientación del campo magnético proyectado. La imagen en rayos X representa energías mediante colores asignados. La profundidad de los filamentos, el color y el movimiento del volumen procedural son interpretaciones visuales. La distancia y el radio de la entrada se clasifican como estimaciones.

Crédito de la referencia de 2023 según la ficha de Chandra. Rayos X de NASA/CXC/Stanford University/R. Romani et al. (Chandra) y NASA/MSFC (IXPE). Infrarrojo de NASA/JPL-Caltech/DECaPS. Procesamiento de NASA/CXC/SAO/J. Schmidt. Se consultaron los metadatos públicos y los resultados publicados.
