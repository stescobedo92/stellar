<script setup>
import { computed } from 'vue'
import { useData, withBase } from 'vitepress'
import results from '../../site/results.json'
const { lang } = useData()
const en = computed(() => lang.value.startsWith('en'))
const url = page => withBase((en.value ? '/en/' : '/') + page)
const topics = [
  ['text', 'M4 5h16M12 5v14m-4 0h8M4 8V5m16 3V5',
    'Texto y nombres', 'Text and names',
    'Convierte títulos en rutas de producto y nombres de variables.',
    'Turn display names into product paths and variable names.'],
  ['records', 'M4 5h5m-5 0v14h5m6-14h5v14h-5M8 12l3 3 5-6',
    'Lectura de datos', 'Parsing records',
    'Separa campos y distingue un formato inválido de un número fuera de rango.',
    'Split fields and tell malformed numbers apart from values outside the target range.'],
  ['collections', 'M3 7l9-4 9 4-9 4zM3 12l9 4 9-4M3 17l9 4 9-4',
    'Colecciones', 'Collections',
    'Elimina duplicados, agrupa pedidos por región y prepara lotes.',
    'Remove duplicates, group orders by region and prepare batches.'],
  ['builder', 'M5 3h10l4 4v14H5zM14 3v5h5M9 12h6m-6 4h4',
    'StringBuilder', 'StringBuilder',
    'Genera informes con formato y añade líneas solo cuando hacen falta.',
    'Build formatted reports and include optional lines only when needed.'],
  ['async', 'M4 12h3q3 0 4-4t4-3h5m-3-3 3 3-3 3M7 12q3 0 4 4t4 3h5m-3-3 3 3-3 3',
    'Concurrencia', 'Concurrency',
    'Limita el trabajo simultáneo y conserva el orden de los resultados.',
    'Limit concurrent work and preserve the order of your results.'],
  ['utf8', 'M12 2a10 10 0 1 0 0 20 10 10 0 1 0 0-20M2 12h20M12 2q-9 10 0 20 9-10 0-20',
    'Texto UTF-8', 'UTF-8 text',
    'Ajusta una etiqueta a un límite de bytes sin partir un punto de código.',
    'Fit a label into a byte budget without splitting a code point.']
]
</script>

<template>
  <div class="landing">
    <div class="intro">
      <div>
        <div class="eyebrow"><span></span> v0.2.0 &nbsp; / &nbsp; {{ en ? 'Header-only library' : 'Biblioteca de cabeceras' }}</div>
        <h1>Stellar<span> {{ en ? 'Text and collections for C++23' : 'Texto y colecciones para C++23' }}</span></h1>
        <p>{{ en
          ? 'Validate incoming records, group them by key and process batches in parallel. Follow each example from input to terminal output.'
          : 'Valida registros, agrúpalos por clave y procesa lotes en paralelo. Sigue cada ejemplo desde los datos de entrada hasta la salida en la terminal.' }}</p>
        <div class="actions">
          <a :href="url('start')">{{ en ? 'Quick start' : 'Inicio rápido' }} <span aria-hidden="true">→</span></a>
          <a :href="url('install')">{{ en ? 'Installation' : 'Instalación' }}</a>
          <a :href="url('api')">{{ en ? 'API index' : 'Índice de la API' }}</a>
        </div>
      </div>
      <div class="sample">
        <div class="file"><span>main.cpp</span><span>C++23</span></div>
        <div class="vp-doc"><slot /></div>
        <div class="terminal">
          <div><span class="prompt">&gt;_</span> {{ en ? 'Output' : 'Salida' }}</div>
          <pre>{{ results.hello }}</pre>
        </div>
      </div>
    </div>
    <section class="topics">
      <h2>{{ en ? 'Explore by task' : 'Guías por tarea' }}</h2>
      <div class="grid">
        <a v-for="[page, path, esName, enName, esCopy, enCopy] in topics" :key="page" :href="url(page)">
          <svg fill="none" stroke="currentColor" stroke-width="1.8" stroke-linejoin="round"
               stroke-linecap="round" viewBox="0 0 24 24" aria-hidden="true"><path :d="path" /></svg>
          <h3>{{ en ? enName : esName }} <span aria-hidden="true">↗</span></h3>
          <p>{{ en ? enCopy : esCopy }}</p>
        </a>
      </div>
    </section>
    <section class="walkthrough">
      <div>
        <h2>{{ en ? 'From five raw events to a report' : 'De cinco eventos a un informe' }}</h2>
        <p>{{ en ? 'Find out why two records fail, keep the three valid IDs and report totals by state.'
          : 'Descubre por qué fallan dos registros, conserva los tres identificadores válidos y calcula los totales por estado.' }}</p>
      </div>
      <a :href="url('pipeline')">{{ en ? 'Walk through the example' : 'Ver el ejemplo completo' }} →</a>
    </section>
  </div>
</template>
