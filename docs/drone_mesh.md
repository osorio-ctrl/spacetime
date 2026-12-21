# Fotogrametría de dron

Los cuatro escenarios contienen mallas y atlas de color obtenidos a partir de fotografías aéreas. Cada modelo se presenta en su propio sistema local. Las fichas de los autores documentan el empleo de drones. No hay una restitución topográfica independiente ni puntos de control que permitan garantizar distancias o posiciones de precisión.

| Archivo en `app/src/main/assets` | Autor y obra original | Registro y procedencia |
| --- | --- | --- |
| `photogram1.bin` | [continuumtoon · Avenue Rd - Drone Photogrammetry](https://sketchfab.com/3d-models/avenue-rd-drone-photogrammetry-4b2c77fad2ae4c8e90babc018e16a3b8) | [Zenodo 10324567](https://doi.org/10.5281/zenodo.10324567). Procesado de 128 imágenes con RealityCapture. El autor no identifica la ciudad. |
| `photogram2.bin` | [Sabathius · Old mining complex](https://sketchfab.com/3d-models/old-mining-complex-9bf88ff4db394c48b39cfe7e2a84814d) | [Zenodo 10354412](https://doi.org/10.5281/zenodo.10354412). El autor describe un levantamiento con dron y señala que faltan partes del complejo. Ubicación sin confirmar. |
| `photogram3.bin` | [ivanfrattina · Drone photogrammetry of an italian clock tower](https://sketchfab.com/3d-models/drone-photogrammetry-of-an-italian-clock-tower-413329fe25b14706bcfbd13f0b0fd13a) | [Zenodo 10233326](https://doi.org/10.5281/zenodo.10233326). Campanario de Fontane, provincia de Treviso, Italia. El [núcleo de Fontane](https://it.wikipedia.org/wiki/Fontane_(Villorba)) está aproximadamente en 45,7067° N y 12,2433° E. Es una referencia de la localidad. |
| `photogram4.bin` | [santennio · 220109 Castello di Alvito - DJI Mini 2](https://sketchfab.com/3d-models/220109-castello-di-alvito-dji-mini-2-567820f16630497f9e9b1a9282605303) | [Zenodo 10325758](https://doi.org/10.5281/zenodo.10325758). Unas 320 tomas con DJI Mini 2 del 7 de enero de 2022. [Castello Cantelmo de Alvito](https://it.wikipedia.org/wiki/Castello_Cantelmo_(Alvito)), Italia, aproximadamente 41,6920° N y 13,7403° E. |

Los cuatro archivos GLB declaran [Creative Commons Atribución 4.0 Internacional](https://creativecommons.org/licenses/by/4.0/deed.es) en `asset.extras.license`. Se conservan autores, enlaces, licencia y descripción de las modificaciones en `photogram-credits.txt`, incluido junto con los binarios. El conversor descarga las copias de [Objaverse 1.0](https://huggingface.co/datasets/allenai/objaverse) y verifica el SHA-256 antes de procesarlas. Los originales descargados se cotejaron con el tamaño y la suma MD5 publicados en Zenodo.

## Escala y limitaciones

| Modelo | Dimensiones locales X × Y × Z | Vértices | Triángulos originales | Triángulos empaquetados |
| --- | ---: | ---: | ---: | ---: |
| Avenue Rd | 184,49 × 33,42 × 184,20 | 237 564 | 349 874 | 290 000 |
| Complejo minero | 245,72 × 66,12 × 271,10 | 133 544 | 499 802 | 179 961 |
| Campanario | 3,49 × 14,53 × 4,24 | 527 112 | 188 804 | 188 804 |
| Alvito | 103,85 × 32,60 × 114,58 | 56 938 | 99 999 | 99 999 |

El visor supone metros para las unidades locales. En Avenue Rd se deshizo el factor uniforme de presentación de 0,0339057483 aplicado al nodo raíz. Las demás mallas conservan las escalas de los archivos. El origen horizontal es el centro de la caja envolvente, Y crece hacia arriba y la cota mínima equivale a cero. Los ejes horizontales corresponden a los modelos y no garantizan alineación con el norte.

La reconstrucción conserva los huecos, regiones recortadas, superficies lisas y errores de textura de los originales, sobre todo bajo los árboles, en las fachadas ocluidas y junto al perímetro de cada vuelo. La iluminación de las tomas forma parte de los atlas. Los vehículos, edificios y vegetación son estáticos.

## Regeneración

El juego de datos ya está empaquetado. Regenerarlo requiere Python, un compilador C++ para la dependencia de simplificación y conexión sólo para las descargas iniciales. Se probó con Python 3.12, NumPy 2.3.5 y Pillow 13.0.0.

```sh
python3 -m venv .venv-drone
. .venv-drone/bin/activate
CC=gcc CXX=g++ python3 -m pip install numpy Pillow meshoptimizer==0.2.30a0
python3 tools/drone_mesh.py
```

Se puede pasar `--cache RUTA` para conservar los originales y `--out RUTA` para escribir en otro directorio. La caché predeterminada es `build/drone` y usa el número de Zenodo como nombre de cada GLB.

El conversor aplica las transformaciones del árbol glTF, conserva las costuras UV al eliminar duplicados exactos y reduce únicamente los dos primeros modelos con meshoptimizer. Convierte el atlas de cada archivo a RGB8, conserva sus 1024 × 1024 píxeles y mantiene el orden vertical original.

El formato binario MSH1 usa orden de bytes little-endian. Contiene la firma ASCII `MSH1`, dos enteros `uint32` con las cantidades de vértices e índices, cinco `float32` por vértice en orden X, Y, Z, U, V, la lista de índices `uint32` en tríos y los bytes RGB sin cabecera. Los cuatro binarios ocupan 40 791 288 bytes en total antes de la compresión de la APK.
