# Cuatro días de nubosidad terrestre

`app/src/main/assets/cloud-days.rgba` contiene cuatro capas diurnas del instrumento MODIS a bordo de Terra. Son mosaicos históricos diarios de [NASA GIBS, capa MODIS_Terra_Cloud_Fraction_Day](https://gibs.earthdata.nasa.gov/wms/epsg4326/best/wms.cgi?SERVICE=WMS&VERSION=1.1.1&REQUEST=GetMap&LAYERS=MODIS_Terra_Cloud_Fraction_Day&STYLES=&SRS=EPSG:4326&BBOX=-180,-90,180,90&WIDTH=1024&HEIGHT=512&FORMAT=image/png&TRANSPARENT=TRUE&TIME=2024-03-20). La serie muestra la fracción de cubierta nubosa detectada durante los pasos diurnos del satélite. No ofrece seguimiento continuo del viento ni observaciones simultáneas de todo el planeta.

| Canal | Fecha UTC | Píxeles sin observación | Píxeles despejados |
|---|---|---:|---:|
| R | 2024-03-20 | 20 952 | 117 336 |
| G | 2024-03-21 | 22 883 | 112 176 |
| B | 2024-03-22 | 23 094 | 108 508 |
| A | 2024-03-23 | 22 069 | 113 958 |

## Formato

El archivo guarda 1024 × 512 píxeles RGBA8 lineales intercalados, sin cabecera. La primera fila está al norte y las longitudes van de −180° a +180° de izquierda a derecha. El cuarto canal representa el cuarto día. No debe interpretarse como transparencia.

Cada byte cero significa **sin observación**. Del 1 al 255, la fracción de nube se decodifica como `(byte − 1) / 254`. El valor 1 significa cielo despejado y el 255 cobertura completa. La conversión conserva cada hueco de la máscara transparente original. Conviene excluir los ceros del filtrado espacial y temporal. Cualquier interpolación entre fechas es una transición visual.

La [tabla de colores oficial de MODIS Cloud Fraction](https://gibs.earthdata.nasa.gov/colormaps/v1.3/MODIS_Cloud_Fraction.xml) permite invertir exactamente los colores RGB de las imágenes WMS. Las capas descargadas incluyen 26 niveles de 0 a 100 % en pasos de cuatro puntos porcentuales. Se trata de una visualización derivada del producto satelital. Para investigación cuantitativa debe consultarse el producto científico original.

## Reproducir

Con NumPy y Pillow de `tools/catalog-requirements.txt`, ejecutar desde la raíz del repositorio.

```sh
python3 tools/cloud_days.py
python3 tools/cloud_days.py --offline --check
```

El script verifica el SHA-256 de la tabla y de los píxeles de cada PNG de NASA. Valida que cada píxel opaco coincida exactamente con un código de la tabla y que la máscara de ausencias sobreviva a la conversión. Las descargas se conservan en `build/cloud-days`. La comprobación sin conexión reprodujo los 2 097 152 bytes del paquete con SHA-256 `88c710e8f0e8a59c57ac794c01e52ef8ff9fb690cc35c2414d62cd630d2a92ec`.

## Atribución y condiciones

NASA promueve el acceso y uso abierto de sus datos científicos. Se reconocen la fuente MODIS/Terra y las [directrices de uso de NASA GIBS](https://nasa-gibs.github.io/gibs-api-docs/#data-use-guidance-and-acknowledgements). Se aplican también las [directrices de NASA para imágenes y medios](https://www.nasa.gov/nasa-brand-center/images-and-media/). El tratamiento y empaquetado de los datos corresponden a este proyecto. No existe patrocinio de NASA.

> We acknowledge the use of imagery provided by services from NASA's Global Imagery Browse Services (GIBS), part of NASA's Earth Science Data and Information System (ESDIS).
