# Vegetación y observaciones de fauna de 2024

Ambos archivos son campos lineales R8 de 1024 × 512 texeles. Cada uno ocupa 524 288 bytes. La primera fila es el norte y la primera columna empieza en −180°. La longitud aumenta hacia el este. Siguen la convención de coordenadas de [relieve.md](relieve.md).

## Vegetación

`vegetation.map` aproxima el **promedio anual de la parte positiva del índice de vegetación NDVI**. Un byte b se interpreta como b / 255. Para una muestra de verificación, el índice codificado fue 214 en la Amazonia (3° S, 62° O), 23 en el Sahara (20° N, 17° E) y 0 en el Pacífico (19° N, 142° O).

Se partió de doce mapas mensuales del instrumento MODIS a bordo de Terra, capa `MODIS_Terra_L3_NDVI_Monthly` del [servicio GIBS de NASA](https://gibs.earthdata.nasa.gov/wms/epsg4326/best/wms.cgi?SERVICE=WMS&REQUEST=GetCapabilities). Se verificó cada color opaco de los PNG originales de 2048 × 1024 contra la [tabla oficial de intervalos](https://gibs.earthdata.nasa.gov/colormaps/v1.3/MODIS_L3_NDVI.xml). Se asignó el punto medio del intervalo correspondiente y se promediaron doce meses y cuatro texeles por celda final. La paleta de divulgación ya contiene cuantización. Las zonas transparentes contribuyen con cero, lo que puede reducir el promedio donde faltan observaciones. Cero puede indicar agua, valores no positivos o falta de datos.

El NDVI mide el contraste entre reflectancias en infrarrojo cercano y rojo. La capa sirve como indicador de verdor. No mide biomasa, inventario forestal, especies o altura de la cubierta. El año de referencia es fijo aunque se avance el tiempo astronómico.

**Uso y atribución.** NASA permite el uso factual de estas imágenes conforme a las [directrices de medios](https://www.nasa.gov/nasa-brand-center/images-and-media/) y publica las [condiciones de uso y reconocimiento de GIBS](https://nasa-gibs.github.io/gibs-api-docs/). El archivo es una transformación cuantitativa para SPACETIME, sin emblemas ni afirmación de respaldo.

> We acknowledge the use of imagery provided by services from NASA's Global Imagery Browse Services (GIBS), part of NASA's Earth Science Data and Information System (ESDIS).

## Fauna

`fauna.map` indica **cuántas observaciones humanas de presencia de animales se registraron**. La fuente es la [API de mapas de GBIF](https://techdocs.gbif.org/en/openapi/v2/maps), consultada el 20 de diciembre de 2026 con el filtro de esta [consulta de recuento y licencia](https://api.gbif.org/v1/occurrence/search?taxonKey=1&license=CC0_1_0&basisOfRecord=HUMAN_OBSERVATION&occurrenceStatus=PRESENT&hasGeospatialIssue=false&year=2024&hasCoordinate=true&limit=0&facet=license). Se empleó Animalia, clave 1, observaciones humanas de 2024 con presencia confirmada en el registro, coordenadas disponibles, sin incidencias geográficas indicadas por GBIF y con licencia [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).

Se utilizaron 32 teselas de la API de agregación `adhoc` de GBIF. Se conservaron exclusivamente las claves geohash de tres caracteres y sus totales. Al eliminar las celdas duplicadas entre teselas, el total coincidió con la consulta independiente de licencias, 7 597 032 registros clasificados como CC0. Se suprimieron todas las celdas con menos de 50 registros y quedaron **1 269 celdas con 7 571 706 registros**. La resolución efectiva es de 1,40625° por lado. Cada celda ocupa 4 × 4 texeles con idéntico valor. No se distribuyen centroides, ubicaciones individuales, identificadores de ejemplares, nombres de personas, fechas concretas, taxones específicos ni fotografías.

El valor del byte es redondear(255 × ln(1 + n) / ln(1 000 001)), limitado a 255, con n igual al recuento publicado de la celda. El cero indica datos insuficientes o ausentes. El resultado está condicionado por la cobertura del muestreo, la actividad de quienes registran observaciones y las licencias. Hay un fuerte sesgo hacia Europa, especialmente Suecia. No es una estimación de población, riqueza de especies, biodiversidad o distribución biológica real.

**Uso y atribución.** Se filtró y verificó CC0 a nivel de observación. El filtro no otorga esa licencia a todos los materiales de cada proveedor. Por ejemplo, el conjunto íntegro de iNaturalist figura bajo CC BY-NC 4.0. Solo se redistribuyen estadísticas por cuadrícula de registros que GBIF marca como CC0. Entre las fuentes principales están [Artportalen](https://doi.org/10.15468/kllkyl), [iNaturalist Research-grade Observations](https://doi.org/10.15468/ab3s5x), [Bird Ringing Centre in Sweden](https://doi.org/10.15468/cghs8p), [ornitho.cat](https://doi.org/10.15470/dijq3a) y [ArtenFinder](https://doi.org/10.15468/jnnald). El agregado no constituye una descarga de investigación de GBIF con DOI propio.

## Reproducir las capas

Con Python 3.11 o posterior y NumPy y Pillow del proyecto, la primera orden descarga la tabla y los doce PNG de MODIS y verifica sus SHA-256 contra `docs/modis-2024.json`. Usa las estadísticas archivadas en `docs/fauna-2024.json`. La segunda orden permite verificar el procesamiento sin conexión.

```sh
python tools/biosphere.py
python tools/biosphere.py --offline --output build/biosphere-check
cmp app/src/main/assets/vegetation.map build/biosphere-check/vegetation.map
cmp app/src/main/assets/fauna.map build/biosphere-check/fauna.map
```

Para volver a consultar GBIF, instalar el descodificador de teselas en el entorno de preparación y ejecutar la actualización explícita. Esta opción reemplaza el archivo de estadísticas y los datos derivados. El índice de GBIF puede cambiar incluso para años anteriores. El script comprueba el total y la licencia antes de sustituir el agregado.

```sh
python -m pip install mapbox-vector-tile==2.3.0
python tools/biosphere.py --refresh-gbif
```
