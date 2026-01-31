<template>
  <div class="dialog-overlay" @click.self="$emit('close')">
    <div class="dialog error-dialog">
      <div class="dialog-header">
        <h2>{{ title }}</h2>
        <button class="close-btn" @click="$emit('close')">✕</button>
      </div>

      <div class="dialog-body">
        <div class="error-icon">❌</div>
        <div class="error-message">{{ message }}</div>
        <div class="error-detail" v-if="detail">{{ detail }}</div>
      </div>

      <div class="dialog-footer">
        <button class="btn btn-primary" @click="$emit('close')">{{ t('error.ok') }}</button>
      </div>
    </div>
  </div>
</template>

<script setup lang="ts">
import { useI18n } from '../i18n'

const { t } = useI18n()

defineProps<{
  title: string
  message: string
  detail?: string
}>()

defineEmits<{
  close: []
}>()
</script>

<style lang="scss" scoped>
.dialog-overlay {
  position: fixed;
  inset: 0;
  background: rgba(0, 0, 0, 0.5);
  display: flex;
  align-items: center;
  justify-content: center;
  z-index: 1001;
}

.error-dialog {
  background: var(--bg-secondary);
  border-radius: var(--radius-lg);
  box-shadow: var(--shadow-lg);
  width: 400px;
  max-width: 90vw;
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
    color: #ef4444;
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
  color: var(--text-primary);

  &:hover {
    background: var(--hover-bg);
  }
}

.dialog-body {
  padding: 24px 20px;
  text-align: center;
}

.error-icon {
  font-size: 48px;
  margin-bottom: 16px;
}

.error-message {
  font-size: 16px;
  font-weight: 500;
  margin-bottom: 8px;
}

.error-detail {
  font-size: 13px;
  color: var(--text-secondary);
  word-break: break-all;
}

.dialog-footer {
  display: flex;
  justify-content: center;
  padding: 16px 20px;
  border-top: 1px solid var(--border-color);
}
</style>
