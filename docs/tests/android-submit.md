# Diagnóstico de transferencias Vulkan en Android 11

La máquina virtual de prueba ejecutó Android Emulator 37.3.10.0, imagen AOSP API 30 x86-64 r11, 360 × 640, 4 CPU virtuales, TCG sin KVM y SwiftShader. El cargador ofrece Vulkan 1.1 y el controlador emulado comunica 1.3. Se usaron las opciones `-accel off -gpu swiftshader -feature Vulkan,-GLDirectMem,-HasSharedSlotsHostMemoryAllocator` con `ANDROID_I_WANT_MY_TCG=yes`. TCG no cuenta con soporte oficial en esta versión del emulador.

El primer intento de inicio reveló una excepción de Android 11 al consultar los insets de la ventana antes de crear la vista. Se trasladó la solicitud de modo inmersivo a continuación de `setContentView`. La segunda compilación mantuvo la actividad en primer plano y el hilo de Android atendió los eventos. Dos muestras nativas de la pila, separadas por 16 segundos, localizaron una espera del hilo Vulkan en la carga inicial de texturas.

```text
Renderer::Impl::upload → vkQueueSubmit → goldfish_vk::VkEncoder::vkQueueSubmit
→ QemuPipeStream::commitBufferAndReadFully → read
```

Se aisló la transferencia mediante un ejecutable NDK independiente, sin texturas, shaders, VMA, aplicación ni superficie de presentación. Ambos modos de 4096 bytes eligieron el mismo tipo de memoria 1, flags 11. Al copiar datos en memoria mapeada y vaciarla, la siguiente llamada a `vkQueueSubmit` no regresó en los 8 segundos asignados. Las dos pruebas sin mapeo completaron `vkQueueSubmit` y `vkQueueWaitIdle`. La prueba comprueba la terminación de las llamadas. No verifica por lectura el contenido del búfer sin mapear.

| Prueba | Tamaño | Estado del proceso |
| --- | --- | --- |
| `vkCmdFillBuffer` | 4096 B | 0 |
| `vkMapMemory`, `vkFlushMappedMemoryRanges`, envío del llenado | 4096 B | 124 por tiempo agotado |
| 16 llamadas a `vkCmdUpdateBuffer` | 1 MiB | 0 |

Para repetir con esta misma imagen y familia de cola 0 en Linux, usa el SDK y el NDK indicados en la [guía de compilación](../compilacion.md).

```bash
compiler="$ANDROID_HOME/ndk/27.2.12479018/toolchains/llvm/prebuilt/linux-x86_64/bin/x86_64-linux-android29-clang++"
mkdir -p build/tests
"$compiler" -std=c++20 -O2 -static-libstdc++ tests/android_submit.cpp \
    -lvulkan -o build/tests/submit
adb push build/tests/submit /data/local/tmp/submit
adb shell 'timeout 8 /data/local/tmp/submit'
adb shell 'timeout 8 /data/local/tmp/submit update'
adb shell 'timeout 8 /data/local/tmp/submit map'
```

Esta condición se observó en Goldfish con emulación de CPU por software. El hardware Samsung requiere mediciones independientes.
