# Ciudades de papel · 0.1.37

![Casas, altillo, biblioteca y estación en el motor del Atlas](capturas/maquetas37/atlas.jpg)

En **☰ → Ciudades → Modelos urbanos** elige una localidad. Los accesos a edificios mueven la cámara dentro de la misma ciudad. Las opciones de **Interiores de la ciudad** recuerdan qué dirección visitaste mientras sigas en esa ciudad. Pulsa de nuevo una categoría para ir a la siguiente dirección. **Recorrer interiores** alterna las ocho categorías. En el interior puedes elegir **Jugar con Luna**.

## Qué explorar

- **Casas de papel** muestra cinco casas adosadas. La casa central tiene un ventanal de doble altura. Desde **Casa con altillo**, avanza hacia la derecha hasta la escalera y sube los 18 peldaños. La segunda hilera está al otro lado del centro urbano.
- **Biblioteca de los arcos** tiene un ventanal radial, estanterías en dos alturas, balaustradas, lámparas, mesas y libros. La galería superior es decorativa.
- **Galería** expone dos miniaturas de la colección de escaneos. La pareja depende de la localidad.
- **Estación elevada** coloca la cámara en el andén. Hay dos estaciones, dos vías de 1,435 m de ancho entre carriles y dos trenes de tres coches. Cada uno recorre 640 m entre terminales en 44 segundos y se detiene seis segundos. El recorrido es simulado y los trenes aún no admiten pasajeros.
- **Barrio del campanario** permite ver la iglesia, la plaza y el entorno desde arriba.

## Datos y generación

El catálogo de **Maquetas de escaneos 3D** incluye nueve reconstrucciones. Los [créditos de los autores](../app/src/main/assets/paper-credits.txt) acompañan al APK y enlazan cada modelo original y su registro de Zenodo. Los modelos se distribuyen bajo [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

| Pieza | Parte capturada |
| --- | --- |
| [West Sussex](https://doi.org/10.5281/zenodo.10222143) | Vivienda y jardín |
| [New Waverly](https://doi.org/10.5281/zenodo.10296798) | Iglesia y parcela |
| [St Lawrence](https://doi.org/10.5281/zenodo.10309193) | Iglesia con torre |
| [Superior](https://doi.org/10.5281/zenodo.10229358) | Conjunto parroquial |
| [Wellington](https://doi.org/10.5281/zenodo.10330662) | Arco y escultura |
| [Lucerna](https://doi.org/10.5281/zenodo.10300250) | Relieve del león |
| [Eim Ya Kyaung](https://doi.org/10.5281/zenodo.10367189) | Templo en Bagan |
| [Žatec](https://doi.org/10.5281/zenodo.10293102) | Sala superior de la torre de la sinagoga |
| [Game Over VideoGames](https://doi.org/10.5281/zenodo.10305066) | Fragmento de exposición del museo |

Wellington y Lucerna tienen ubicaciones aproximadas en el globo. Los otros siete se buscan por nombre. Las maquetas conservan huecos y zonas incompletas de las capturas, y la simplificación sacrifica parte del color y del relieve fino. Se inspeccionan desde la cámara libre. Su escala depende de la fuente. Los interiores transitables y la galería de la ciudad son diseños generados.

La latitud, la longitud y la población determinan la semilla y el perfil urbano de las 7.292 localidades del catálogo. El [generador](../native/urban.hpp) combina siete estilos regionales con cubiertas, miradores, cornisas, balcones, toldos, chimeneas y otros elementos. La distribución de calles es simulada. Se conservan los barrios cartografiados y vuelos de dron como destinos separados en el menú.

En parcelas seleccionadas de al menos 10 × 10 m, el [plano interior](../native/shopfront.inl) reserva un paso entre la entrada, el escaparate y una segunda estancia. Varían la partición, el lado del mobiliario, la posición del expositor, las tintas, los objetos y el uso. Hay viviendas, sastrerías, cafeterías, librerías, estudios de pintura, salas de exposición, floristerías y tiendas de discos. Se reutilizan muebles y algunas plantas. Los edificios lejanos y muchas plantas altas conservan geometría cerrada para limitar el coste en Android.

## Reproducción

El conversor usa Python, NumPy, Pillow y meshoptimizer 0.2.30a0. Descarga los GLB seleccionados de Objaverse, verifica el SHA-256, suelda las costuras, reduce cada malla a unos 14.000 triángulos y codifica coordenadas de 16 bits y pigmento por vértice en PCF1. La aplicación incluye el resultado para jugar sin red.

```sh
python3 tools/paper_sites.py build/surveys
bash tools/test_cpu.sh
```

La [prueba de ciudad](../tests/papertown.cpp) genera doce muestras con pendientes y poblaciones distintas, añade mobiliario urbano y tráfico y verifica 1.300 recorridos centrales por dos puertas, las escaleras, el arranque de Luna, las vías y las nueve mallas. Estas muestras dieron de 88 a 128 locales por ciudad. La prueba cubre los recorridos indicados y deja pendientes las colisiones fuera de esos caminos y la medición de rendimiento en teléfonos.
