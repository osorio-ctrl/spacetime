# Mapas terrestres y procedencia del cielo

Las capas de la Tierra se empaquetan en la APK y se leen sin conexión. Las de 2024 son archivos históricos. Los fenómenos animados de la aplicación se calculan aparte y no siguen la meteorología actual.

## Elegir una capa

En **Clima y mapas** se puede activar la serie diaria de nubes, el verdor, los registros de fauna, la temperatura o los vientos. **Tierra dinámica** ofrece también los dos últimos mapas y las visitas al Himalaya y a la costa. La tabla distingue la escala de las mediciones de la resolución de cada textura.

| Archivo | Dimensiones y formato | Qué contiene |
|---|---|---|
| `earth.height` | 2048 × 1024, R8 | [Relieve y batimetría globales](relieve.md) a partir de NOAA ETOPO2v2c. |
| `oceans.map` | 1024 × 512, R8 | Máscara de océano derivada del modelo de NOAA durante la preparación de las teselas con CesiumJS. |
| `sites.rgba` | 512 × 512, RGBA8 | [Dos regiones de un grado de lado](sitios.md), derivadas de NASA SRTMGL1. RG guarda la altitud del Himalaya y BA la de Big Sur. |
| `clouds.map` | 2048 × 1024, R8 | Luminancia del mosaico de nubes Blue Marble, que sirve como máscara de dibujo. |
| `cloud-days.rgba` | 1024 × 512, RGBA8 | [Cobertura diurna de MODIS Terra](cloud-days.md). Cada canal corresponde a un día del 20 al 23 de marzo de 2024. |
| `weather.rgba` | 512 × 256, RGBA8 | [Reanálisis NCEP–DOE R-2 de NOAA PSL](meteorologia.md). Promedio de los mismos cuatro días. Temperatura a 2 m, componentes este y norte del viento a 10 m y humedad relativa derivada a 2 m. |
| `vegetation.map` | 1024 × 512, R8 | [Verdor anual](biosfera.md) derivado de doce mapas mensuales de MODIS Terra en 2024. |
| `fauna.map` | 1024 × 512, R8 | [Actividad de observación de fauna](biosfera.md) en GBIF en 2024. Los recuentos tienen una resolución efectiva de 256 × 128 celdas. |
| `plates.map` | 1024 × 512, R8 | Ocho regiones ilustrativas trazadas en `tools/plates.py` para el experimento de deriva. Sus contornos y rotaciones no proceden de una reconstrucción paleogeográfica. |

Los archivos almacenan filas de norte a sur, sin cabecera ni relleno. En las capas globales la longitud crece de −180° a +180°. Para el centro del píxel (x, y), las coordenadas normalizadas son u = (x + 0,5) / ancho y v = (y + 0,5) / alto. La longitud es 360u − 180° y la latitud 90° − 180v. Las [teselas SRTM](sitios.md) tienen límites regionales propios. Los canales de estos campos son lineales. El canal alfa de los archivos RGBA forma parte de los datos científicos.

## Nubosidad de referencia

La capa [Clouds del mosaico Blue Marble de NASA Earth Observatory](https://science.nasa.gov/earth/earth-observatory/the-blue-marble-true-color-global-imagery-at-1km-resolution/) combina dos días de observaciones visibles y un tercero de infrarrojo térmico en los polos. La composición original corresponde a Reto Stöckli y Robert Simmon con datos y apoyo técnico del equipo MODIS.

`tools/skymaps.py` comprueba el [JPEG de NASA](https://assets.science.nasa.gov/content/dam/science/esd/eo/content-feature/bluemarble/images/cloud_combined_2048.jpg) y extrae su luminancia a la misma resolución. El negro indica regiones despejadas y el blanco, nubes brillantes. La textura carece de medidas de altitud, opacidad o fracción física de cobertura. La serie diaria de MODIS tiene otra codificación y conserva su máscara de observaciones ausentes.

Para reproducir la máscara de Blue Marble desde la raíz del repositorio con Python 3.12, NumPy y Pillow, ejecutar lo siguiente.

```sh
python3 -m pip install -r tools/catalog-requirements.txt
python3 tools/skymaps.py
python3 tools/skymaps.py --offline --check
```

El programa guarda el JPEG en `build/skymaps`. Se puede cambiar la caché con `--cache` y la salida con `--out`. La comprobación sin conexión reprodujo `clouds.map` byte a byte con SHA-256 `f5fb0cd9296fb2a6c66bc796c1157a4b48d5e222a94a2317f2754ba17004ff4d`. Las demás capas tienen sus propios scripts y pruebas, enlazados en la tabla.

## Fuentes y uso

- NOAA National Geophysical Data Center (2006), [ETOPO2v2](https://doi.org/10.7289/V5J1012Q), NOAA NCEI. Kanamitsu et al. (2002), [NCEP–DOE AMIP-II Reanalysis R-2](https://psl.noaa.gov/data/gridded/data.ncep.reanalysis2.html), distribuido por NOAA Physical Sciences Laboratory, Boulder, Colorado.
- NASA JPL (2013), [Shuttle Radar Topography Mission Global 1 arc second V003](https://doi.org/10.5067/MEaSUREs/SRTM/SRTMGL1.003). Las dos teselas de NASA, USGS y JPL-Caltech proceden del archivo auxiliar STEP de ESA.
- Las [directrices de NASA](https://www.nasa.gov/nasa-brand-center/images-and-media/) y la [política de NOAA PSL](https://psl.noaa.gov/data/help/) rigen el uso de las fuentes respectivas. Los [créditos y condiciones completos](sources.md) distinguen los productos originales de las transformaciones de SPACETIME. Las agencias no patrocinan la aplicación.

## Fondo cosmológico

En **Atlas → Escalas del universo → Horizonte observable**, la [última dispersión](cosmos.md) se representa con un volumen en falso color. La escala de distancia está inspirada en la cosmología física. Las variaciones de color son procedurales y carecen de calibración en microkelvin.

La versión 0.1.16 incluía una proyección angular del [mapa ILC de nueve años de WMAP](https://lambda.gsfc.nasa.gov/product/wmap/dr5/ilc_map_info.html), de NASA y los equipos WMAP y LAMBDA. Esa capa se retiró de la aplicación. Las capturas y pruebas de aquella versión pertenecen al [registro histórico del atlas](atlas.md).
