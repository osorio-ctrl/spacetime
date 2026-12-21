# Vuelos de dron en Alaska y Berlín

La aplicación incluye cuatro recortes de dos levantamientos fotogramétricos públicos. Las teselas se pueden consultar sin red. Los valores de altura dentro de cada tesela son relativos a su mínimo. Los datos de ambas campañas tienen referencias verticales diferentes.

| Archivo | Lugar | Latitud central | Longitud central | Paso | Ancho | Cotas de origen tras procesar |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `drone0.bin` | Point Lay, núcleo urbano | 69.74428873 | −163.00997394 | 40 cm | 409.60 m | −1.71 a 25.10 m |
| `drone1.bin` | Point Lay, calle residencial | 69.74655223 | −163.00862156 | 10 cm | 102.40 m | 6.33 a 18.81 m |
| `drone2.bin` | Hertzbergplatz, calzada | 52.47765936 | 13.45030599 | 4.5 cm | 46.08 m | 62.75 a 90.31 m |
| `drone3.bin` | Hertzbergplatz, manzana | 52.47828640 | 13.44909856 | 5 cm | 51.20 m | 62.45 a 87.07 m |

Las coordenadas WGS84 fijan el centro numérico de la proyección. Los decimales permiten repetir el recorte. El paso de muestreo y la cuantificación centimétrica no garantizan exactitud centimétrica.

## Procedencia y derechos

**Point Lay (Kali), Alaska.** Benjamin Jones (2024), [Orthomosaic Image and Digital Surface Model for Point Lay (Kali), Alaska, 26 June 2022](https://doi.org/10.18739/A28K74Z49), Arctic Data Center. [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/), según los [metadatos originales EML](https://arcticdata.io/metacat/d1/mn/v2/object/doi:10.18739/A28K74Z49). Se tomaron 990 fotografías con un DJI Phantom 4 RTK. El proveedor generó una ortofoto RGB a 5 cm y un modelo digital de superficie a 10 cm utilizando Pix4D Mapper. El resumen EML menciona la zona UTM 5, pero las cabeceras de ambos GeoTIFF, los nombres de archivo, las coordenadas del pueblo y la sección de métodos indican la zona 3 norte. Se empleó EPSG:32603. Las cotas son elipsoidales WGS84. El autor advierte del ruido de las alturas sobre el agua.

La transformación a una proyección azimutal equidistante local usa el mismo centro, límites y malla para las dos capas. GDAL remuestrea por promedio. Se conserva el relieve de edificios y objetos sobre el terreno. La cámara a ras de suelo puede revelar estiramientos verticales de la ortofoto en las fachadas de Alaska.

**Hertzbergplatz, Berlín-Neukölln.** Plakias, A. et al. (2026), [Geodaten – Klimaresiliente Umgestaltung des Hertzbergplatzes in Berlin-Neukölln](https://doi.org/10.14279/depositonce-25855), Technische Universität Berlin. [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). La [atribución completa y las adaptaciones](../app/src/main/assets/drone-credits.txt) se incluyen en la APK. Los cuatro vuelos del 13 de noviembre de 2025 utilizaron un DJI Mini 3. Se procesó el archivo LAZ de 187 305 633 puntos XYZ y RGB del directorio `03_Reliefvermessung`. Se tomó el sistema EPSG:32633 declarado por la cabecera del LAZ. El README general indica ETRS89/UTM 33N. Se conservan los valores verticales locales del archivo sin atribuirles una altura ortométrica de referencia.

En Berlín, el color cenital y la altura surgen del mismo punto superior de cada celda. Esto evita desplazar el color y permite incluir tejados que quedan fuera del GeoTIFF ortofotográfico del parque. El cálculo usa la transformación lineal local en el centro del recorte para corregir la escala y la convergencia de la cuadrícula UTM.

- Se descartaron retornos anómalos por debajo de la cota local de 61 m. Se rellenaron por vecino más cercano los huecos resultantes y las celdas sin muestras. La proporción fue del 1.95 % en la calzada y del 3.49 % en la manzana. La máxima distancia de relleno fue de 1.09 y 2.20 m, respectivamente.
- Para distinguir los tejados de los árboles se buscaron superficies contiguas por encima de 75 m y se aplicaron filtros morfológicos. Fuera de esas regiones se sustituyeron las cotas de 66 m o más por las de la superficie baja más cercana. La altura final se suavizó con un filtro de mediana, apertura y cierre. Estos umbrales corresponden exclusivamente a estos dos recortes y pueden eliminar objetos altos o dejar restos de vegetación. El color sigue mostrando copas y sombras de la captura.
- Se generaron proyecciones laterales de las fachadas orientadas al suroeste con las mismas muestras LAZ. En cada píxel se promedió el color de los retornos situados a menos de 18 cm del más cercano al observador. La opacidad disminuye en huecos de cuatro a cinco píxeles y se anula a partir de cinco. Hay huecos reales en balcones, esquinas y superficies ocultas. La orientación de la textura es común a cada tramo de calle y aproxima las fachadas que sobresalen del plano.

Son campos de altura con un solo valor por celda. Quedan fuera de este formato los interiores y las superficies superpuestas. Las muestras interpoladas y las máscaras de filtrado son estimaciones. Los recortes representan el momento de adquisición y no incluyen tráfico vivo.

## Formato y reproducción

Cada archivo `droneN.bin` ocupa 6 291 456 bytes sin cabecera. El primer bloque contiene 1024 × 1024 píxeles RGBA8 con alfa 255. El segundo contiene las alturas en centímetros sobre el mínimo de la tabla, como enteros de 16 bits sin signo en orden little-endian. Ambos se leen por filas de norte a sur y columnas de oeste a este. Para columna i y fila j, el este y el sur en metros son `(i − 511.5, j − 511.5) × paso`.

Los archivos `wall2.rgba` y `wall3.rgba` son RGBA8 sin cabecera de 1024 × 512 píxeles. Con X hacia el este, Z hacia el sur e Y como altura sobre el mínimo, las coordenadas son `u = (0.7885 X + 0.615 Z + 36) / 72` y `v = Y / 36`. La primera fila está abajo. Se seleccionan fachadas con profundidad `0.7885 Z − 0.615 X` en una banda de ±2.5 m alrededor de −15 m y −12 m, respectivamente.

Para regenerar los activos, desde la raíz del proyecto y en un entorno Python 3.12 con unos 4 GB de disco libre para la caché, ejecutar

```sh
python -m pip install numpy==2.5.5 rasterio==1.5.2 pyproj==3.8.0 scipy==1.17.0 laspy==2.7.0 lazrs==0.8.2
python tools/drone.py /tmp/spacetime-drone
```

El programa comprueba SHA-256 de las entradas y la recodificación de cada altura. El procesamiento inicial contrastó las tres descargas con las sumas publicadas por sus repositorios. Las cuatro mallas y dos texturas suman 28 MiB en crudo. La compresión individual con zlib de nivel predeterminado produjo 15 293 609 bytes en esta ejecución. Esta cifra no mide el tamaño de descarga de la APK.

## Verificación de los archivos

Se regeneraron las seis salidas en un directorio independiente a partir de los GeoTIFF y el LAZ verificados. Los seis resultados coincidieron byte por byte con los archivos en `app/src/main/assets`. La inspección de las vistas a nivel de calle en Berlín mostró que los bordes de las copas pueden conservar pequeños salientes. En los coches y en los laterales de edificios sin observaciones de fachada el color cenital puede estirarse verticalmente.

Las sumas SHA-256 de esta generación permiten comprobar la orientación y el contenido al repetirla.

```text
50296d46a0272d648f36d79305494401caf43defdece061f718dfe3e04a3693f  drone0.bin
45c57696b778474abf9a1672054181aaa95daf58c5f40919c2051c1963c64fb0  drone1.bin
1d2f8e2e488b544311733e39b202877be45dab8424cd6ea21ad95decbaaf64f6  drone2.bin
9c140298a4354b21d51453ff1e14918f8f64c162189b8ed2c64eb9a508dc5e71  drone3.bin
ecaf5463d969386ae049d3ec51fa3377cabe8312f717fcd70339cd6116a46b48  wall2.rgba
11e818e223c88fcae1ae253c5fb71ea00aab8da95cef86e455b7693ff61481d6  wall3.rgba
```
