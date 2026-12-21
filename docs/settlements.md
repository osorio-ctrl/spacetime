# Localidades de la Tierra

El catálogo reúne 7.292 localidades, incluidas 1.193 con estimaciones inferiores a 10.000 habitantes. Hay 224 etiquetas distintas de país o territorio. La selección cartográfica de Natural Earth favorece centros de importancia regional y deja fuera muchas localidades pequeñas.

## Origen y precisión

- [Natural Earth, Populated Places 1:10m, versión 5.1.2](https://naturalearth.s3.amazonaws.com/10m_cultural/ne_10m_populated_places.zip) proporciona coordenadas geográficas WGS 84, nombres en español y población. La escala es 1:10.000.000. Las seis cifras decimales conservan la representación de origen, sin garantizar precisión de calle.
- [Natural Earth, Admin 0 Countries 1:10m, versión 5.1.1](https://naturalearth.s3.amazonaws.com/10m_cultural/ne_10m_admin_0_countries.zip) aporta las etiquetas en español mediante la clave ADM0_A3. El script completa los tres códigos sin correspondencia directa, SSD, SJM y TKL.
- Ambas capas se distribuyen en [dominio público](https://www.naturalearthdata.com/about/terms-of-use/). Las etiquetas reflejan la convención cartográfica de la fuente.

La columna POP_MAX sirve para ordenar y estimar la escala relativa de los asentamientos. Natural Earth combina estimaciones de LandScan y datos metropolitanos de Naciones Unidas para grandes ciudades. Los valores corresponden a distintas fechas y delimitaciones, por lo que no deben interpretarse como censos municipales actuales. Se excluyeron las estaciones científicas y meteorológicas, los lugares históricos y los registros sin población positiva.

Estos datos sitúan un punto por localidad. El fichero carece de trazados viales, elevación, huellas de edificios o fotografías. Los barrios que se generan a partir del catálogo son ilustraciones procedurales.

## Mobiliario y obras

En la simulación de calle, `native/street.hpp` usa la misma topografía que `native/urban.hpp`. Los ejes de calzada están espaciados 90 m entre sí. El ancho de circulación y estacionamiento es de 15 m en avenidas y 10 m en las demás vías. Las marcas siguen los cambios de pendiente. El detalle aumenta en el centro del barrio con farolas, pasos peatonales, semáforos, bolardos, hidrantes, marquesinas y desagües. La semilla geográfica varía el estacionamiento de los vehículos.

El solar de obra incluye una grúa torre, una excavadora y una estructura de hormigón. El trazado, el sentido de circulación, las obras y el estado de los semáforos son ejemplos estáticos comunes a los distintos destinos. Las capturas aéreas con relieve y los escaneos se consultan por separado.

## Reproducción y formato

Desde la raíz del repositorio, Python 3 y su biblioteca estándar bastan para regenerar el catálogo. El script comprueba el SHA-256 de ambos ZIP antes de procesarlos. Con copias locales, se conservan los nombres originales de descarga.

```sh
python3 tools/settlements.py
python3 tools/settlements.py --local /ruta/a/los/zip
python3 tools/settlements.py --check
```

Los dos primeros comandos son alternativas. El tercero valida únicamente el recurso empaquetado, sin red. El resultado de referencia para `app/src/main/assets/towns.bin` ocupa 334.655 bytes y su SHA-256 es `daab2ac458d3b1d1ddc1fd4684d85f79e6fc82b57b1a7e8f251bdfb5c0e28347`.

El fichero es texto UTF-8 normalizado a NFC, sin cabecera ni marca de orden de bytes. Cada registro termina en LF y contiene cinco campos separados por tabuladores. Se conserva el orden de origen en los empates de población. La tabla siguiente cuenta desde cero. Kotlin y C++ usan la clave de selección igual al índice más uno. Por ejemplo, la acción 30 con clave 46 abre Madrid. Los índices pueden cambiar si se actualizan los datos.

| Índice | Latitud norte en grados | Longitud este en grados | Población estimada | Localidad | País o territorio |
|---:|---:|---:|---:|---|---|
| 0 | 35.686963 | 139.749462 | 35676000 | Tokio | Japón |
| 2 | 19.444388 | -99.132934 | 19028000 | Ciudad de México | México |
| 45 | 40.401972 | -3.685298 | 5567000 | Madrid | España |
