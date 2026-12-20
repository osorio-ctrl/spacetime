# Decisiones de arquitectura para el atlas

## OpenSpace y Digital Universe

La [documentación de OpenSpace sobre Gaia](https://docs.openspaceproject.com/latest/building-content/gaia.html) describe la conversión de catálogos a atributos de renderizado, la construcción de un octree y dos opciones de lectura. Una almacena el árbol en un único archivo. La otra conserva el índice y los nodos en archivos separados para cargarlos bajo demanda. El [Digital Universe Atlas del Hayden Planetarium](https://www.amnh.org/research/hayden-planetarium/digital-universe) se explora a través de OpenSpace.

En esta aplicación la preparación también ocurre fuera del renderizador. Se genera un registro GPU de 32 bytes por fuente y se guarda la información científica de Gaia por separado. Para la selección se construye un árbol sobre los índices sin desordenar los registros que se envían a Vulkan. Separar los dominios estelar y extragaláctico evita profundizar el árbol de estrellas locales desde una raíz de miles de millones de pársecs. Los 132 582 registros de dibujo de esta edición ocupan 4 242 624 bytes antes de reservar capacidad adicional.

La lectura completa es suficiente para esta muestra. Para crecer hacia millones de fuentes queda pendiente dividir los nodos por región, limitar la memoria residente, seleccionar por error angular y fundir los cambios de nivel de detalle. Cargar un archivo comprimido completo no proporciona esas funciones.

El [código de OpenSpace](https://github.com/OpenSpace/OpenSpace/blob/master/LICENSE.md) utiliza licencia MIT. Sus dependencias y catálogos tienen condiciones independientes. No se incorporaron binarios, código ni archivos de Digital Universe.

## Cosmic Atlas

Hay varios proyectos homónimos. Se tomó como referencia concreta [Cosmic Atlas Scientific de David Turner](https://github.com/atomicdjt/cosmic-atlas-scientific), que documenta una distinción entre mediciones de catálogo, valores de literatura, cálculos y contexto procedural. Describe paquetes HEALPix y consultas locales de estados orbitales en su rama de desarrollo.

La distinción de procedencia es útil en un atlas sin etiquetas en pantalla. Aquí las efemérides se evalúan en CPU y los planetas extrasolares se marcan como estimaciones. El repositorio incluye las consultas y las limitaciones de cada familia de datos en [sources.md](sources.md). Los campos de código, color y luminosidad de los puntos GPU solo tienen significado dentro de su familia. HEALPix sería útil para mosaicos del cielo observados desde la Tierra. Para la navegación tridimensional que cambia de origen, una partición espacial permite consultar vecindades alrededor de una cámara desplazada.

El [código de Cosmic Atlas Scientific](https://github.com/atomicdjt/cosmic-atlas-scientific/blob/main/LICENSE) se ofrece bajo licencia MIT. No se reutilizaron sus fuentes ni recursos. El modelo no presupone que otro proyecto llamado Cosmic Atlas tenga la misma licencia.

## Datos pendientes

- El [mapa tridimensional de polvo de Bayestar](https://argonaut.skymaps.info/) puede orientar la extinción estelar en regiones cubiertas por el sondeo. Antes de integrarlo habrá que distinguir el enrojecimiento acumulado de la densidad local y conservar su máscara de cobertura.
- [DESI](https://data.desi.lbl.gov/doc/) y [NED](https://ned.ipac.caltech.edu/) permitirían contrastar corrimientos al rojo, combinar catálogos y tratar duplicados. El muestreo angular, las velocidades peculiares y las diferencias de selección deben considerarse antes de identificar filamentos o vacíos.
- [Planck](https://pla.esac.esa.int/) aporta mapas del fondo de microondas en proyección esférica. El catálogo usa parámetros de Planck para calcular distancias y no incluye un mapa de temperatura. Las imágenes de [Hubble y Webb](https://mast.stsci.edu/) requerirían comprobar cobertura, calibración, licencia de cada producto y su geometría antes de proyectarlas sobre estructuras tridimensionales.
- [SIMBAD](https://simbad.cds.unistra.fr/) permite contrastar identificadores y coordenadas. La consulta TAP de esta sesión devolvió una página de indisponibilidad y no se ha incorporado una descarga de este servicio.
