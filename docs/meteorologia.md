# Meteorología terrestre del 20 al 23 de marzo de 2024

`app/src/main/assets/weather.rgba` contiene la **media de cuatro días** del reanálisis NCEP–DOE AMIP-II R-2. Coincide con las fechas de los [mosaicos MODIS de nubes](cloud-days.md). Es un único campo histórico para ese intervalo. No describe el tiempo actual ni la evolución de cada tormenta. Un reanálisis combina observaciones con un modelo atmosférico. Las variables empleadas aquí son medias diarias de los campos de pronóstico de seis horas del sistema de reanálisis.

## Formato del mapa

El archivo tiene 524 288 bytes. Son 512 × 256 píxeles RGBA8 lineales e intercalados, sin cabecera ni conversión sRGB. Las filas se escriben desde el norte y las columnas empiezan en −180° y avanzan al este. Para el centro del píxel (x, y) se usa longitud 360° × (x + 0,5) / 512 − 180° y latitud 90° − 180° × (y + 0,5) / 256.

| Canal | Campo | Valor para el byte b |
|---|---|---|
| R | Temperatura del aire a 2 m | 0,5 × b − 64 °C |
| G | Componente del viento a 10 m, positiva hacia el este | 0,5 × (b − 128) m/s |
| B | Componente del viento a 10 m, positiva hacia el norte | 0,5 × (b − 128) m/s |
| A | Humedad relativa estimada a 2 m respecto al agua líquida | b / 255 |

El canal A representa una fracción. Los componentes de viento indican hacia dónde se desplaza el aire. Si la textura se lee como UNORM, la conversión se puede hacer directamente en GLSL.

```glsl
vec4 fields = texture(weatherMap, uv);
float celsius = 127.5 * fields.r - 64.0;
vec2 eastNorthMps = 127.5 * fields.gb - vec2(64.0);
float relativeHumidity = fields.a;
```

## Procedencia, derechos y atribución

El [catálogo de NOAA PSL](https://psl.noaa.gov/data/gridded/data.ncep.reanalysis2.html) describe las variables del NCEP–DOE AMIP-II Reanalysis. Los [metadatos del conjunto 30](https://psl.noaa.gov/cgi-bin/mddb2/mddb2.py?action=getDataset&datasetID=30) especifican que no hay restricciones de uso. La [política de NOAA PSL](https://psl.noaa.gov/data/help/) identifica como dominio público la información de servidores federales sin aviso contrario. Se pueden utilizar y redistribuir los datos acreditando su procedencia, sin atribuirse la autoría de la información original ni sugerir aprobación o afiliación. La textura y su procesamiento son derivados de SPACETIME y carecen de carácter oficial.

> Data/image provided by the NOAA Physical Sciences Laboratory, Boulder, Colorado, USA, from their website at https://psl.noaa.gov/.

Referencia del conjunto de datos — Kanamitsu, M., W. Ebisuzaki, J. Woollen, S.-K. Yang, J. J. Hnilo, M. Fiorino y G. L. Potter (2002), *NCEP–DOE AMIP-II Reanalysis (R-2)*, Bulletin of the American Meteorological Society, 83, 1631–1643.

El programa comprueba los SHA-256 de los cinco ficheros NetCDF de [NOAA PSL, medias diarias sobre malla gaussiana](https://downloads.psl.noaa.gov/Datasets/ncep.reanalysis2.dailyavgs/gaussian_grid/). Los nombres completos se forman añadiendo `.gauss.2024.nc` a cada prefijo.

| Prefijo | Variable de origen | Unidad |
|---|---|---|
| `air.2m` | Temperatura a 2 m | K |
| `uwnd.10m` | Viento zonal a 10 m | m/s |
| `vwnd.10m` | Viento meridional a 10 m | m/s |
| `shum.2m` | Humedad específica a 2 m | kg/kg |
| `pres.sfc` | Presión de superficie | Pa |

## Cálculo y limitaciones

La humedad relativa se deriva de cada media diaria con temperatura T en kelvin, presión de superficie p en pascales y humedad específica q. El programa aproxima la presión a 2 m por equilibrio hidrostático usando la temperatura virtual Tᵥ ≈ T × (1 + 0,61 q). Calcula la presión parcial de vapor a partir de q y la divide por la presión de saturación sobre agua líquida de [Murphy y Koop (2005), ecuación 10](https://doi.org/10.1256/qj.04.94).

```text
p₂ = p × exp(−9,80665 × 2 / (287,05 × Tᵥ))
e  = q × p₂ / (0,622 + 0,378 q)
HR = limitar(e / eₛ(T), 0, 1)
```

Calcular HR a partir de medias introduce un error por la relación no lineal entre temperatura y saturación. Para los cuatro días, 4110 de 72 192 celdas diarias superaban el 100 % en este cálculo y quedaron limitadas al 100 %. La referencia de saturación se mantiene sobre agua líquida también por debajo de 0 °C.

Se promedian los cuatro campos diarios sobre la malla T62 original de 192 × 94 puntos, sin valores ausentes. Las anomalías de viento de signos opuestos se compensan en la media vectorial. Se interpola de forma bilineal considerando las latitudes reales de la malla gaussiana. La longitud es periódica y las últimas filas se prolongan desde ±88,542° hasta los polos. La resolución de la textura no añade información meteorológica a la malla original. No se generaron datos aleatorios para completar ninguno de los canales.

La temperatura interpolada varía entre −64,501 y 34,685 °C. Tres texeles antárticos quedaron limitados a −64 °C por el formato. El viento zonal abarca de −16,23 a 18,08 m/s y el meridional de −21,65 a 15,31 m/s. El error del redondeo fuera de las saturaciones es como máximo 0,25 °C, 0,25 m/s y 0,197 puntos porcentuales de humedad. El modelo no resuelve microclimas, lluvia, tornados ni perfiles verticales a partir de estos cuatro valores.

## Regeneración y pruebas

Se requiere Python 3.11 o posterior con NumPy y netCDF4. La APK funciona con el archivo ya empaquetado. La descarga de los originales ocupa alrededor de 85 MB en `build/weather`.

```sh
python3 -m venv build/weather-env
build/weather-env/bin/python -m pip install numpy==2.3.5 netCDF4==1.7.6 cftime==1.6.7
build/weather-env/bin/python tools/weather.py --self-test
build/weather-env/bin/python tools/weather.py
build/weather-env/bin/python tools/weather.py --offline --check
```

Las pruebas incorporadas verifican la presión de saturación a 0 y 20 °C, el signo de las componentes, la cuantización, la continuidad de la longitud, la orientación y la interpolación de las latitudes. También se validan fechas UTC, intervalos de 24 horas, alturas, unidades, cobertura, escala y los siguientes puntos de control en la textura final. Los datos representan celdas de un modelo global, sin equivalencia con estaciones meteorológicas locales.

| Región | Columna y fila desde cero | T (°C) | Este (m/s) | Norte (m/s) | HR |
|---|---|---:|---:|---:|---:|
| Atlántico tropical | 179, 100 | 26 | −6,5 | −1 | 78,8 % |
| Amazonía | 170, 132 | 26 | 0 | 0 | 98,4 % |
| Oklahoma | 117, 77 | 15 | −2,5 | 0,5 | 62,0 % |
| Sicilia | 277, 74 | 15,5 | 1 | −2,5 | 75,7 % |

Se compararon además los 131 072 texeles de temperatura y de cada componente del viento con una interpolación independiente mediante `scipy.interpolate.RegularGridInterpolator`. La comparación de esos tres canales tras redondear produjo cero diferencias. La prueba `--offline --check` compara los cuatro canales con el archivo distribuido, sin sobrescribirlo.

SHA-256 de la versión empaquetada [`weather.rgba`](../app/src/main/assets/weather.rgba) — `b6d76e62bd0291857fd3fed6c66142cec7853f3c165bada9fd5a10f371140345`.
