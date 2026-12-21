# Aeropuertos y pistas

El catálogo local incluye **16 355 pistas de 12 793 aeródromos** y 233 códigos de país o territorio. Cada fila representa una pista física con dos extremos. Un aeropuerto con varias pistas aparece varias veces. El catálogo ocupa 1 597 925 bytes antes de la compresión de la APK.

## Fuente, derechos y alcance

[OurAirports](https://ourairports.com/data/) publica sus datos en el dominio público, sin garantía de exactitud ni de idoneidad para un uso concreto. Se usaron [airports.csv](https://github.com/davidmegginson/ourairports-data/blob/f197478cd89b8b81005f61ebaf4dd42b5d9a8a49/airports.csv) y [runways.csv](https://github.com/davidmegginson/ourairports-data/blob/f197478cd89b8b81005f61ebaf4dd42b5d9a8a49/runways.csv) de la misma revisión. El [diccionario del proveedor](https://ourairports.com/help/data-dictionary.html) especifica el significado de los campos.

Es una recopilación colaborativa con cobertura desigual. La marca de pista abierta y las luces reflejan lo registrado en esa revisión. El catálogo no recibe avisos operativos ni cambios en tiempo real. **Uso exclusivo para visualización y simulación. No sirve para navegación aérea.**

El archivo conserva los datos publicados del aeródromo, las dimensiones de la pista y los identificadores de sus extremos. Las posiciones centrales y las orientaciones se calculan a partir de las coordenadas de estos extremos. OurAirports no proporciona en esta tabla las geometrías de terminales, hangares, calles de rodaje, balizas individuales, relieve local ni tráfico. Los detalles adicionales que genere la escena son interpretaciones.

## Selección y geometría

[airfields.py](../tools/airfields.py) une las tablas por la clave interna del aeropuerto y comprueba además el identificador visible. Se seleccionan aeropuertos grandes, medianos y pequeños, con pistas que el proveedor no marca como cerradas. Se descartan superficies `WATER` o `WTR` y designadores terminados en W, indicativos de pistas de agua.

Se requieren ambos extremos, sus designadores y medidas explícitas. El filtro de plausibilidad conserva longitudes de 45 a 6 000 m y anchos de 2 a 200 m menores o iguales que la longitud. La distancia entre extremos debe concordar con la longitud publicada dentro del mayor de dos márgenes, 15 m o el 10 %. El centro debe quedar a menos de 4 km del punto del aeropuerto o de una vez y media la longitud de la pista si esta cifra es mayor. Estos límites son decisiones del importador y pueden excluir pistas válidas.

Para los pares de extremos idénticos se conserva la fila cuya longitud declarada se aproxima más a la distancia entre ellos. En esta revisión, K1M2 y MS10 compartían exactamente las coordenadas de ambos extremos. El criterio conservó la pista de K1M2. La ausencia de una pista en la selección no implica que haya dejado de existir.

Los extremos se sitúan en el elipsoide WGS84, con semieje mayor de 6 378 137 m y aplanamiento 1/298.257223563. Se convierte a coordenadas cartesianas geocéntricas y se devuelve el punto medio de la cuerda a latitud y longitud geodésicas. Así se evita promediar longitudes a través del antimeridiano. El azimut se obtiene proyectando el vector del extremo `le` al `he` sobre el este y norte locales del centro. El número pintado en la pista puede diferir del rumbo geográfico.

## Archivo y API

[airfields.tsv](../app/src/main/assets/airfields.tsv) usa UTF-8, tabuladores, finales de línea LF y ninguna cabecera. Los índices empiezan en cero. El orden es tamaño del aeropuerto, identificador, longitud descendente e identificador interno de la pista. Si se cambia la revisión, los índices pueden variar.

| Posición | Campo en C++ | Convención |
| ---: | --- | --- |
| 0 | `name` | Nombre del aeropuerto |
| 1 | `code` | Identificador de OurAirports, ICAO si está disponible |
| 2, 3 | `lat`, `lon` | Centro en grados, norte y este positivos |
| 4 | `heading` | Grados en sentido horario desde el norte verdadero, intervalo [0, 360) |
| 5, 6 | `length`, `width` | Dimensiones publicadas en metros, 1 pie = 0.3048 m |
| 7 | `runway` | Dos designadores, por ejemplo `09L/27R` |
| 8 | `country` | Código de dos letras de país o territorio |
| 9 | `iata` | Código IATA si existe |
| 10 | `surface` | Texto o código original en mayúsculas, vacío si falta |
| 11 | `lighted` | 1 indica que figura iluminación |
| 12 | `elevation` | Elevación del aeródromo en metros sobre el nivel medio del mar, vacío si se desconoce |

La longitud incluye la superficie física completa según el proveedor. Las distancias útiles de despegue y aterrizaje pueden ser menores. Hay 68 filas sin elevación. En C++ se representan mediante `NaN`. La altura de referencia es común al aeródromo y no describe la pendiente de la pista.

[city::Airfields](../native/airfields.hpp) conserva el orden del TSV. `nearest(lat,lon)` devuelve el índice de la pista cuyo centro tiene menor distancia angular a la consulta. Para ello compara distancias de cuerda entre vectores unitarios. Devuelve −1 cuando el catálogo está vacío o las coordenadas son inválidas. La búsqueda no determina qué pista es apta para una aeronave.

## Reproducción y comprobaciones

Desde la raíz del proyecto, con Python 3 y biblioteca estándar, la primera ejecución descarga los dos CSV con revisión fija. La segunda reutiliza la caché y compara los bytes sin modificar los activos.

```sh
python3 tools/airfields.py /tmp/spacetime-airfields
python3 tools/airfields.py /tmp/spacetime-airfields --check
g++ -std=c++20 -O2 -Wall -Wextra -Werror -Inative tests/airfields.cpp -o /tmp/check-airfields
/tmp/check-airfields
```

El importador valida SHA-256 de las dos entradas. Una repetición desde caché vacía produjo el mismo TSV con SHA-256 `f97c7e41e40c80e559451941246178b13449da2a1b2118daccd31548d65288a3`. Se contrastaron centros y azimuts con el cálculo geodésico WGS84 de PROJ mediante pyproj. Las diferencias numéricas máximas tras redondear fueron inferiores a 8 mm y 0.00051°. Esta comparación mide el cálculo sobre los extremos publicados, sin establecer la precisión de esos extremos en el terreno.

[La prueba nativa](../tests/airfields.cpp) pasó en Linux con C++20 y también con AddressSanitizer y UndefinedBehaviorSanitizer. Cubre el archivo completo, las paralelas de Heathrow, Madrid, Lukla, Ushuaia, el antimeridiano, el entorno del polo, los campos vacíos, las filas defectuosas y la recarga. Los casos sintéticos existen solo en el ejecutable de prueba.
