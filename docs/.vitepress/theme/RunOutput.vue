<script setup>
import { computed } from 'vue'
import { useData, withBase } from 'vitepress'
import results from '../../site/results.json'

const props = defineProps({ name: { type: String, required: true } })
const { lang } = useData()
const en = computed(() => lang.value.startsWith('en'))
const image = computed(() => withBase('/output/' + props.name + '.png'))
const output = computed(() => {
  if (!(props.name in results)) throw new Error('No recorded output for ' + props.name)
  return results[props.name]
})
</script>

<template>
  <figure class="run">
    <a :href="image" target="_blank" rel="noopener">
      <img :src="image" loading="lazy" width="710"
        :alt="(en ? 'Terminal output. ' : 'Salida de la terminal. ') + output">
    </a>
    <figcaption>
      <a :href="withBase('/examples/' + name + '.cpp')" download>
        {{ en ? 'Download' : 'Descargar' }} {{ name }}.cpp
      </a>
      <span>{{ en ? 'Verified on Linux and Windows' : 'Verificado en Linux y Windows' }}</span>
    </figcaption>
    <details>
      <summary>{{ en ? 'Output as text' : 'Salida en texto' }}</summary>
      <pre tabindex="0">{{ output }}</pre>
    </details>
  </figure>
</template>
