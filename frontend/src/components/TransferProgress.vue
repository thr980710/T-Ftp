<template>
  <div class="transfer-panel" :class="{ expanded: isExpanded }">
    <div class="transfer-header" @click="toggleExpand">
      <div class="header-info">
        <span class="header-title">{{ t('transfer.title') }}</span>
        <span class="task-count" v-if="activeTasks.length > 0">
          {{ activeTasks.length }} {{ t('transfer.pending') }}
        </span>
      </div>
      <div class="header-actions" @click.stop>
        <button class="icon-btn" @click="$emit('clear')" :title="t('transfer.clearCompleted')">🗑️</button>
        <button class="icon-btn" @click="toggleExpand">
          {{ isExpanded ? '▼' : '▲' }}
        </button>
      </div>
    </div>

    <div v-if="isExpanded" class="transfer-list">
      <div v-if="tasks.length === 0" class="empty-state">
        {{ t('transfer.noTasks') }}
      </div>

      <div
        v-for="task in tasks"
        :key="task.id"
        class="transfer-item"
        :class="task.status"
      >
        <div class="task-icon">
          {{ task.type === 'upload' ? '⬆️' : '⬇️' }}
        </div>
        <div class="task-info">
          <div class="task-name">{{ task.fileName }}</div>
          <div class="task-meta">
            <span>{{ task.sourcePanel }} → {{ task.destPanel }}</span>
            <span>{{ formatSize(task.transferredSize) }} / {{ formatSize(task.totalSize) }}</span>
          </div>
          <div class="progress-bar">
            <div class="progress-fill" :style="{ width: task.progress + '%' }"></div>
          </div>
        </div>
        <div class="task-actions">
          <template v-if="task.status === 'inProgress'">
            <button class="icon-btn" @click="$emit('pause', task.id)" title="暂停">⏸️</button>
          </template>
          <template v-else-if="task.status === 'paused'">
            <button class="icon-btn" @click="$emit('resume', task.id)" title="继续">▶️</button>
          </template>
          <template v-else-if="task.status === 'completed'">
            <span class="status-icon success">✅</span>
          </template>
          <template v-else-if="task.status === 'failed'">
            <span class="status-icon error" :title="task.errorMessage">❌</span>
          </template>
          <button
            v-if="task.status !== 'completed'"
            class="icon-btn"
            @click="$emit('cancel', task.id)"
            title="取消"
          >
            ✖️
          </button>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup lang="ts">
import { ref, computed } from 'vue'
import { useI18n } from '../i18n'

const { t } = useI18n()

interface TransferTask {
  id: string
  fileName: string
  sourcePath: string
  destinationPath: string
  sourcePanel: string
  destPanel: string
  type: 'upload' | 'download'
  status: 'pending' | 'inProgress' | 'paused' | 'completed' | 'failed' | 'cancelled'
  totalSize: number
  transferredSize: number
  progress: number
  errorMessage?: string
}

const props = defineProps<{
  tasks: TransferTask[]
}>()

defineEmits<{
  pause: [taskId: string]
  resume: [taskId: string]
  cancel: [taskId: string]
  clear: []
}>()

const isExpanded = ref(true)

const activeTasks = computed(() =>
  props.tasks.filter(t => t.status === 'inProgress' || t.status === 'pending')
)

function toggleExpand() {
  isExpanded.value = !isExpanded.value
}

function formatSize(bytes: number): string {
  if (bytes === 0 || bytes === undefined || bytes === null || isNaN(bytes)) return '0 B'
  const k = 1024
  const sizes = ['B', 'KB', 'MB', 'GB', 'TB']
  const i = Math.floor(Math.log(bytes) / Math.log(k))
  if (i < 0 || i >= sizes.length) return '0 B'
  return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i]
}
</script>

<style lang="scss" scoped>
.transfer-panel {
  background: var(--bg-secondary);
  border-top: 1px solid var(--border-color);
  max-height: 40px;
  transition: max-height 0.3s ease;

  &.expanded {
    max-height: 300px;
  }
}

.transfer-header {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 8px 16px;
  cursor: pointer;
  user-select: none;

  &:hover {
    background: var(--hover-bg);
  }
}

.header-info {
  display: flex;
  align-items: center;
  gap: 12px;
}

.header-title {
  font-weight: 600;
}

.task-count {
  font-size: 12px;
  color: var(--accent-color);
}

.header-actions {
  display: flex;
  gap: 8px;
}

.transfer-list {
  max-height: 260px;
  overflow-y: auto;
  padding: 0 16px 16px;
}

.empty-state {
  text-align: center;
  padding: 24px;
  color: var(--text-secondary);
}

.transfer-item {
  display: flex;
  align-items: center;
  gap: 12px;
  padding: 12px;
  border-radius: var(--radius-md);
  background: var(--bg-tertiary);
  margin-bottom: 8px;

  &.completed {
    opacity: 0.7;
  }

  &.failed {
    background: rgba(255, 59, 48, 0.1);
  }
}

.task-icon {
  font-size: 20px;
}

.task-info {
  flex: 1;
  min-width: 0;
}

.task-name {
  font-weight: 500;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.task-meta {
  display: flex;
  justify-content: space-between;
  font-size: 12px;
  color: var(--text-secondary);
  margin: 4px 0;
}

.progress-bar {
  height: 4px;
  background: var(--border-color);
  border-radius: 2px;
  overflow: hidden;
}

.progress-fill {
  height: 100%;
  background: var(--accent-color);
  transition: width 0.3s ease;
}

.task-actions {
  display: flex;
  align-items: center;
  gap: 4px;
}

.status-icon {
  font-size: 16px;

  &.success {
    color: var(--success-color);
  }

  &.error {
    color: var(--error-color);
  }
}
</style>
