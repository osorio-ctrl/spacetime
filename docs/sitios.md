# Relieve regional del Himalaya y Big Sur

`app/src/main/assets/sites.rgba` contiene dos modelos digitales de elevación regionales derivados del radar SRTM. El archivo tiene 512 × 512 texeles RGBA8 lineales intercalados y ocupa 1 048 576 bytes. No incluye cabecera ni canal de opacidad. La latitud aumenta hacia arriba y la longitud hacia la derecha.

| Región | Producto | Límites | Canales alto y bajo | Rango empaquetado |
|---|---|---|---|---:|
| Himalaya, Nepal y frontera con China | [N27E086](https://step.esa.int/auxdata/dem/SRTMGL1/N27E086.SRTMGL1.hgt.zip) | 27° a 28° N, 86° a 87° E | R, G | 193 a 8698 m |
| Costa de Big Sur, California | [N36W122](https://step.esa.int/auxdata/dem/SRTMGL1/N36W122.SRTMGL1.hgt.zip) | 36° a 37° N, 122° a 121° O | B, A | −9 a 1767 m |

Para longitud este λ y latitud norte φ en grados, las coordenadas UV son (λ − 86, 28 − φ) en el Himalaya y (λ + 122, 37 − φ) en Big Sur. El meridiano 122° O coincide con el borde occidental de la segunda tesela. La columna 0 de esa región cubre el océano a 36,46° N. La línea de costa en ese paralelo está cerca de 121,93° O. La dirección del primer tramo del mapa corresponde a la fila norte y a la columna oeste. El centro del texel (x, y) se muestrea con UV = ((x + 0,5) / 512, (y + 0,5) / 512).

## Alturas y filtrado

Con bytes enteros la altura en metros es 256 × alto + bajo − 12 000. Con muestras UNORM lineales, se recupera sin redondear cada canal por separado.

```glsl
float altitudeMeters(vec2 pair) {
    return dot(pair, vec2(65280.0, 255.0)) - 12000.0;
}
```

Hay que usar `.rg` en el Himalaya y `.ba` en Big Sur. La combinación es lineal, lo que permite filtrar las alturas bilinealmente. Si se crean niveles de detalle adicionales, es preferible promediar las alturas reconstruidas antes de volver a codificarlas. El redondeo independiente del byte alto puede introducir escalones. Se debe limitar el muestreo a los bordes de cada tesela.

Cada archivo SRTMGL1 contiene 3601 × 3601 muestras de elevación con signo, big-endian, separadas por 1 segundo de arco. La referencia horizontal es WGS84 y las alturas están referidas al geoide EGM96. Se integra la superficie interpolada bilinealmente en cada celda de destino y se redondea al metro. La resolución angular del archivo final es de 7,03125 segundos de arco, aproximadamente 217 m de norte a sur y de 175 a 193 m de oeste a este. El promedio espacial suaviza los picos y la línea de costa. No se utiliza este producto para determinar la altura de una cumbre, profundidad del océano o cota de un edificio. Las superficies de agua en SRTM no representan batimetría.

## Origen y uso

NASA JPL (2013), [NASA Shuttle Radar Topography Mission Global 1 arc second V003](https://doi.org/10.5067/MEaSUREs/SRTM/SRTMGL1.003), NASA Land Processes Distributed Active Archive Center. Datos de NASA, USGS y JPL-Caltech distribuidos por el [servidor auxiliar STEP de ESA](https://step.esa.int/auxdata/dem/SRTMGL1/). La misión adquirió observaciones en febrero de 2000. La versión 3 emplea ASTER GDEM v2, GMTED2010 o NED para completar lagunas. No se encontraron códigos de ausencia −32768 en las dos teselas descargadas.

Los [metadatos de NASA Earthdata](https://cmr.earthdata.nasa.gov/search/collections.umm_json?short_name=SRTMGL1&version=003) indican acceso sin restricciones y remiten a su [política de uso abierto de datos](https://earthdata.nasa.gov/earth-observation-data/data-use-policy). Las teselas derivadas se redistribuyen con atribución e identificación de las transformaciones realizadas por SPACETIME. No constituyen un producto oficial ni implican respaldo de NASA o ESA.

## Reproducción y pruebas

Con Python 3 y NumPy instalados, ejecutar desde la raíz del repositorio.

```sh
python3 tools/sites.py
python3 tools/sites.py --offline --check
```

La caché predeterminada es `build/sites`. El script verifica el SHA-256 de los originales, el tamaño, la ausencia de huecos, una rampa lineal de referencia, la recuperación exacta de ambos campos enteros desde los canales RGBA y puntos de control del terreno. En el mapa empaquetado, la celda que contiene 27,65° N y 86,93° E da 3331 m y la cercana al Everest, 27,9889° N y 86,9256° E, da 8698 m. A 36,46° N las celdas que contienen 121,92° O y 121,88° O dan 143 y 562 m respectivamente.

Una segunda descarga y la comprobación sin conexión produjeron el mismo archivo con SHA-256 `3eaeb3de32276dbc302f7db72eec11ef05c6db0c1ba3a788e8bf716b7ada3853`.
