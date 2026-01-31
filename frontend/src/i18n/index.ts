import { ref, computed } from 'vue'
import zhCN from './zh-CN'
import enUS from './en-US'

type Messages = typeof zhCN

const messages: Record<string, Messages> = {
  'zh-CN': zhCN,
  'en-US': enUS
}

const currentLocale = ref('zh-CN')

export function useI18n() {
  const locale = computed({
    get: () => currentLocale.value,
    set: (val: string) => {
      currentLocale.value = val
    }
  })

  function t(key: string, params?: Record<string, string | number>): string {
    const keys = key.split('.')
    let result: unknown = messages[currentLocale.value]

    for (const k of keys) {
      if (result && typeof result === 'object' && k in result) {
        result = (result as Record<string, unknown>)[k]
      } else {
        return key
      }
    }

    if (typeof result !== 'string') {
      return key
    }

    if (params) {
      return result.replace(/\{(\w+)\}/g, (_, name) => {
        return String(params[name] ?? `{${name}}`)
      })
    }

    return result
  }

  function setLocale(lang: string) {
    if (messages[lang]) {
      currentLocale.value = lang
    }
  }

  return {
    locale,
    t,
    setLocale
  }
}

export function setGlobalLocale(lang: string) {
  if (messages[lang]) {
    currentLocale.value = lang
  }
}
