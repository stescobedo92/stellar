import { defineConfig } from 'vitepress'

const base = '/stellar/'
const repo = 'https://github.com/stescobedo92/stellar'
const sections = [
  ['Primeros pasos', 'Getting started', [
    ['start', 'Tu primer programa', 'Your first program'],
    ['install', 'Instalación', 'Installation'],
    ['pipeline', 'Ejemplo completo', 'End-to-end example']
  ]],
  ['Texto y datos', 'Text and data', [
    ['text', 'Nombres y rutas', 'Names and paths'],
    ['records', 'Campos y enteros', 'Fields and integers'],
    ['utf8', 'Límites de UTF-8', 'UTF-8 limits'],
    ['search', 'Búsqueda aproximada', 'Fuzzy matching'],
    ['encoding', 'Base64 y datos binarios', 'Base64 and binary data']
  ]],
  ['Colecciones y ejecución', 'Collections and execution', [
    ['collections', 'Agrupar y contar', 'Grouping and counting'],
    ['builder', 'Informes con StringBuilder', 'Reports with StringBuilder'],
    ['async', 'Trabajo en paralelo', 'Parallel work'],
    ['tasks', 'Corrutinas y Task', 'Coroutines and Task']
  ]],
  ['Referencia', 'Reference', [
    ['api', 'Índice de la API', 'API index'],
    ['troubleshooting', 'Diagnóstico de errores', 'Troubleshooting'],
    ['preview', 'Avance de 0.3.0', '0.3.0 preview']
  ]]
]

function locale(en) {
  const prefix = en ? '/en/' : '/'
  const label = (es, english) => en ? english : es
  const link = (file, es, english) => ({ text: label(es, english), link: prefix + file })
  return {
    label: label('Español', 'English'),
    lang: label('es-MX', 'en-US'),
    description: label(
      'Aprende a procesar texto, agrupar datos y coordinar tareas con Stellar en C++23.',
      'Learn to process text, group data and coordinate tasks with Stellar in C++23.'
    ),
    themeConfig: {
      nav: [
        link('start', 'Guía', 'Guide'),
        link('pipeline', 'Ejemplos', 'Examples'),
        link('api', 'Referencia', 'Reference'),
        { text: 'v0.2.0', items: [
          { text: label('Versión estable', 'Stable release'), link: repo + '/releases/tag/v0.2.0' },
          link('preview', 'Avance de 0.3.0', '0.3.0 preview')
        ] }
      ],
      sidebar: sections.map(([es, english, pages]) => ({
        text: label(es, english), collapsed: false, items: pages.map(args => link(...args))
      })),
      outline: { level: 2, label: label('En esta página', 'On this page') },
      docFooter: { prev: label('Anterior', 'Previous'), next: label('Siguiente', 'Next') },
      returnToTopLabel: label('Volver arriba', 'Return to top'),
      sidebarMenuLabel: label('Menú', 'Menu'),
      langMenuLabel: label('Cambiar idioma', 'Change language'),
      skipToContentLabel: label('Saltar al contenido', 'Skip to content'),
      darkModeSwitchLabel: label('Aspecto', 'Appearance'),
      darkModeSwitchTitle: label('Usar tema oscuro', 'Switch to dark theme'),
      lightModeSwitchTitle: label('Usar tema claro', 'Switch to light theme'),
      footer: {
        message: label('Documentación de Stellar · Licencia MIT', 'Stellar documentation · MIT license')
      }
    }
  }
}

export default defineConfig({
  base,
  title: 'Stellar',
  srcDir: 'site',
  cleanUrls: true,
  locales: { root: locale(false), en: locale(true) },
  head: [
    ['link', { rel: 'icon', href: base + 'stellar.svg' }],
    ['meta', { name: 'theme-color', content: '#087969' }]
  ],
  markdown: {
    theme: { light: 'github-light', dark: 'github-dark' },
    codeCopyButtonTitle: 'Copiar / Copy'
  },
  themeConfig: {
    logo: '/stellar.svg',
    socialLinks: [{ icon: 'github', link: repo }],
    search: {
      provider: 'local',
      options: {
        locales: {
          root: {
            translations: {
              button: { buttonText: 'Buscar', buttonAriaLabel: 'Buscar en la documentación' },
              modal: {
                displayDetails: 'Mostrar detalles', resetButtonTitle: 'Borrar búsqueda',
                backButtonTitle: 'Cerrar', noResultsText: 'Sin resultados para',
                footer: { selectText: 'Seleccionar', selectKeyAriaLabel: 'Intro',
                  navigateText: 'Navegar', navigateUpKeyAriaLabel: 'Arriba',
                  navigateDownKeyAriaLabel: 'Abajo', closeText: 'Cerrar', closeKeyAriaLabel: 'Escape' }
              }
            }
          }
        }
      }
    }
  }
})
