# De registros a un informe

Un servicio de almacén envía líneas con la forma `id|estado`. Un identificador puede llegar dañado y dos dispositivos pueden escribir el mismo estado con distintas mayúsculas. El informe debe contar pedidos válidos y registrar los descartes para que un error no desaparezca en el total.

## 1. Define el contrato de entrada {#step-1}

Cada línea debe contener dos campos. El identificador debe caber en un `unsigned` decimal. El estado debe ser `ready` o `hold` después de normalizar espacios y comparar sin distinguir mayúsculas ASCII.

| Línea | Decisión | Motivo |
| --- | --- | --- |
| `41\|Ready` | Aceptar | ID válido y estado reconocido |
| `xx\|Ready` | Rechazar | El ID no es numérico |
| `42\|HOLD` | Aceptar | La comparación admite mayúsculas |
| `43\| ready ` | Aceptar | Se eliminan los espacios sobrantes |
| `44\|` | Rechazar | El segundo campo está vacío |

## 2. Valida antes de agrupar {#step-2}

Sustituye `main.cpp` en el [proyecto inicial](./start) por este programa. `Split` presta vistas mientras la línea está disponible. El registro `Event` conserva su propio texto. Solo después de validar llamamos a `CountBy` para contar estados, a `Join` para presentar los identificadores y a `StringBuilder` para componer las dos líneas.

<<< @/public/examples/pipeline.cpp

## 3. Comprueba el resultado {#step-3}

<RunOutput name="pipeline" />

Los tres ID aceptados conservan el orden de entrada. La suma `2 + 1 + 2 = 5` concuerda con el número de líneas. Consultamos las claves en un orden explícito porque un `unordered_map` no garantiza el orden de recorrido. El acceso `counts["hold"]` crea un contador cero si ese estado falta.

## Prueba una variación {#practice}

Agrega `"45|hold"` y `"46|ready|extra"`. Deberías ver `ready=2 hold=2 rejected=3`. Los dos últimos contadores cambian por motivos diferentes. El segundo registro tiene tres columnas.

Si un separador puede aparecer dentro de un campo entre comillas, consulta el [avance de ParseCsv](./preview). Para diagnosticar el ID, revisa [campos y enteros](./records).
