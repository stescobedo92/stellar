# Compón corrutinas con Task

Una función debe obtener un título, transformarlo y devolver el resultado sin bloquear el hilo que podría reanudar el trabajo. `ste::Task<T>` permite expresar esa dependencia con `co_await`.

## 1. Distingue ejecución y espera {#step-1}

Una tarea empieza al invocarla. Puede completar su trabajo inmediatamente o suspenderse al alcanzar una espera. `co_await` permite suspender la corrutina que espera. `Get()` bloquea el hilo hasta que haya resultado, así que úsalo en el límite síncrono del programa.

## 2. Consume el resultado una sola vez {#step-2}

En el [proyecto inicial](./start), la corrutina `title` recibe el nombre por valor y consume el título convertido con `co_await`. Al volver a `main`, la primera llamada a `Get()` obtiene el valor. La segunda provoca un error deliberado.

<<< @/public/examples/tasks.cpp

## 3. Comprueba el resultado {#step-3}

<RunOutput name="tasks" />

`ToTitleCaseTask` puede terminar sin cambiar de hilo. La salida `no_state` confirma que la primera lectura consumió el estado de la tarea. Una tarea vacía o trasladada también produce `std::future_error` al intentar consumirla.

## Prueba una variación {#practice}

Guarda el resultado de la primera llamada en una variable e imprímelo dos veces. Si necesitas que otro objeto asuma la tarea antes de leerla, transfiérela con `std::move`. No compartas el mismo objeto entre varios consumidores.

Descartar una tarea pendiente deja al productor activo. Su planificador debe reanudarlo hasta completar la operación. Para repartir trabajo entre hilos, consulta [TransformAsync](./async).
