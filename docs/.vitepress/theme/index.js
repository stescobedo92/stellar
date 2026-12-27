import DefaultTheme from 'vitepress/theme'
import Landing from './Landing.vue'
import RunOutput from './RunOutput.vue'
import './style.css'

export default {
  extends: DefaultTheme,
  enhanceApp({ app }) {
    app.component('Landing', Landing)
    app.component('RunOutput', RunOutput)
  }
}
