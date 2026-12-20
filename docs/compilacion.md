# Compilación y comprobación de Android

## Herramientas

Se requiere JDK 17, Python 3, Bash y el SDK de Android. En Linux, con `ANDROID_HOME` definido y las licencias del SDK aceptadas, instala las versiones empleadas por el proyecto.

```bash
"$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager" \
    'platforms;android-35' 'build-tools;35.0.0' 'platform-tools' \
    'cmake;3.22.1' 'ndk;27.2.12479018'
tools/build_android.sh debug
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb shell monkey -p org.spacetime -c android.intent.category.LAUNCHER 1
```

El wrapper comprueba el SHA-256 de Gradle 8.11.1. Android Gradle Plugin 8.9.1 llama a CMake y al compilador Kotlin 2.1.20. La tarea `compileSpirv` usa el `glslc` del NDK con Vulkan 1.1 y optimizaciones, y valida cada módulo con `spirv-val`. Vuelve a ejecutarse al cambiar shaders o sus archivos incluidos. El catálogo y las texturas de `app/src/main/assets` se empaquetan con la APK. La primera compilación requiere acceso a los repositorios de dependencias. El contenido base queda disponible sin conexión.

Gradle usa ARM64 de forma predeterminada. Para probar una instalación aparte en un emulador x86-64 con Vulkan 1.1 se puede usar `./gradlew -PemulatorTest :app:assembleDebug`. Ese resultado solo sirve para pruebas de compatibilidad y reemplaza el archivo de depuración anterior. Las mediciones de un emulador con renderizado por software no predicen el rendimiento de un teléfono.

## Firma y actualizaciones

Para un canal de distribución propio, genera una clave de firma PKCS12 una sola vez fuera del repositorio. Conserva una copia privada y segura. Si ya existe una instalación del canal, usa su clave original para todas sus actualizaciones.

```bash
export ST_KEYSTORE="$HOME/spacetime.p12"
keytool -genkeypair -keystore "$ST_KEYSTORE" -storetype PKCS12 -alias spacetime \
    -keyalg RSA -keysize 3072 -validity 10000 -dname 'CN=SPACETIME'
read -rs -p 'Contraseña del almacén: ' ST_STORE_PASSWORD
export ST_STORE_PASSWORD
export ST_VERSION_CODE=1
tools/build_android.sh release
unset ST_STORE_PASSWORD
adb install -r app/build/outputs/apk/release/app-release.apk
```

El alias es `spacetime` y la contraseña de la clave coincide con la del almacén. El código de versión debe aumentar en cada publicación. Android rechaza una actualización firmada por un certificado distinto. Una instalación de depuración usa su propia firma y debe mantenerse separada de la de distribución.

## Alcance de la verificación

`tools/check_apk.py` ejecuta `apksigner verify`, `zipalign -c -P 16 4` y `aapt2 dump badging`. Comprueba la actividad de inicio, integridad del ZIP, cabeceras DEX y SPIR-V, presencia y contenido de los recursos, arquitectura ELF AArch64 y alineación de cada segmento de carga para páginas de 16 KiB. Imprime el SHA-256 de la APK. Estas pruebas estáticas son independientes de la verificación en un dispositivo.

Para medir sobre el S25 FE, registra modelo, versión del sistema y controlador GPU. Sincroniza el inicio de cada escena, deja estabilizar las frecuencias, captura los tiempos de presentación con Perfetto o FrameTimeline y conserva los percentiles p50, p95 y p99. Obtén la memoria con `adb shell dumpsys meminfo org.spacetime` y los estados térmicos con `adb shell dumpsys thermalservice`. Repite con brillo, resolución, frecuencia de pantalla y temperatura ambiente constantes. Separa las mediciones de arranque, exploración y disrupción estelar.

Con la aplicación ya en primer plano y un solo dispositivo conectado por ADB, se puede obtener una muestra corta.

```bash
python3 tools/android_probe.py build/medicion --seconds 20
```

La herramienta consulta la capa SurfaceView de la aplicación con `dumpsys SurfaceFlinger --latency`, guarda los tiempos de presentación y descarta los que ya existían antes de iniciar la prueba. El intervalo entre dos presentaciones incluye esperas por sincronización. Si la versión del sistema no proporciona estas marcas, la herramienta no calcula FPS. El historial de SurfaceFlinger tiene capacidad limitada y puede perder muestras si ADB tarda demasiado en responder. El informe incluye datos de memoria del proceso, una captura de la pantalla si sigue en primer plano y dos lecturas del servicio térmico. Antes de compartir estos archivos, revisa que no contengan información privada ni notificaciones.
