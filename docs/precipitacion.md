# Precipitación en coordenadas locales

La implementación actual en `shaders/precipitation.glsl` sustituye los trazos de cámara descritos en las primeras notas de atmósfera y clima. Las gotas, los copos y los granos son una reconstrucción visual procedural. Los catálogos aportan condiciones de referencia en las visitas meteorológicas terrestres. La forma de cada temporal y las partículas individuales son simuladas.

## Controles y recorridos

| Pantalla | Control | Prueba de captura |
|---|---|---|
| Ciudades | Elegir localidad, A pie de calle, Lluvia | `--gesture 30 1 0 --gesture 30 -1 0 --gesture 32 1 0` |
| Ciudades | Interior de una casa, Lluvia | `--gesture 30 1 0 --gesture 30 -9 0 --gesture 32 1 0` |
| Ciudades | Tornado, Huracán o Despejado | `--gesture 32 2 0`, `--gesture 32 3 0` o `--gesture 32 0 0` después de elegir localidad |
| Cielos | Frente de lluvia en la Tierra | `--gesture 29 4 4` |
| Cielos | Mismo perfil en Marte, polvo arrastrado por el viento | `--gesture 29 4 5` |
| Tierra dinámica | Río, cascada y lago o Deslizamiento de tierra | `--gesture 27 2 0` o `--gesture 27 4 0` |
| Tierra dinámica | Tormenta eléctrica, Tormenta de arena o Nieve | `--gesture 27 6 0`, `--gesture 27 7 0` o `--gesture 27 8 0` |

En las ciudades la humedad evoluciona al cambiar de estado. Para comprobar el paralaje, pausa el tiempo y desplaza la cámara lateralmente. Las gotas cercanas deben cambiar de posición aparente más que las lejanas. Compara también el interior de una vivienda y la calle. En el interior la lluvia debe verse a través de las aberturas al exterior. Las gotas no deben cubrir muebles ni atravesar techos.

## Modelo

Cada rayo recorre una retícula tridimensional mediante DDA. Las celdas cúbicas miden 0,89 m para lluvia, 0,60 m para nieve y 0,71 m para polvo. Una función determinista asigna posición y tamaño a cada partícula. El campo se traslada en metros con el viento y una velocidad vertical de 9,4 m/s para lluvia, 1,32 m/s para nieve o 0,42 m/s de sedimentación para polvo. Los copos oscilan durante el descenso. La trayectoria visible de cada partícula corresponde a una exposición breve. Al rotar la cámara el rayo cambia y la posición de la partícula sigue en el mundo.

En la ciudad el límite superior de la lluvia desciende de 1130 m a 310 m al desarrollarse el tornado. El frente del panorama terrestre usa una base a 1000 m. En las vistas meteorológicas se usa la base de la capa volumétrica con mínimos de 1370 m para la tormenta y 1690 m para la nieve. El polvo ocupa una capa próxima al terreno. El paisaje hidráulico aplica el viento local y activa chubascos en los dos escenarios de interior continental según la humedad. Las escenas costeras mantienen el oleaje y la espuma.

Cada fragmento termina el recorrido en la primera intersección visible. En ciudad se consulta además la altura máxima del edificio bajo cada gota y ligeramente a barlovento. Los anillos de impacto en las superficies mojadas se generan en coordenadas del suelo. Son independientes de las trayectorias individuales. La vista amazónica combina un volumen de cortinas de lluvia a distancia con la retícula cercana.

## Calidad, pruebas y límites

Se recorren como máximo 10, 15 o 20 celdas según el perfil gráfico. La lluvia próxima alcanza unos 6, 9 o 12 m. A mayor distancia predominan la bruma y los volúmenes de nube. El campo usa una velocidad terminal aproximada y no conserva masa de agua ni modifica el caudal hidráulico. La oclusión por altura máxima puede cubrir de más bajo puentes y voladizos. El radio óptico de cada partícula está ampliado para pantallas pequeñas.

Para compilar y reproducir una prueba fuera de pantalla desde la raíz del proyecto, con el entorno Vulkan preparado, se puede ejecutar

```sh
tools/build_capture.sh build/captura
build/captura/render --scene 1 --shaders build/captura/spv \
  --gesture 30 1 0 --gesture 30 -1 0 --gesture 32 1 0 \
  --advance 36 --dt .05 --width 288 --height 400 --out calle.png
```

Validación con `glslangValidator -V` y `spirv-val` de los cuatro fragment shaders que incluyen el módulo. Se revisaron capturas de calle, vivienda, frente terrestre, cascada, tormenta eléctrica, arena y nieve en Vulkan con llvmpipe. El tiempo de GPU y la temperatura del Galaxy S25 FE siguen pendientes de medición.
