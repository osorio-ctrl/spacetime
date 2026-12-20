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
