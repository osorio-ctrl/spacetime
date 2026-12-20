# Forma de los asteroides y fragmentos

En las escenas 6, 8, 11 y 12 el simulador asigna una semilla positiva a los objetos que deben verse irregulares. El shader recibe esa semilla en `obj[i].vel.w`. Un valor cero conserva la geometría esférica. La rotación procede de `info.z`, expresada en radianes.

En el Sistema Solar se activa para las pequeñas lunas pastoras de tipos 15 a 19, Vesta y el núcleo de 1P/Halley. Para Vesta y 1P/Halley las proporciones aproximadas de sus tres semiejes, expresadas en radios de catálogo, son (1,09, 0,85, 1,06) y (1,40, 0,78, 0,78). Son modelos visuales ilustrativos. Las facetas, el relieve, la orientación y la fase rotacional son sintéticos. Ceres, Plutón, los ocho planetas y la Luna conservan su forma anterior. Las posiciones de catálogo siguen procediendo de las efemérides.

En la escena 13, `obj[i].info.w` controla la irregularidad entre 1 y 0. A medida que disminuye, los tres semiejes se igualan al radio nominal, los planos de corte se retiran y las normales se suavizan. Al alcanzar cero, el rayo intersecta una esfera y se omite el recorte por planos. La iluminación externa usa la dirección e intensidad suministradas en `primary[i]`.

## Geometría y coste

`shaders/asteroid.glsl` transforma cada rayo al marco de rotación del cuerpo y lo intersecta con un elipsoide. Diez pares de planos de soporte recortan el intervalo visible. Las cinco familias incluyen lajas aplanadas, cuerpos alargados, ovoides, bloques compactos y formas triaxiales. La semilla determina el achatamiento, las distancias de los planos y la inclinación. Así se mantienen fijos los rasgos durante un giro o un cambio de cámara. El shader calcula la profundidad del primer impacto y transforma la normal con la inversa transpuesta de la transformación geométrica. La textura rocosa se evalúa en coordenadas locales.

Sólo se realiza esta intersección dentro de una esfera envolvente de 1,41 radios. El cálculo tiene un límite fijo de diez iteraciones, con salida anticipada si se vacía el intervalo. El relieve fino se atenúa al aumentar el tamaño de la huella de píxel. La iluminación usa la posición del impacto para evaluar la luz directa y considera la contribución reflejada del vecino dominante.

## Límites y verificación

El sólido visual es convexo. No representa cuevas, concavidades profundas ni la topografía cartografiada por sondas. El motor dinámico, la selección y las sombras proyectadas sobre otros cuerpos conservan esferas equivalentes, por lo que puede haber diferencias de contorno en contactos rasantes. El modelo térmico de los fragmentos es el de la escena correspondiente.

Durante el desarrollo se compiló `scene.frag` con glslangValidator y se validó el SPIR-V con spirv-val. Una prueba aislada del shader en Mesa mostró cambios de silueta para una misma semilla a 0, 1 y 2 radianes y formas distintas para las semillas 2, 7, 15 y 23. Se comprobó además la transición a esfera en seis pasos de 0,2 con la misma semilla e iluminación. Esta prueba no mide el rendimiento en Android.
