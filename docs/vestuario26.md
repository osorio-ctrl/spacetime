# Ellen · Vestuario 0.1.26

Entra en **☰ → Personajes**. Abre ☰ para elegir **Ellen · V2** y de nuevo para elegir **Vestuario**. Cada cambio encuadra el cuerpo completo. Arrastra para girar. El vestuario de la V1 queda separado. El botón Original sin cola recupera el traje de servicio y sus accesorios. La cola de tiburón está oculta en las seis opciones, también en la vista de malla.

[Vídeo Vulkan](capturas/vestuario26/vestuario.mp4) · [Pruebas](capturas/vestuario26/pruebas.txt) · [Modelo y créditos de la V2](personajes25.md)

| Gato estelar | Cuentos del bosque | Monarca |
|---|---|---|
| ![Sudadera](capturas/vestuario26/000000.png) | ![Peto](capturas/vestuario26/000001.png) | ![Vestido](capturas/vestuario26/000002.png) |
| Roble | Hojas de otoño | Original sin cola |
| ![Chaqueta](capturas/vestuario26/000003.png) | ![Parka](capturas/vestuario26/000004.png) | ![Original](capturas/vestuario26/000005.png) |

## Adaptación

Los cinco patrones se modelaron a partir de los dibujos proporcionados. Las referencias de Forest Tales, Monarch Butterfly y Falling Leaves llevan la marca Nyahallo / @nyahalloshop. El autor de las otras dos referencias no está indicado. Los diseños, los personajes y sus marcas corresponden a sus respectivos titulares. Las imágenes de referencia no se incluyen en la aplicación. Las vistas no dibujadas, las proporciones específicas del personaje, los tonos bajo distintas luces y el calzado son decisiones de adaptación. Se conservaron los zapatos del modelo.

Se conserva el archivo original de geometría y los atributos de la versión 0.1.25. La aplicación selecciona caras mediante una tabla de componentes. Deja fuera los 1.572 triángulos de la cola. Para cambiar el traje también oculta los accesorios de servicio y la ropa original. Se reutilizan el pelo, la cara, las manos, las piernas, los zapatos, el esqueleto y los pesos del personaje. Se cambia el material de las medias y se ocultan las caras completamente cubiertas en los pantalones cortos. El GLB no incluye un cuerpo completo bajo el traje. Las superficies auxiliares de las prendas cubren las zonas sin malla, incluidos hombros y parte del torso. Las caras del GLB siguen siendo triángulos. Los cinco patrones nuevos se guardan como cuadriláteros y se triangulan para dibujarlos.

## Movimiento y contacto

El movimiento de la prenda combina pesos de huesos en la postura de enlace con seis grupos de respuesta elástica. Los anclajes transmiten aceleración a las mangas, bajos, cordones y accesorios. Se aplican gravedad, viento, un término de flotación y amortiguación dependiente de la humedad. El solver integra subpasos de hasta 1/180 s. La pose estática en calma permite revisar el corte sin viento.

Las mangas y los pantalones se apoyan en cápsulas que siguen las extremidades. Las faldas usan un contorno horizontal por altura calculado a partir de los muslos, las pantorrillas y, en el vestido largo, los pies. Monarca añade restricciones de separación entre puntos de paneles sucesivos, ordenados desde el forro. La prueba recorre las seis opciones y cinco modos de movimiento. Comprueba la validez numérica, las áreas en reposo, los índices activos, la máscara de la cola y las distancias entre los pares registrados. Las 1.193.000 comprobaciones de separación corresponden a esos pares en 100 poses de Monarca.

Esta aproximación no verifica todos los cruces posibles entre triángulos ni garantiza la ausencia de defectos gráficos. Pueden producirse solapes entre detalles cosidos, puños, manos o capas en poses extremas y al cambiar de movimiento. Los volúmenes, bordados, acoples de hombro, forros y reversos son aproximaciones tridimensionales a los dibujos. El archivo de Blender conserva los patrones, los colores, los UV, los pesos, los modificadores de visibilidad y los esqueletos. El movimiento de la ropa se calcula en el motor.

## Reproducción

La APK se compila con los datos ya generados en el repositorio. Para reconstruirlos con Python, NumPy y SciPy, y ejecutar la validación y el vídeo en Linux con Vulkan y FFmpeg, usa estos comandos.

```sh
python3 tools/ellen_parts.py
python3 tools/looks.py
tools/test_cpu.sh
tools/build_capture.sh build/v26
tools/film_fashion.sh build/v26
```

Para obtener las cinco colecciones de Blender 4.3.2, usa el GLB de la versión anterior.

```sh
python3 tools/export_ellen.py ellen_joe_v3_maid_zzz_sfm.glb
python3 tools/export_looks.py
```

El resultado se escribe en `build/v25/Ellen-Atuendos.blend`. La segunda ejecución de Blender vuelve a abrirlo y verifica mallas, UV, pesos, materiales por vértice y articulaciones.

## Android

```sh
./gradlew -PemulatorTest :app:assembleDebug :app:assembleDebugAndroidTest
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
adb shell am instrument -w -e fashion yes org.spacetime.test/org.spacetime.OrbitProbe
```

El vídeo y las capturas sin interfaz son lecturas del motor nativo con Vulkan en Linux mediante llvmpipe. El vídeo se codificó a 24 fotogramas por segundo de simulación. Los tiempos del registro corresponden al renderizador de software. No se probó en hardware físico del Galaxy S25 FE.

La prueba instrumentada en Android 11 x86-64 con SwiftShader seleccionó las seis opciones y volvió al Atlas. Las capturas del emulador corresponden a la compilación de depuración anterior a los últimos retoques del borde de la media y del cinturón y a las restricciones adicionales entre capas de Monarca. El vídeo y las imágenes Vulkan de arriba incorporan esos cambios.

| Menú | Sudadera | Monarca | Parka | Regreso |
|---|---|---|---|---|
| ![Menú](capturas/vestuario26/android/list.png) | ![Sudadera](capturas/vestuario26/android/0.png) | ![Monarca](capturas/vestuario26/android/2.png) | ![Parka](capturas/vestuario26/android/4.png) | ![Atlas](capturas/vestuario26/android/return.png) |
