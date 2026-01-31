<template>
  <div class="dialog-overlay" @click.self="$emit('close')">
    <div class="dialog">
      <div class="dialog-header">
        <h2>{{ t('settings.title') }}</h2>
        <button class="close-btn" @click="$emit('close')">✕</button>
      </div>

      <div class="dialog-body">
        <div class="settings-section">
          <h3>{{ t('settings.appearance') }}</h3>
          <div class="setting-item">
            <div class="setting-label">
              <span>{{ t('settings.theme') }}</span>
              <span class="setting-desc">{{ t('settings.themeDesc') }}</span>
            </div>
            <select v-model="localSettings.theme">
              <option value="light">{{ t('settings.themeLight') }}</option>
              <option value="dark">{{ t('settings.themeDark') }}</option>
              <option value="system">{{ t('settings.themeSystem') }}</option>
            </select>
          </div>
          <div class="setting-item">
            <div class="setting-label">
              <span>{{ t('settings.language') }}</span>
              <span class="setting-desc">{{ t('settings.languageDesc') }}</span>
            </div>
            <select v-model="localSettings.language">
              <option value="zh-CN">简体中文</option>
              <option value="en-US">English</option>
            </select>
          </div>
        </div>

        <div class="settings-section">
          <h3>{{ t('settings.files') }}</h3>
          <div class="setting-item">
            <div class="setting-label">
              <span>{{ t('settings.showHidden') }}</span>
              <span class="setting-desc">{{ t('settings.showHiddenDesc') }}</span>
            </div>
            <label class="switch">
              <input type="checkbox" v-model="localSettings.showHiddenFiles" />
              <span class="slider"></span>
            </label>
          </div>
          <div class="setting-item">
            <div class="setting-label">
              <span>{{ t('settings.confirmDelete') }}</span>
              <span class="setting-desc">{{ t('settings.confirmDeleteDesc') }}</span>
            </div>
            <label class="switch">
              <input type="checkbox" v-model="localSettings.confirmDelete" />
              <span class="slider"></span>
            </label>
          </div>
        </div>

        <div class="settings-section">
          <h3>{{ t('settings.transfer') }}</h3>
          <div class="setting-item">
            <div class="setting-label">
              <span>{{ t('settings.maxConcurrent') }}</span>
              <span class="setting-desc">{{ t('settings.maxConcurrentDesc') }}</span>
            </div>
            <select v-model.number="localSettings.maxConcurrentTransfers">
              <option :value="1">1</option>
              <option :value="2">2</option>
              <option :value="3">3</option>
              <option :value="5">5</option>
              <option :value="10">10</option>
            </select>
          </div>
        </div>
      </div>

      <div class="dialog-footer">
        <button class="btn btn-secondary" @click="$emit('close')">{{ t('settings.cancel') }}</button>
        <button class="btn btn-primary" @click="save">{{ t('settings.save') }}</button>
      </div>
    </div>
  </div>
</template>

<script setup lang="ts">
import { ref, watch } from 'vue'
import { useI18n } from '../i18n'

const { t } = useI18n()

interface Settings {
  theme: string
  language: string
  showHiddenFiles: boolean
  confirmDelete: boolean
  maxConcurrentTransfers: number
}

const props = defineProps<{
  settings: Settings
}>()

const emit = defineEmits<{
  save: [settings: Settings]
  close: []
}>()

const localSettings = ref<Settings>({ ...props.settings })

watch(() => props.settings, (newSettings) => {
  localSettings.value = { ...newSettings }
}, { deep: true })

function save() {
  emit('save', { ...localSettings.value })
  emit('close')
}
</script>

<style lang="scss" scoped>
.dialog-overlay {
  position: fixed;
  inset: 0;
  background: rgba(0, 0, 0, 0.5);
  display: flex;
  align-items: center;
  justify-content: center;
  z-index: 1000;
}

.dialog {
  background: var(--bg-secondary);
  border-radius: var(--radius-lg);
  box-shadow: var(--shadow-lg);
  width: 480px;
  max-width: 90vw;
  max-height: 80vh;
  overflow: hidden;
  display: flex;
  flex-direction: column;
}

.dialog-header {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 16px 20px;
  border-bottom: 1px solid var(--border-color);

  h2 {
    font-size: 18px;
    font-weight: 600;
    margin: 0;
  }
}

.close-btn {
  width: 28px;
  height: 28px;
  border-radius: 50%;
  background: var(--bg-tertiary);
  border: none;
  cursor: pointer;
  font-size: 14px;

  &:hover {
    background: var(--hover-bg);
  }
}

.dialog-body {
  padding: 20px;
  overflow-y: auto;
  flex: 1;
}

.dialog-footer {
  display: flex;
  justify-content: flex-end;
  gap: 8px;
  padding: 16px 20px;
  border-top: 1px solid var(--border-color);
}

.settings-section {
  margin-bottom: 24px;

  &:last-child {
    margin-bottom: 0;
  }

  h3 {
    font-size: 12px;
    font-weight: 600;
    color: var(--text-secondary);
    text-transform: uppercase;
    letter-spacing: 0.5px;
    margin-bottom: 12px;
  }
}

.setting-item {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 12px 0;
  border-bottom: 1px solid var(--border-color);

  &:last-child {
    border-bottom: none;
  }
}

.setting-label {
  display: flex;
  flex-direction: column;
  gap: 2px;

  span:first-child {
    font-weight: 500;
  }
}

.setting-desc {
  font-size: 12px;
  color: var(--text-secondary);
}

select {
  min-width: 120px;
}

// 开关样式
.switch {
  position: relative;
  display: inline-block;
  width: 44px;
  height: 24px;

  input {
    opacity: 0;
    width: 0;
    height: 0;
  }

  .slider {
    position: absolute;
    cursor: pointer;
    inset: 0;
    background: var(--border-color);
    border-radius: 24px;
    transition: 0.3s;

    &::before {
      position: absolute;
      content: '';
      height: 18px;
      width: 18px;
      left: 3px;
      bottom: 3px;
      background: white;
      border-radius: 50%;
      transition: 0.3s;
    }
  }

  input:checked + .slider {
    background: var(--accent-color);
  }

  input:checked + .slider::before {
    transform: translateX(20px);
  }
}
</style>
