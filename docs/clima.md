# Clima y ecosistemas ilustrativos

El shader `shaders/climate.glsl` calcula la apariencia atmosférica cerca de la superficie en el sistema que gira con el planeta. `environment.x` indica el tiempo de simulación en días. La circulación global se expresa en días y la animación local emplea horas simuladas, con velocidades visuales específicas para los fenómenos pequeños. Al pausar ese reloj, el campo deja de evolucionar.

En la Tierra la cobertura base procede del canal alfa de `reliefMap`, con proyección equirectangular. El shader desplaza sus coordenadas según una circulación que cambia de dirección con la latitud. El ruido espacial multiescala aporta turbulencia. Una máscara de densidad atenúa la luz que alcanza el terreno. El mapa base no proporciona un pronóstico ni determina las posiciones de las tormentas animadas. En exoplanetas la nubosidad se genera por completo de forma procedural.

## Referencias espaciales

La longitud positiva apunta al este. Para latitud φ y longitud λ, la dirección local de superficie es `(cos φ cos λ, sin φ, −cos φ sin λ)`. Los lugares permiten inspeccionar efectos experimentales repetibles. No indican que se haya observado un evento en esa fecha ni que exista actividad actual en Marte.

| Visita | Región de referencia | Latitud | Longitud | Representación |
| --- | --- | --- | --- | --- |
| 1 | Atlántico tropical | 19° | −54° | Ojo, pared y bandas nubosas en espiral |
| 2 | Amazonía | −3° | −60° | Humedad, precipitación, luz difusa y destellos |
| 3 | Oklahoma | 35,4° | −97,6° | Embudo giratorio y polvo levantado |
| 4 | Etna | 37,751° | 14,993° | Fisuras incandescentes y columna de cenizas |

El embudo y la columna de cenizas se integran de atrás hacia delante con 7, 11 o 15 muestras según el perfil de calidad. El recorrido se limita a la distancia entre la cámara y el terreno. Se aprecian mejor desde un ángulo oblicuo. La lluvia emplea dos escalas de trazos con direcciones de caída y deriva en el plano tangente. Las visitas 3 y 4 inclinan el eje óptico unos 44 grados sobre la vertical. Las proporciones del embudo, las gotas y las velocidades están exageradas para hacerlos visibles en una pantalla móvil.

## Alcance científico

La máscara terrestre de vegetación [derivada de MODIS](biosfera.md) controla un sombreado de bosque, matorral y copa de árboles, con variaciones por latitud y textura. En exoplanetas se modula también por temperatura media y fracción de agua. Es una hipótesis visual sin valor como detección de vida. En la zona amazónica se pueden distinguir pequeñas siluetas de aves en movimiento a muy corta distancia, cuando la huella de un píxel es inferior a unos 2,5 metros. El modelo no calcula poblaciones, metabolismo ni cadenas tróficas.

Se trata de campos y columnas locales con transporte visual. No resuelven las ecuaciones de la atmósfera, la hidrología ni el flujo físico de lava. La luz de las nubes se aproxima a partir de la estrella primaria. La visita volcánica activa una erupción experimental incluso donde el mapa no registra calor. Los eventos no modifican las efemérides ni se incorporan al catálogo científico.

## Comprobación

El modo histórico [MODIS Terra](cloud-days.md) cambia al 20 de marzo de 2024 y recorre tres intervalos diarios a diez segundos por intervalo a velocidad normal. Se pausa el 23 de marzo. Se excluyen los píxeles ausentes de la interpolación espacial. Con un solo día válido se conserva ese dato y donde ninguno es válido se deja el terreno sin la capa de nubes. En este modo se suspenden los eventos meteorológicos simulados.

Se compiló y validó el SPIR-V del módulo con un programa de prueba. Se inspeccionaron las cuatro vistas en Mesa sobre una esfera de prueba iluminada con material uniforme. Esta verificación aislada no mide el rendimiento del teléfono ni valida la cobertura observacional.
