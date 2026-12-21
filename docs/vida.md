# Vida cotidiana y red eléctrica local

Cada instancia de `city::Civic` representa 192 personas de 80 hogares repartidos en 16 barrios. Los residentes son agentes internos sin geometría. Su actividad cambia la demanda eléctrica y el indicador de tráfico. Todas las personas, decisiones y redes son ficticias. Los nombres y las coordenadas del [catálogo de localidades](settlements.md) sirven para situar la visita. El modelo carece de datos personales y de registros de las empresas eléctricas.

## Horarios, relaciones y aspiraciones

El lunes a las 15 h comienza la semana simulada. Cada cuarto de hora se actualizan los horarios de sueño, estudio, desplazamiento, trabajo, búsqueda de empleo, ocio, visitas y descanso en casa. Hay estudiantes, personas que buscan trabajo y empleados de tiendas, oficinas, talleres y centros de salud. Los turnos incluyen entradas escalonadas y jornadas de tarde. El fin de semana se reserva al descanso y el ocio.

La fatiga, el enfado y la disponibilidad eléctrica afectan al rendimiento. Al final de cada día laborable se evalúan las contrataciones y los despidos. El tiempo de búsqueda y la formación mejoran las oportunidades de contratación. No hay simulación de salarios ni un mercado de plazas de trabajo reales.

Los agentes se encuentran en hogares, centros de trabajo, escuelas y clubes de deporte, música, lectura o jardinería. Se forman parejas de conversación entre quienes coinciden en un lugar. El orden inicial varía cada cuarto de hora. Los intereses comunes favorecen la amistad. Cada residente conserva hasta tres vínculos recíprocos y puede visitar a una amistad disponible. Las discusiones aumentan el enfado y pueden romper un vínculo. Las conversaciones amistosas y el descanso lo reducen.

Cada residente avanza hacia una meta de formación, carrera profesional, proyecto personal, participación comunitaria o convivencia familiar. Los requisitos varían por persona y por meta. Un logro reduce el enfado y abre otra meta. El modelo registra el progreso y los logros acumulados de cada persona.

## Electricidad

Una central con despacho máximo de 210 kW en tiempo despejado alimenta cuatro líneas troncales de 64 kW. Cada troncal sirve a cuatro barrios. Los ramales tienen límites propios. Las restricciones se reparten de forma proporcional a la potencia solicitada. El modelo suma a los consumos individuales las cargas domésticas permanentes y el alumbrado. La potencia solar disponible depende de la altura del Sol y de la tormenta.

Cada barrio tiene una batería de 12 a 37 kJ con rendimiento del 94 % en cada sentido, potencia de carga máxima de 3 kW y descarga máxima de 11 kW. Para un intervalo de duración `dt` en segundos, la energía almacenada cambia en `dt × (0,94 × carga − descarga / 0,94)` kJ. Se limita el flujo al hueco y a la energía restantes. El excedente solar puede desaprovecharse. Las capacidades y los tiempos se han reducido deliberadamente para mostrar los efectos durante una visita. El reparto de potencia omite impedancias, tensión, frecuencia y pérdidas de línea.

Una tormenta fuerte puede averiar ramales durante 5 a 14 segundos simulados. Los barrios desconectados conservan acceso a su batería y generación solar. La avería general de `trip()` aísla también los inversores locales. El suministro cae inmediatamente a cero y las protecciones se rearman por barrio al cabo de 6 a 18 segundos, salvo averías adicionales.

## Relojes e integración

La instancia conserva todo el estado de una localidad. Para mantenerlo durante la sesión, el propietario debe guardar la instancia por destino al salir de la vista y volver a utilizarla al regresar. El módulo no escribe en disco, crea hilos ni consulta relojes externos.

- `advance(dt, sunY, storm, daysDelta)` recibe los segundos simulados para la red, la componente vertical de la dirección solar normalizada, la intensidad de tormenta entre 0 y 1 y los días transcurridos para las personas. Al pausar se envían ambos incrementos a cero.
- Un ciclo rápido usa `daysDelta = dt / 60` y el normal usa `daysDelta = dt × 0,00066 / (2π)`. Ambos relojes se procesan en orden temporal. La red se actualiza cuatro veces por segundo simulado.
- `power(i)` es la fracción de demanda satisfecha del barrio `i` de 0 a 15. `traffic()` combina ocupación, desplazamientos y visitas en un valor entre cero y uno. Este indicador describe actividad agregada, sin calcular rutas de vehículos.
- Tras una ausencia larga, una llamada procesa como máximo los últimos 192 pasos civiles y los últimos 128 de red. Se adelanta el reloj y se descuentan las reparaciones pendientes. Los encuentros, cambios laborales, incidentes y flujos energéticos del intervalo omitido no se reconstruyen. La posición solar y el tiempo meteorológico se mantienen constantes durante cada llamada.

## Prueba aislada

Desde la raíz del proyecto se puede ejecutar la prueba con un compilador C++20.

```sh
g++ -O2 -std=c++20 -Wall -Wextra -Werror -Inative tests/civic.cpp -o /tmp/civic-test
/tmp/civic-test
```

La prueba compara 30 segundos en una sola llamada con 1.800 pasos a 60 Hz bajo las mismas condiciones. Además comprueba las amistades recíprocas, la evolución mensual de los trabajos y las metas, los balances de energía, las averías locales y generales, la reparación y el avance acotado tras una ausencia de un año. El tiempo que imprime corresponde a la CPU que ejecute el ensayo.
