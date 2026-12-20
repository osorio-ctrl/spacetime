# Prueba de la aplicación en Android

Se ejecutó la variante de depuración x86-64 con código de versión 3 y optimización C++ `-O2 -g`. El entorno virtual empleó Android 11, imagen AOSP API 30 r11, resolución 360 × 640, cuatro CPU virtuales con TCG sin aceleración KVM, Android Emulator 37.3.10.0 y SwiftShader Device (Subzero). El SHA-256 de la APK de prueba fue `671442940f5bb81e0af072d1fca4c0d809fe3d9da13862763f99a0c7925c8fde`.

## Resultado visual y controles

Las imágenes se extrajeron directamente de Android con `adb exec-out screencap -p`. El primer plano muestra la ventana inmersiva, con la cuadrícula, la estrella y el disco alrededor del agujero negro. En la segunda captura la materia estelar forma una corriente. Un deslizamiento de un dedo mediante `adb shell input swipe 92 348 246 215 620` cambió el ángulo del disco y de la cuadrícula.

| Inicio | Evolución | Tras arrastrar |
| --- | --- | --- |
| ![Inicio](android-v3.png) | ![Disrupción](android-stream.png) | ![Perspectiva](android-drag.png) |

Al pulsar Inicio con `adb shell input keyevent KEYCODE_HOME` Android devolvió el foco al lanzador. Tras `adb shell am start -n org.spacetime/.MainActivity`, SPACETIME volvió al primer plano con el mismo proceso. Los registros confirmaron que se destruyó y se volvió a crear el dispositivo Vulkan. La [captura posterior](android-resume.png) confirma que la aplicación volvió a presentar imágenes y mantuvo la orientación de cámara. La corriente luminosa cambia tras reanudar y no se verificó continuidad partícula por partícula.

## Presentación y memoria

`tools/android_probe.py` consultó la capa SurfaceView de SPACETIME durante 12 segundos. Se registraron 22 tiempos de presentación y 21 intervalos en 11,946 s. Se pueden revisar las [marcas en nanosegundos](android-present.json).

| Métrica | Resultado en emulación |
| --- | ---: |
| Frecuencia media de presentación | 1,76 FPS |
| Intervalo p50 | 462,87 ms |
| Intervalo p95 | 1328,12 ms |
| Intervalo p99 | 1515,69 ms |
| Memoria proporcional PSS de la aplicación | 50 235 KiB |
| Memoria residente RSS de la aplicación | 155 080 KiB |
| Asignaciones Vulkan registradas por VMA al iniciar | 62 855 104 bytes |

PSS y RSS son una lectura puntual de `dumpsys meminfo` dentro de Android. Excluyen la memoria del proceso anfitrión de emulación. La cifra de VMA corresponde a las asignaciones previas a la primera presentación. Las lecturas térmicas proceden de un sensor de prueba. El emulador sufrió demoras del sistema durante el arranque y usa una [ruta específica de transferencia](android-submit.md) para SwiftShader. Esta muestra corta verifica presentación de imágenes y deja pendientes rendimiento sostenido, consumo, medición térmica y comportamiento del controlador del Galaxy S25 FE.

## Instalación y actualizaciones

Se instaló la primera APK de depuración y se actualizaron sucesivamente las versiones 1 → 2 → 3 con `adb install -r`. El gestor de paquetes mantuvo identificador de usuario y fecha de primera instalación en los tres casos. La primera versión detectó un error al solicitar la pantalla inmersiva en Android 11. La segunda permitió aislar la espera de Vulkan en el emulador. La tercera presentó imágenes con la ruta para SwiftShader.

El actualizador intentó consultar GitHub y registró una excepción de conexión desde el emulador. El contenido base siguió funcionando. El reemplazo por ADB usa la firma local de depuración y deja sin verificar la descarga automática desde GitHub, la aprobación del instalador Android y la ejecución de la distribución ARM64 en un teléfono.

## Secuencia multitáctil

En el mismo emulador se usó [OrbitProbe](../../app/src/androidTest/java/org/spacetime/OrbitProbe.java) con la aplicación de depuración de versión 3. El instrumento envió eventos táctiles a la ventana de la aplicación y capturó la pantalla mediante UiAutomation. La revisión visual confirmó los cambios de escena, visibilidad y distancia. Se puede repetir con `tools/test_gestures.sh` en un emulador de pruebas x86_64 desbloqueado y conectado por ADB.

| Inicio | Dos dedos quietos | Deslizar tres dedos | Tocar con tres dedos | Separar dos dedos |
| --- | --- | --- | --- | --- |
| ![Malla](gestures/initial.png) | ![Sin malla](gestures/no-grid.png) | ![Sistema Solar](gestures/solar.png) | ![Tierra](gestures/earth.png) | ![Acercamiento](gestures/pinch.png) |

El pellizco amplió el océano y la capa de nubes hasta llenar el encuadre. Las capturas muestran el resultado de eventos sintéticos. Quedan por medir la sensibilidad, la latencia táctil y la fluidez en un teléfono.

## Actualización mediante el instalador del sistema

En una prueba adicional se pasó de la versión de depuración 3 a la 4 en Android 11 x86_64. [ChannelFixture](../../app/src/androidTest/java/org/spacetime/ChannelFixture.java) suministró el índice y la APK desde archivos privados en lugar de la red. Solo está en el APK de instrumentación. El actualizador de la aplicación realizó la lectura, las verificaciones de integridad, paquete, versión y certificado, y la entrega a PackageInstaller. Para repetir la secuencia con un emulador de prueba limpio se puede usar [tools/test_installer.sh](../../tools/test_installer.sh) y aceptar los diálogos del sistema.

| Permiso de la fuente | Confirmación de Android | Reapertura tras instalar |
| --- | --- | --- |
| ![Permiso](allow-source.png) | ![Confirmación](confirm.png) | ![Versión 4](reopened.png) |

Al cambiar el permiso Android terminó el proceso por `REQUEST_INSTALL_PACKAGES changed`. Se relanzó la prueba. La sustitución de la aplicación también finalizó la instrumentación con `Process crashed` y el motivo `installPackageLI` en ActivityManager. El receptor del proceso nuevo registró `Install status 0` (éxito). Se verificó por separado el paquete [antes](before-update.log) y [después](after-update.log). El instalador registrado fue `org.spacetime`. Se conservaron el UID, la fecha de primera instalación y la captura privada de la Tierra con SHA-256 `3029c20e5b45b414fea122b8374fb1f929687eaef3c657f6e0c98f4e48610ec6`. Se reabrió la actividad y se restableció el permiso de la fuente a su valor predeterminado.

El flujo de la APK pública ARM64 desde GitHub hasta el instalador de un teléfono sigue pendiente. Las versiones de depuración de esta prueba usan una firma distinta de la distribución.
