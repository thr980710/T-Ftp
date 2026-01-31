<template>
  <div class="dialog-overlay" @click.self="$emit('cancel')">
    <div class="dialog">
      <div class="dialog-header">
        <h3>{{ t('delete.title') }}</h3>
        <button class="close-btn" @click="$emit('cancel')">×</button>
      </div>
      <div class="dialog-body">
        <p class="warning-text">{{ t('delete.message', { count: files.length }) }}</p>
        <div class="file-list">
          <div
            v-for="file in files"
            :key="file.path"
            class="file-item"
          >
            <span class="file-icon">{{ file.isDirectory ? '📁' : '📄' }}</span>
            <span class="file-name">{{ file.name }}</span>
            <span class="file-type">{{ file.isDirectory ? '(' + t('delete.folder') + ')' : '' }}</span>
          </div>
        </div>
      </div>
      <div class="dialog-footer">
        <button class="btn btn-secondary" @click="$emit('cancel')">{{ t('delete.cancel') }}</button>
        <button class="btn btn-danger" @click="$emit('confirm')">{{ t('delete.confirm') }}</button>
      </div>
    </div>
  </div>
</template>

<script setup lang="ts">
import { useI18n } from '../i18n'

const { t } = useI18n()

interface FileToDelete {
  name: string
  path: string
  isDirectory: boolean
}

defineProps<{
  files: FileToDelete[]
}>()

defineEmits<{
  confirm: []
  cancel: []
}>()
</script>

<style lang="scss" scoped>
.dialog-overlay {
  position: fixed;
  top: 0;
  left: 0;
  right: 0;
  bottom: 0;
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
  width: 450px;
  max-width: 90vw;
  max-height: 80vh;
  display: flex;
  flex-direction: column;
}

.dialog-header {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 16px 20px;
  border-bottom: 1px solid var(--border-color);

  h3 {
    margin: 0;
    font-size: 16px;
    font-weight: 600;
  }
}

.close-btn {
  width: 28px;
  height: 28px;
  border: none;
  background: transparent;
  font-size: 20px;
  cursor: pointer;
  border-radius: var(--radius-sm);
  color: var(--text-secondary);

  &:hover {
    background: var(--hover-bg);
  }
}

.dialog-body {
  padding: 20px;
  overflow-y: auto;
  flex: 1;
}

.warning-text {
  margin: 0 0 16px 0;
  color: var(--error-color);
  font-weight: 500;
}

.file-list {
  max-height: 300px;
  overflow-y: auto;
  border: 1px solid var(--border-color);
  border-radius: var(--radius-sm);
}

.file-item {
  display: flex;
  align-items: center;
  gap: 8px;
  padding: 8px 12px;
  border-bottom: 1px solid var(--border-color);

  &:last-child {
    border-bottom: none;
  }
}

.file-icon {
  font-size: 16px;
}

.file-name {
  flex: 1;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.file-type {
  font-size: 12px;
  color: var(--text-secondary);
}

.dialog-footer {
  display: flex;
  justify-content: flex-end;
  gap: 12px;
  padding: 16px 20px;
  border-top: 1px solid var(--border-color);
}

.btn-danger {
  background: var(--error-color);
  color: white;

  &:hover {
    background: #c0392b;
  }
}
</style>
