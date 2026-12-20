# Distribución y actualizaciones

La APK base funciona sin red y conserva el mismo identificador de paquete, `org.spacetime`. El repositorio de entrega contiene un APK inicial firmado en `dist`. La rama de actualizaciones se publica mediante GitHub Actions. La compilación de distribución del repositorio oficial comprueba la identidad del firmante, la arquitectura, el identificador y el avance de versión frente al paquete inicial antes de publicar.

## Funcionamiento

El flujo [android.yml](../.github/workflows/android.yml) escucha cada push a `main`, incluidos cambios de documentación, y permite ejecución manual sobre esa rama. No depende de etiquetas ni de Releases. Si hay varios pushes seguidos se cancela la ejecución antigua y se procesa la última revisión. Las ramas de trabajo se distribuyen cuando se integran en `main`. El flujo ejecuta las pruebas de CPU. Si no existen los dos secretos, compila y prueba en modo depuración sin sustituir el paquete. Con los secretos configurados, construye y verifica el paquete y publica dos archivos en una rama independiente llamada `updates`. Esa rama se reemplaza en cada publicación y debe dedicarse exclusivamente a la distribución. El APK de la carpeta `dist` es la copia inicial.

Al volver a primer plano, la app consulta en otro hilo `https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/version.txt`. Limita las consultas correctas a una por hora mientras dure el proceso. Si hay una versión mayor descarga `Spacetime.apk` de la misma rama a la caché privada. El manifiesto contiene el código de versión, el tamaño en bytes, el SHA-256 y la revisión Git completa. No acepta redirecciones, un manifiesto mayor de 255 bytes o un paquete mayor de 128 MiB. La descarga se cancela si supera el tamaño anunciado. El hash detecta errores de transferencia y desajustes de caché entre el índice y el binario.

La comprobación de autenticidad compara la firma leída por Android con la de la aplicación instalada. También comprueba identificador y versión. El paquete se transfiere al instalador de Android con `PackageInstaller.Session`, que vuelve a verificarlo. Android puede exigir autorización de esta fuente y confirmación de instalación. Esas pantallas pertenecen al sistema. Una instalación normal sin privilegios no garantiza actualizaciones silenciosas. Si la red falla, sigue funcionando la simulación.

## Activación del canal

1. El destino preconfigurado es `osorio-ctrl/spacetime`. Para distribuir sin cuentas, la rama de descarga debe poder leerse sin credenciales. Si se usa otro propietario o repositorio, se debe cambiar la constante `base` de `Updates.kt` antes de compilar la primera versión de ese canal.
2. En GitHub Actions se necesitan dos secretos de repositorio. `ST_KEYSTORE_B64` contiene el PKCS12 codificado con base64 sin saltos. `ST_STORE_PASSWORD` es su contraseña. Deben corresponder al firmante del APK inicial. Los archivos de firma se conservan aparte y nunca se añaden al repositorio, al ZIP o al historial de Git. El alias es `spacetime`. Para un canal nuevo se puede crear otro certificado con las instrucciones de [compilación](compilacion.md). Ese certificado no permite actualizar una instalación firmada con el anterior.
3. Restringir las escrituras de `main` y los cambios de workflow a colaboradores de confianza. Habilitar Actions y permitir que el flujo escriba la rama de distribución. Las versiones iniciales son 1 y 2. Cada ejecución utiliza el número de ejecución más dos. Si se sustituye el flujo o se altera su contador, mantener la secuencia creciente.
4. Comprobar un push de prueba en `main`, consultar el índice de la rama y reabrir una instalación de la versión anterior. Comprobar la confirmación del sistema, el cambio de `versionCode` y un arranque sin red. Queda pendiente la instalación en un teléfono ARM64.

## Verificación reproducible local

Con las variables de firma preparadas según [compilacion.md](compilacion.md), se pueden generar y comprobar dos artefactos.

```bash
mkdir -p build/pair
for v in 1 2; do
    ST_VERSION_CODE=$v tools/build_android.sh release
    cp app/build/outputs/apk/release/app-release.apk "build/pair/v$v.apk"
done
python3 tools/check_upgrade.py build/pair/v1.apk build/pair/v2.apk
python3 tools/channel.py build/pair/v2.apk 2 "$(git rev-parse HEAD)"
ST_TEST_APK="$PWD/build/pair/v2.apk" ./gradlew :app:testReleaseUnitTest --rerun-tasks
```

Se ensayó una pareja de compilaciones ARM64 con el mismo certificado y versiones 1 y 2. La versión 2 se generó con el mismo código para comprobar el cambio de versión. Se publicó manualmente en la rama `updates`. Se verificó por HTTPS que tanto el índice como la APK coincidían byte a byte con los originales. Se verificaron firmas con `apksigner`, versión, arquitectura y compatibilidad de paquete. La prueba de Kotlin recibió el APK 2 en un flujo local y rechazó contenido corrupto, longitud incorrecta, índice inválido y versiones repetidas o anteriores. [Registro de compatibilidad](tests/upgrade.txt). El rechazo indicado bajo `Reverse order` corresponde a la prueba inversa. No demuestra una descarga por Internet ni una instalación mediante el actualizador.

En una segunda comprobación se ejecutaron dos publicaciones consecutivas de la rama `updates` contra un repositorio Git local de pruebas. Se leyó el índice de cada revisión desde el receptor y se compararon byte a byte ambas APK con los originales. La prueba de instalación independiente en Android 11 x86_64 utilizó `adb install -r` entre dos variantes de depuración con el mismo certificado. Se conservaron el identificador de usuario y la fecha de instalación inicial según [versión 1](tests/version-1.log) y [versión 2](tests/version-2.log). Este procedimiento deja sin verificar la descarga remota, la comprobación de firmas mediante la API de Android dentro de la actividad y la confirmación de PackageInstaller.

## Prueba de descarga publicada

El ensayo de integración de Kotlin lee por HTTPS el índice de GitHub sin credenciales, abre el flujo de la APK y ejecuta el verificador de integridad de la aplicación. Se ejecutó en la JVM de desarrollo con el canal publicado en la versión 2. Se descargaron 23 179 409 bytes y el SHA-256 coincidió con el original. A continuación se verificó el certificado con las herramientas del SDK. La prueba de red es opcional y se ejecuta expresamente para que los ensayos habituales puedan trabajar sin conexión.

```bash
mkdir -p build/download
ST_CHANNEL_DIR="$PWD/build/download" ./gradlew :app:testReleaseUnitTest \
  --tests org.spacetime.ChannelDownloadTest --rerun-tasks
python3 tools/check_upgrade.py dist/Spacetime.apk build/download/Spacetime.apk
```

## Configuración de firma por el propietario

El propietario del repositorio puede ejecutar `tools/configure_signing.sh /ruta/privada` en una máquina con GitHub CLI autenticado, JDK y los archivos originales `spacetime.p12` y `store.pass`. Antes de transferir datos, la herramienta comprueba el propietario, el acceso al almacenamiento de secretos y la huella del certificado de distribución. Usa la API de secretos cifrados de GitHub Actions. No se debe subir el directorio privado al repositorio ni convertir la contraseña en una variable pública. Conviene proteger la rama de distribución y revisar los cambios en el flujo antes de permitir su ejecución con claves de firma.

La [ejecución de GitHub Actions del primer flujo corregido](https://github.com/osorio-ctrl/spacetime/actions/runs/50683610724) se activó mediante push. Superó las pruebas de CPU, compilación y pruebas locales de Kotlin. El paso de publicación se omitió al faltar los dos secretos. La integración de GitHub devolvió HTTP 403 al consultar la clave pública de cifrado de secretos, por lo que las credenciales de firma quedaron únicamente bajo control local.

## Publicación firmada verificada

La [ejecución 10 de Android ARM64](https://github.com/osorio-ctrl/spacetime/actions/runs/50687894349) completó las pruebas, la firma y la publicación en `updates` tras corregir los secretos. Produjo la versión 0.1.12, porque el flujo asigna dos más que el número de ejecución. El salto desde 0.1.4 responde al contador de Actions. Se obtuvo la APK por HTTPS mediante el código Kotlin del canal y se comparó byte a byte con la rama publicada. Se verificaron la firma de distribución original, la arquitectura, el código de versión y la integridad del archivo de 23 330 541 bytes. [Registro de comprobación](tests/firma-actions.txt). El enlace del README apunta al último paquete del canal y puede servir ya una versión posterior.

### Diagnóstico previo

Se generó la APK 0.1.4 localmente y se verificó la [compatibilidad con la 0.1.3](tests/impact-apk.txt). En el [ensayo de Actions](https://github.com/osorio-ctrl/spacetime/actions/runs/50687570837) estaban disponibles los dos secretos, pero el valor de `ST_KEYSTORE_B64` era demasiado corto. La compilación se detuvo sin sustituir el canal existente. El decodificador admite espacios y saltos de línea, y rechaza entradas incompletas antes de invocar Gradle. Para corregir un secreto hay que guardar el contenido completo del archivo correspondiente en el campo de valor, sin el nombre ni la ruta, y volver a ejecutar Android ARM64 sobre `main`.

## Instalación interactiva comprobada en emulación

Se ensayó aparte la [actualización mediante PackageInstaller](tests/android.md#actualización-mediante-el-instalador-del-sistema) en Android 11 x86_64, con respuestas del canal suministradas desde archivos de prueba. Android confirmó la instalación de la versión de depuración 4 sobre la 3 y conservó los datos. La prueba con GitHub por HTTPS se realizó en la JVM por separado.
