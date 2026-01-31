<template>
  <div class="dialog-overlay" @click.self="$emit('cancel')">
    <div class="dialog">
      <div class="dialog-header">
        <h2>{{ t('download.title') }}</h2>
        <button class="close-btn" @click="$emit('cancel')">✕</button>
      </div>

      <div class="dialog-body">
        <div class="info-section">
          <div class="info-item">
            <label>{{ t('download.sourcePath') }}</label>
            <div class="path-display">
              <span class="icon">📁</span>
              <span class="path">{{ sourcePath }}</span>
            </div>
          </div>

          <div class="arrow">↓</div>

          <div class="info-item">
            <label>{{ t('download.destPath') }}</label>
            <div class="path-display">
              <span class="icon">💾</span>
              <span class="path">{{ destinationPath }}</span>
            </div>
          </div>
        </div>

        <div class="file-list" v-if="files.length > 0">
          <label>{{ t('download.selectedFiles') }} ({{ files.length }})</label>
          <div class="files">
            <div v-for="file in files" :key="file.path" class="file-item">
              <span class="file-icon">{{ file.isDirectory ? '📁' : '📄' }}</span>
              <span class="file-name">{{ file.name }}</span>
              <span class="file-type">{{ file.isDirectory ? t('download.folder') : t('download.file') }}</span>
            </div>
          </div>
        </div>
      </div>

      <div class="dialog-footer">
        <button class="btn btn-secondary" @click="$emit('cancel')">{{ t('download.cancel') }}</button>
        <button class="btn btn-primary" @click="$emit('confirm')">{{ t('download.confirm') }}</button>
      </div>
    </div>
  </div>
</template>

<script setup lang="ts">
import { useI18n } from '../i18n'

const { t } = useI18n()

interface FileItem {
  name: string
  path: string
  isDirectory: boolean
}

defineProps<{
  sourcePath: string
  destinationPath: string
  files: FileItem[]
}>()

defineEmits<{
  confirm: []
  cancel: []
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
  z-index: 1000;
}

.dialog {
  background: var(--bg-secondary);
  border-radius: var(--radius-lg);
  box-shadow: var(--shadow-lg);
  width: 500px;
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
  color: var(--text-primary);

  &:hover {
    background: var(--hover-bg);
  }
}

.dialog-body {
  padding: 20px;
  overflow-y: auto;
}

.info-section {
  margin-bottom: 20px;
}

.info-item {
  label {
    display: block;
    font-size: 12px;
    color: var(--text-secondary);
    margin-bottom: 8px;
  }
}

.path-display {
  display: flex;
  align-items: center;
  gap: 8px;
  padding: 12px;
  background: var(--bg-tertiary);
  border-radius: var(--radius-md);

  .icon {
    font-size: 20px;
  }

  .path {
    font-family: monospace;
    font-size: 13px;
    word-break: break-all;
  }
}

.arrow {
  text-align: center;
  font-size: 24px;
  color: var(--text-secondary);
  margin: 12px 0;
}

.file-list {
  label {
    display: block;
    font-size: 12px;
    color: var(--text-secondary);
    margin-bottom: 8px;
  }
}

.files {
  max-height: 200px;
  overflow-y: auto;
  border: 1px solid var(--border-color);
  border-radius: var(--radius-md);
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

  .file-icon {
    font-size: 16px;
  }

  .file-name {
    flex: 1;
    font-size: 13px;
  }

  .file-type {
    font-size: 11px;
    color: var(--text-secondary);
    padding: 2px 6px;
    background: var(--bg-tertiary);
    border-radius: var(--radius-sm);
  }
}

.dialog-footer {
  display: flex;
  justify-content: flex-end;
  gap: 8px;
  padding: 16px 20px;
  border-top: 1px solid var(--border-color);
}
</style>
