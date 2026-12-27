# Procesa un lote en paralelo

Convertir miles de etiquetas lanzando un hilo por etiqueta puede agotar recursos. `TransformAsync` aplica una función por elemento con un máximo de trabajadores simultáneos y mantiene el orden de la entrada.

## 1. Elige un límite y prepara los datos {#step-1}

El ejemplo limita el trabajo a dos ejecuciones simultáneas. Es un límite por llamada. Stellar materializa la entrada antes del lanzamiento, copia las vistas `std::string_view` y reserva espacio para los resultados. El límite controla concurrencia, no tamaño total de memoria. Para entradas grandes, divide el trabajo en [lotes](./collections).

## 2. Recupera el resultado y cancela {#step-2}

Compila en el [proyecto inicial](./start). La primera operación termina normalmente. En la segunda, el programa solicita la parada antes de iniciar el trabajo para demostrar la cancelación de forma determinista. `get()` espera y entrega el vector o propaga el error.

<<< @/public/examples/async.cpp

## 3. Comprueba el resultado {#step-3}

<RunOutput name="async" />

La primera línea respeta el orden original aunque los trabajadores terminen en otro orden. La segunda muestra el código de cancelación. Una excepción del callback solicita la parada y se propaga al recuperar el resultado, una vez terminados los trabajadores. Un límite de cero lanza `std::invalid_argument` al llamar a la función.

## Prueba una variación {#practice}

Quita `source.request_stop()`. La segunda operación también terminará normalmente y no imprimirá el mensaje de cancelación. Para operaciones largas, acepta `std::stop_token` como segundo parámetro del callback y consulta `stop_requested()` entre pasos.

Cada trabajador recibe una copia de la función. Las referencias capturadas siguen siendo responsabilidad del llamador. Sincroniza las escrituras compartidas y conserva los objetos referenciados hasta que termine el trabajo. Para componer operaciones con `co_await`, consulta [corrutinas](./tasks).
