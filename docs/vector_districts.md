# Barrios a partir de datos municipales

Cada escena MSC1 cubre 900 × 900 m. La proyección azimutal equidistante local usa WGS84 y toma como origen las coordenadas indicadas. X crece hacia el este, Z hacia el sur e Y hacia arriba. Las copas de algunos árboles sobresalen del recorte horizontal.

| Archivo | Zona y centro en grados | Partes de edificios | Alturas estimadas por ausencia de datos | Tramos de calle | Árboles |
| --- | --- | ---: | ---: | ---: | ---: |
| vector1.bin | Flatiron y Madison Square, Nueva York · 40.7422, −73.9881 | 891 | 1 | 170 | 563 |
| vector2.bin | Distrito financiero, San Francisco · 37.7944, −122.4022 | 852 | 5 | 278 | 1 319 |
| vector3.bin | Washington Square, Nueva York · 40.7316, −73.9973 | 1 315 | 0 | 203 | 1 217 |

## Procedencia y condiciones

**NYC Open Data** aporta [huellas de edificios](https://data.cityofnewyork.us/d/5zhs-2jue), [ejes viarios](https://data.cityofnewyork.us/d/inkn-q76z), [parques](https://data.cityofnewyork.us/d/enfh-gkve) y [censo de árboles de calle de 2015](https://data.cityofnewyork.us/d/uvpi-gqnh). El [Código Administrativo de Nueva York, § 23-502(d)](https://nycadmincode.readthedocs.io/t23/c05/#section-23-502) establece el uso sin requisito de licencia y contempla identificar fuente, versión y modificaciones. La ciudad no avala estas representaciones. Véase también la [documentación municipal sobre las alturas](https://github.com/CityOfNewYork/nyc-geo-metadata/blob/master/Metadata/Metadata_BuildingFootprints.md).

**DataSF** aporta [huellas de edificios](https://data.sfgov.org/d/ynuv-fyni), [calles activas y retiradas](https://data.sfgov.org/d/3psu-pn9h), [parques](https://data.sfgov.org/d/gtr9-ntp6) y [árboles de calle](https://data.sfgov.org/d/tkzw-k3nq). Los cuatro conjuntos declaran [Open Data Commons PDDL 1.0](https://opendatacommons.org/licenses/pddl/1-0/).

El archivo empaquetado `vector-credits.txt` identifica las fechas de extracción, las fuentes y las transformaciones. Las capas provienen de distintas campañas de levantamiento y no representan una única fecha de observación.

## Interpretación

Se recortan y triangulan las huellas conservando patios. Se extruyen desde un plano horizontal según la altura de cubierta de Nueva York en pies convertida a metros o la mediana de alturas LiDAR de San Francisco en metros. El conversor asigna 9 m cuando falta una altura válida. Se omiten partes menores de 4 m², marcadores, obras y pasos elevados identificados en los datos de Nueva York.

La forma de las cubiertas, materiales, ventanas, colores y señalización son ilustrativos. El ancho de las vías procede de la tabla municipal de Nueva York cuando está informado. En San Francisco se infiere de la clase de vía. La hierba representa polígonos de parques incluso donde existen plazas pavimentadas. El tamaño de las copas se aproxima a partir del diámetro registrado del tronco. La malla omite pendientes, niveles subterráneos, detalles de fachadas y diferencias de cota entre vías. No sirve como cartografía de navegación.

## Reconstrucción

```sh
python3 -m pip install numpy "shapely>=2.1" pyproj mapbox-earcut
python3 tools/vector_districts.py
```

El script guarda las respuestas de Socrata en `build/vector`. Se admite `--cache` para usar una copia concreta y `--out` para generar los archivos fuera de la aplicación. Una nueva extracción puede cambiar los recuentos. El renderizado utiliza exclusivamente las mallas locales.

El formato little-endian contiene la firma MSC1, las cantidades de vértices e índices en uint32, un registro de 20 bytes por vértice y la lista de índices uint32. Cada registro guarda XYZ en float32, un uint32 de material y color 0xMMRRGGBB y un uint32 reservado a cero.
