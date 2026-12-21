# Personajes · 0.1.25

Desde el Atlas, pulsa **☰ → Personajes**. Vuelve a abrir ☰ para elegir **Ellen · V2**. Usa **Movimiento → Estático** para inspeccionar el GLB en su postura original. **Encuadre** permite ver el retrato, el cuerpo, una mano o el perfil. Arrastra para girar. Con dos dedos puedes acercarte o desplazar la cámara. **Volver al Atlas** regresa a la Tierra. Las opciones se conservan durante la sesión.

## Ellen · V2

[Vídeo del motor Vulkan](capturas/personajes/ellen.mp4) · [Índices por malla y SHA-256](capturas/personajes/indices.txt) · [Pruebas](capturas/personajes/pruebas.txt)

| Tres cuartos | Perfil | Malla | Cuerpo | Mano |
|---|---|---|---|---|
| ![Retrato](capturas/personajes/e0.png) | ![Perfil](capturas/personajes/e1.png) | ![Triángulos](capturas/personajes/e5.png) | ![Cuerpo](capturas/personajes/e2.png) | ![Mano](capturas/personajes/e3.png) |

El modelo mantiene sus seis mallas, seis materiales, 43.101 vértices, 35.350 triángulos y 263 articulaciones. Los índices de cada primitiva conservan su orden y orientación. Al dibujar se suma el desplazamiento de cada malla dentro del búfer conjunto. Se mantienen los atributos originales de posición, normal, UV, articulaciones y cuatro pesos. Para trabajar en metros se aplica una escala uniforme de 0,026 y una traslación vertical hasta el suelo.

El GLB ya viene triangulado. **Malla** muestra las aristas de los triángulos originales. **Pesos y esqueleto** colorea la influencia dominante y superpone el árbol articular. **UV** proyecta un damero. Las tres imágenes originales se empaquetan sin remuestreo en cuadrantes de un atlas de 4096 × 4096 con mipmaps. La aplicación reserva esa textura en la GPU al mostrar V2 y la libera al salir. El sombreado, la luz y la lluvia proceden del motor.

El archivo carece de clips. La aplicación calcula la postura a partir del movimiento del estudio y aplica las rotaciones a la jerarquía original. Las piernas usan cinemática inversa y la falda, el pelo, las cintas y la cola siguen sus propias cadenas. El modo estático lee directamente los vértices de reposo. Los controles de vestuario y peinado quedan ocultos en V2 para conservar el traje y el cabello originales. La vista de cuerpo ajusta el encuadre a la extensión lateral de la cola.

## Mujer · V1 y Hombre

[Vídeo del estudio](capturas/personajes/personajes.mp4) · [Movimiento](rig25.md) · [Vestuario](vestuario25.md) · [Archivos Blender](blender25.md)

| Mujer · V1 | Bob | Ondas | Hombre | Puntas | Moño |
|---|---|---|---|---|---|
| ![Coleta](capturas/personajes/f00.png) | ![Bob](capturas/personajes/f01.png) | ![Ondas](capturas/personajes/f02.png) | ![Flequillo](capturas/personajes/f10.png) | ![Puntas](capturas/personajes/f11.png) | ![Moño](capturas/personajes/f12.png) |

La V1 femenina incorpora la cabeza, el cuello, los brazos y las manos de David Onizaki. Se cotejaron las esquinas y UV con la fuente de Blender para recuperar los cuadriláteros. Se ajustó la base del cuello por debajo de la mandíbula para que entrase en el cuello de la chaqueta. La cara mantiene sus proporciones y se usa su textura a 1024 × 1024. Los brazos se adaptaron a la postura de referencia. El relieve facial masculino se apoya en datos de MakeHuman. Cada figura tiene 21 articulaciones, tres peinados fijos y adaptaciones de 22 conjuntos compartidos. Los volúmenes vestidos reemplazan la anatomía tapada. El estudio está separado del Atlas.

![Vestuario femenino](capturas/personajes/looks0.jpg)
![Vestuario masculino](capturas/personajes/looks1.jpg)

## Procedencia y reconstrucción

* [Ellen Joe v3 (maid) ZZZ SFM](https://sketchfab.com/3d-models/ellen-joe-v3-maid-zzz-sfm-0ecb3d69e0fe428ba78973ce03a81aef) de [Someone](https://sketchfab.com/phamnguyenduyhieu9680), licencia [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) declarada en el GLB proporcionado. Ellen Joe pertenece a Zenless Zone Zero de HoYoverse. Se acredita la declaración del publicador. No se ha verificado una autorización independiente del titular del personaje.
* [Genshin Style Anime Female Base Mesh For Blender](https://sketchfab.com/3d-models/genshin-style-anime-female-base-mesh-for-blender-c2d6727e8c9742feb9a4a3bccac6e0e0) de [David Onizaki](https://sketchfab.com/donizaki), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Las adaptaciones se indican en la sección V1 y en los créditos incluidos en la APK.
* [Malla base de MakeHuman](https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/3dobjs/base.obj), [CC0](https://creativecommons.org/publicdomain/zero/1.0/). Se extrajo un campo de profundidad simétrico con `tools/face_depth.py`.

El repositorio contiene los datos que consume la APK. Para repetir la importación desde los archivos originales se requiere Python con NumPy, SciPy, Pillow y Blender 4.3.2. El exportador de V2 usa la pose de enlace del archivo y comprueba los índices, UV, pesos, texturas y la malla evaluada tras reabrir el proyecto.

```sh
python3 tools/import_ellen.py ellen_joe_v3_maid_zzz_sfm.glb
python3 tools/export_ellen.py ellen_joe_v3_maid_zzz_sfm.glb
python3 tools/import_face25.py genshin_style_anime_female_base_mesh_for_blender.glb "Anime Base Female.blend"
python3 tools/import_body25.py genshin_style_anime_female_base_mesh_for_blender.glb "Anime Base Female.blend"
python3 tools/export_actors.py
```

## Pruebas y límites

```sh
tools/test_cpu.sh
tools/build_capture.sh build/v25
tools/film_ellen.sh build/v25
tools/film_characters.sh build/v25
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell am instrument -w -e characters yes org.spacetime.test/org.spacetime.OrbitProbe
```

Los vídeos y tablas de imágenes de arriba son lecturas directas de Vulkan en Linux con llvmpipe. Se codificaron a 24 imágenes por segundo de simulación. Las mediciones de los registros corresponden a renderizado por software, con carga concurrente variable. No se midieron FPS, consumo, memoria ni temperatura en un Galaxy S25 FE.

Se comprobaron 132 combinaciones de modelo, peinado y conjunto de la primera versión y 300 poses de V2. La prueba de V2 contrasta la postura estática, los atributos, el número de caras por material, la validez de los índices y las longitudes articulares. No hay un solucionador continuo de colisiones de tela. Puede haber solapes en una zancada larga, al levantar los brazos o al girar accesorios. El agua y la tela reaccionan mediante aproximaciones. No hay gestos independientes de los dedos ni expresiones en la cara importada. No se ha activado generación aleatoria de proporciones ni se afirma que las figuras reproduzcan al 100 % una fotografía.

## Capturas del emulador Android

La secuencia instrumentada en Android 11 x86-64 con SwiftShader abrió el estudio, cambió de figura, peinado, vestuario, movimiento y modo de inspección, eligió V2 y volvió al Atlas. Se revisaron once capturas de 360 × 640. La compilación de depuración usada aquí precede a los últimos ajustes de falda en movimiento y encuadre lateral de la cola. El vídeo Vulkan de V2 incluye esos ajustes. En las primeras ejecuciones sin aceleración se interrumpieron dos pruebas, una por memoria del anfitrión y otra por un aviso del sistema que quitó el foco al botón del menú. Se repitió la secuencia completa después de liberar recursos y recuperar el foco.

| Menú | Retrato V2 | Cuerpo V2 | Regreso |
|---|---|---|---|
| ![Personajes](capturas/personajes/android/controls.png) | ![Ellen](capturas/personajes/android/ellen.png) | ![Atuendo original](capturas/personajes/android/ellen-body.png) | ![Atlas](capturas/personajes/android/return.png) |
