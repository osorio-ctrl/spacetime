# Relieve global de la Tierra, la Luna y Marte

Los archivos en `app/src/main/assets` contienen una muestra de altura lineal por texel. Cada archivo tiene exactamente 2 097 152 bytes, sin cabeceras ni relleno, en 1024 filas de 2048 enteros sin signo de 8 bits. No se debe aplicar conversión sRGB.

| Archivo | Altitud en metros para el byte b | Referencia de altura cero | Mínimo y máximo decodificados |
|---|---|---|---|
| `earth.height` | (b − 128) × 88 | Nivel medio del mar, byte 128 | −10 120 a 6424 m |
| `moon.height` | (b − 128) × 88 | Esfera de radio 1737,4 km, byte 128 | −8712 a 10 472 m |
| `mars.height` | (b − 72) × 128 | Areoide GMM3, byte 72 | −8064 a 21 120 m |

Si se usa una textura UNORM, b es el valor de la muestra multiplicado por 255. La Tierra contiene batimetría. En el océano la superficie del agua se dibuja a 0 m y la altura negativa describe el fondo. Algunas depresiones terrestres también están bajo el nivel del mar. La altura por sí sola no permite clasificarlas como agua. La Luna y Marte no tienen un nivel del mar global. En Marte, sumar la altura areoidal a una esfera de radio medio es una aproximación.

## Coordenadas

La proyección es equirectangular. El borde izquierdo está en −180°, el centro longitudinal en 0° y el borde derecho en +180°. La latitud va de +90° arriba a −90° abajo. El centro de la celda (x, y) tiene longitud este 360° × (x + 0,5) / 2048 − 180° y latitud 90° − 180° × (y + 0,5) / 1024. Para un vector unitario p en los ejes locales del planeta, una vez aplicada la misma rotación que al color, se usa la convención de `scene.frag`.

```glsl
vec2 uv = vec2(0.5 - atan(p.z, p.x) / 6.28318530718,
               0.5 - asin(clamp(p.y, -1.0, 1.0)) / 3.14159265359);
```

Se repite horizontalmente y se limita verticalmente al borde. Los mapas independientes usan la altura completa de UV. La textura de color combinada Tierra/Luna tiene su propia transformación vertical. El canal alfa de `moon.rgba` preexistente tiene otra escala y no se sustituye.

## Fuentes y atribución

- **Tierra.** NOAA National Geophysical Data Center (2006), [2-minute Gridded Global Relief Data (ETOPO2) v2](https://doi.org/10.7289/V5J1012Q), NOAA National Centers for Environmental Information, consultado el 20 de diciembre de 2026. Se usó la [versión de celdas centradas](https://www.ngdc.noaa.gov/mgg/global/relief/ETOPO2/ETOPO2v2-2006/ETOPO2v2c/ETOPO2v2c_ReadMe.txt), 10 800 × 5400 muestras en metros, int16 little-endian. Es una edición histórica archivada, sustituida por modelos más recientes. Los datos se redistribuyen transformados, con atribución y sin garantía de precisión ni idoneidad por parte de NOAA/NCEI.
- **Luna.** NASA Scientific Visualization Studio, [CGI Moon Kit, visualización 4720](https://science.nasa.gov/svs/cgi-moon-kit/). Crédito a Ernie Wright (USRA), Noah Petro (NASA/GSFC) y el equipo del altímetro Lunar Orbiter Laser Altimeter de LRO. Se usó `ldem_16_uint.tif`, 5760 × 2880 muestras, 16 píxeles por grado. La codificación original equivale a media unidad de metro por código menos 10 000 m. La fuente es LOLA, sin fusión adicional de datos Kaguya.
- **Marte.** David E. Smith y equipo MOLA, NASA Goddard Space Flight Center, Mars Global Surveyor, [NASA Planetary Data System, MGS-M-MOLA-5-MEGDR-L3-V1.0](https://pds-geosciences.wustl.edu/mgs/mgs-m-mola-5-megdr-l3-v1/mgsl_300x/meg016/). Producto [MEGT90N000EB, v2.0](https://pds-geosciences.wustl.edu/mgs/mgs-m-mola-5-megdr-l3-v1/mgsl_300x/meg016/megt90n000eb.lbl). Topografía mediana por celda en metros sobre el areoide GMM3, grado y orden 50, marco planetocéntrico IAU2000. Formato int16 big-endian, 5760 × 2880 muestras. El meridiano de inicio original es 0°, por lo que se desplazó el mapa 2880 columnas. El producto original interpola celdas sin disparos del altímetro.
- Las fuentes de NASA son productos científicos públicos. Se conservan los créditos y se identifican las transformaciones de SPACETIME conforme a las [directrices de uso de NASA](https://www.nasa.gov/nasa-brand-center/images-and-media/). No se incorporan logotipos ni se implica patrocinio o aprobación institucional.

## Regeneración y pruebas

Se usaron Python 3.12 con NumPy y Pillow y Node 24 con el motor de CesiumJS. Para regenerar los recursos desde la raíz del proyecto ejecuta lo siguiente.

```sh
npm ci --prefix tools/terrain --ignore-scripts --no-audit
python3 -m venv build/astro
build/astro/bin/python -m pip install -r tools/catalog-requirements.txt
build/astro/bin/python tools/relief.py
build/astro/bin/python tools/relief.py --offline --output build/relief-check
for f in earth moon mars
do
  cmp "app/src/main/assets/$f.height" "build/relief-check/$f.height" || exit 1
done
```

`tools/relief.py` contiene las tres URL y los SHA-256 de los originales. Conserva las descargas en `build/relief-input` o en la carpeta indicada con `--cache`. En la Luna y Marte el cálculo promedia las celdas según su área de solapamiento en el plano de la textura, con sumas enteras de 64 bits y redondeo al código más próximo. La cuantización aporta hasta 44 m de error adicional en Tierra y Luna, y 64 m en Marte. El filtrado espacial atenúa los picos. Un texel en el ecuador representa unos 19,5 km en la Tierra, 5,3 km en la Luna y 10,4 km en Marte. El detalle visual a escalas menores requiere datos adicionales o relieve ilustrativo.

Se verificaron el tamaño exacto, la ausencia de desbordamientos y seis puntos de control que incluyen el Himalaya, las Marianas, las tierras altas y la cuenca austral de la cara oculta lunar, Olympus Mons y Hellas. El relieve lunar mostró una correlación de 0,99973 con la altura del canal alfa de la textura lunar existente. Estas pruebas comprueban la preparación y orientación de los datos, sin medir la precisión del renderizador en el dispositivo.


### Cesium y la superficie terrestre

[El conversor](../tools/terrain/build.mjs) usa [CesiumJS](https://github.com/CesiumGS/cesium) mediante `@cesium/engine` 26.7.0 y `@cesium/core` 0.1.3 (Apache 2.0). Los paquetes solo intervienen en la construcción de los datos. No hay un segundo renderizador dentro de Android. Tampoco se necesita una clave de Cesium ion.

El script carga todo el modelo de NOAA en `HeightmapTerrainData`, respetando el desfase de medio píxel de la malla original. Recorre las 32 teselas geográficas WGS84 del nivel 2 de `GeographicTilingScheme`. Usa 16 consultas de altura por texel final mediante `interpolateHeight`. En las mismas teselas computa la fracción de 64 submuestras bajo la cota cero para cada texel de `oceans.map` de 1024 × 512. Esta máscara suaviza los reflejos costeros. La estimación incluye depresiones interiores y no resuelve mareas, lagos ni la línea de costa exacta. El trazado en Vulkan aproxima el datum con una esfera de radio medio.

La correlación de las alturas comprimidas con una reducción independiente por áreas del mismo original fue 0,999989, con diferencia cuadrática media de 12,69 m. Ambas comparten el error del modelo original. La cobertura es global y de resolución regional. No se emplean Cesium World Terrain, edificios, fotogrametría urbana ni imágenes a nivel de calle.
