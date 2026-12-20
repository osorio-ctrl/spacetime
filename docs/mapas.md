# Nubosidad y fondo cósmico de microondas

Dos texturas del paquete base se derivan de archivos públicos de NASA. Funcionan sin conexión. Ninguna requiere descargar datos al abrir la aplicación.

## Formato y orientación

Ambos archivos contienen un byte sin signo por píxel en orden de filas, sin cabecera ni relleno. Se leen como R8 lineal. La proyección es equirectangular. El borde izquierdo corresponde a −180° de longitud y el derecho a +180°. El norte está arriba. Se recomienda repetir en horizontal y limitar al borde en vertical. Las coordenadas normalizadas del centro del píxel de columna `x` y fila `y` son `u = (x + 0.5) / ancho` y `v = (y + 0.5) / alto`. La longitud es `360u − 180°` y la latitud `90° − 180v`.

| Archivo en `app/src/main/assets/` | Dimensiones | Bytes | Coordenadas | Interpretación |
|---|---|---:|---|---|
| `clouds.map` | 2048 × 1024 | 2 097 152 | Geográficas terrestres | Brillo relativo de las nubes. Negro indica zonas despejadas y blanco las más brillantes. |
| `cmb.map` | 1024 × 512 | 524 288 | Galácticas | Anisotropía de temperatura. Para una muestra normalizada `s`, la estimación en µK es `600 × (s − 0.5)`. |

## Nubes de la Tierra

Se ha usado la capa [Clouds del mosaico Blue Marble de NASA Earth Observatory](https://science.nasa.gov/earth/earth-observatory/the-blue-marble-true-color-global-imagery-at-1km-resolution/). El [JPEG original](https://assets.science.nasa.gov/content/dam/science/esd/eo/content-feature/bluemarble/images/cloud_combined_2048.jpg) conserva la resolución de la textura. El script extrae su luminancia sin cambiar la geometría.

La composición combina dos días de observaciones en luz visible y un tercer día de infrarrojo térmico en los polos. Es una distribución histórica compuesta, sin validez meteorológica actual. Su brillo sirve como máscara visual. No proporciona altura, opacidad calibrada ni fracción física de cobertura. El movimiento y el relieve adicionales del renderizado son artísticos.

Créditos de la composición original según NASA Earth Observatory. Reto Stöckli realizó la imagen de nubes. Robert Simmon trabajó en la composición y las mejoras de Blue Marble, con datos y apoyo técnico del equipo MODIS.

## Fondo cósmico

La fuente es el [mapa ILC de nueve años de WMAP, DR5](https://lambda.gsfc.nasa.gov/product/wmap/dr5/ilc_map_info.html), distribuido en [FITS por NASA LAMBDA](https://lambda.gsfc.nasa.gov/data/map/dr5/dfp/ilc/wmap_ilc_9yr_v5.fits). Procede de cinco bandas de observación. La combinación lineal busca reducir la contribución de la Vía Láctea. El equipo de WMAP aplicó además una corrección de sesgo basada en simulaciones y advierte de incertidumbres a escalas angulares inferiores a unos 10°. Véase [Bennett et al., 2013, *Nine-Year Wilkinson Microwave Anisotropy Probe Observations. Final Maps and Results*](https://doi.org/10.1088/0067-0049/208/2/20).

Se lee la columna `TEMPERATURE` de la primera tabla del FITS en milikelvin termodinámicos, con coordenadas galácticas HEALPix, `NSIDE=512` y orden `NESTED`. El script convierte a microkelvin, interpola bilinealmente sobre la esfera en los centros de la cuadrícula de salida, recorta a ±300 µK y cuantiza a ocho bits. El centro de la textura apunta hacia longitud y latitud galácticas cero. Los colores visibles son una representación de las fluctuaciones de microondas. Esta capa es una proyección angular del cielo del observador terrestre, sin distancias tridimensionales por píxel. Para análisis científicos debe consultarse el FITS original.

## Uso y atribución

Las [directrices de NASA sobre imágenes y otros materiales](https://www.nasa.gov/nasa-brand-center/images-and-media/) permiten el uso educativo e informativo, incluidas simulaciones gráficas, con reconocimiento de la procedencia. NASA indica que su contenido generalmente no está sujeto a derechos de autor en Estados Unidos. Se mantienen los créditos de cada fuente. La aplicación no tiene patrocinio ni aprobación de NASA. La licencia del código del repositorio no modifica las condiciones de los datos.

El crédito del mapa de microondas corresponde a NASA / WMAP Science Team y NASA / LAMBDA Science Team. Se incluye el [reconocimiento solicitado por el archivo](https://lambda.gsfc.nasa.gov/contact/#captioncredit).

> We acknowledge the use of the Legacy Archive for Microwave Background Data Analysis (LAMBDA), part of the High Energy Astrophysics Science Archive Center (HEASARC). HEASARC/LAMBDA is a service of the Astrophysics Science Division at the NASA Goddard Space Flight Center.

## Reproducción y verificación

Desde la raíz del repositorio, con Python 3.12 y un entorno virtual, ejecutar lo siguiente.

```sh
python3 -m pip install -r tools/catalog-requirements.txt astropy==7.2.4 astropy-healpix==1.1.3
python3 tools/skymaps.py
python3 tools/skymaps.py --offline --check
```

La primera ejecución guarda el JPEG y el FITS en `build/skymaps`. Verifica los SHA-256 de los originales antes de convertirlos. Se puede elegir otra carpeta con `--cache` y otra salida con `--out`. El modo `--check` comprueba los archivos de salida byte a byte sin reemplazarlos. El modo `--offline` impide la descarga.

La ejecución de comprobación reprodujo ambos mapas byte a byte. Para la textura de WMAP se compararon los 524 288 píxeles decodificados con la muestra HEALPix más próxima de cada dirección. La correlación de Pearson fue 0,99863 y la raíz del error cuadrático medio fue de 3,64 µK, incluida la diferencia entre interpolaciones. Esta comparación comprueba el remuestreo, sin estimar la incertidumbre científica de WMAP.

| Archivo generado | SHA-256 |
|---|---|
| `clouds.map` | `f5fb0cd9296fb2a6c66bc796c1157a4b48d5e222a94a2317f2754ba17004ff4d` |
| `cmb.map` | `891cf9f53ec7ff734ba9c09223d8054fc82e648e30e21721dae0e4159c9429d8` |
