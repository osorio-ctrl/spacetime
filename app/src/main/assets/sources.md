# Catálogo offline, procedencia y límites

El paquete incluye datos de **Gaia DR3 de ESA y DPAC bajo CC BY-NC 3.0 IGO**. Su uso está sujeto a atribución y a la condición de uso no comercial. Para distribuirlo con fines comerciales hay que resolver los permisos de esos datos. Las licencias del código no amplían los derechos sobre los datos. Las instituciones citadas no patrocinan la aplicación.

## Reconstrucción

Los archivos de datos ya están incluidos en `app/src/main/assets`. Compilar y usar la aplicación no requiere consultas remotas. Para actualizar los subconjuntos desde el directorio del repositorio, usar Python 3.11 o posterior y una carpeta de caché vacía.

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

[Blue Marble Next Generation](https://science.nasa.gov/earth/earth-observatory/blue-marble-next-generation/), agosto de 2004 con relieve y batimetría. Crédito de imagen NASA Earth Observatory, Reto Stöckli y Robert Simmon. Original equirectangular de 5400 × 2700 reducido por Lanczos a 2048 × 1024 RGBA8. Es un mosaico, sin información meteorológica actual. Las nubes y los detalles adicionales generados por shaders son ilustrativos. Se aplican las [directrices de uso de medios de NASA](https://www.nasa.gov/nasa-brand-center/images-and-media/).

### Luna y relieve de LOLA

[CGI Moon Kit de NASA Goddard Scientific Visualization Studio](https://svs.gsfc.nasa.gov/4720/), Ernie Wright, NASA/GSFC, Arizona State University y MIT. El mosaico de color LROC WAC adaptado para visualización contiene relleno en los polos, donde no hay cobertura de color completa. La altimetría procede del instrumento LOLA de Lunar Reconnaissance Orbiter. El importador parte de TIFF de 5760 × 2880 muestras sin signo, resta el desplazamiento de 10 km y codifica el relieve a 90 m por nivel en el canal alfa de la textura lunar de 2048 × 1024. El shader calcula normales a partir de diferencias centrales sobre ese mapa. El modelo aproxima el acoplamiento de marea orientando el meridiano cero hacia la Tierra en el plano de la eclíptica. No reproduce la libración ni el perfil de la silueta del terreno.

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


## Capas ambientales de SPACETIME

- NOAA National Geophysical Data Center (2006). ETOPO2v2c, DOI 10.7289/V5J1012Q. Relieve y batimetría procesados con CesiumJS.
- NASA LRO LOLA, Ernie Wright (USRA), Noah Petro (NASA/GSFC) y equipo LOLA, CGI Moon Kit 4720. NASA Mars Global Surveyor, David E. Smith y equipo MOLA, PDS MGS-M-MOLA-5-MEGDR-L3-V1.0.
- NASA Earth Observatory, Blue Marble. Imagen de nubes de Reto Stöckli y Robert Simmon, con apoyo del equipo MODIS.
- We acknowledge the use of imagery provided by services from NASA’s Global Imagery Browse Services (GIBS), part of NASA's Earth Science Data and Information System (ESDIS). MODIS Terra, NDVI mensual de 2024 y fracción diurna de nubes del 20 al 23 de marzo de 2024.
- GBIF, observaciones humanas de Animalia en 2024 con licencia CC0 por registro, recuentos agregados por celda. Incluye datos de Artportalen, iNaturalist, Bird Ringing Centre in Sweden, ornitho.cat y ArtenFinder. No representa poblaciones.
- NASA WMAP DR5, producto ILC de nueve años. Se reconoce el uso de LAMBDA, parte del High Energy Astrophysics Science Archive Research Center de la NASA. El apoyo a LAMBDA procede de NASA Science Mission Directorate.

Fuentes y procedimientos completos en https://github.com/osorio-ctrl/spacetime/blob/main/docs/sources.md
