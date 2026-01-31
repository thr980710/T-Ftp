<template>
  <div
    class="splitter"
    @mousedown="startDrag"
    :class="{ dragging: isDragging }"
  >
    <div class="splitter-handle"></div>
  </div>
</template>

<script setup lang="ts">
import { ref, onUnmounted } from 'vue'

const emit = defineEmits<{
  drag: [delta: number]
  'drag-start': []
  'drag-end': []
}>()

const isDragging = ref(false)
const startX = ref(0)
let rafId: number | null = null
let pendingDelta = 0

function startDrag(event: MouseEvent) {
  isDragging.value = true
  startX.value = event.clientX
  pendingDelta = 0
  emit('drag-start')
  document.addEventListener('mousemove', onDrag)
  document.addEventListener('mouseup', stopDrag)
  document.body.style.cursor = 'col-resize'
  document.body.style.userSelect = 'none'
}

function onDrag(event: MouseEvent) {
  if (!isDragging.value) return

  const delta = event.clientX - startX.value
  startX.value = event.clientX
  pendingDelta += delta

  // 使用 requestAnimationFrame 优化性能
  if (rafId === null) {
    rafId = requestAnimationFrame(() => {
      if (pendingDelta !== 0) {
        emit('drag', pendingDelta)
        pendingDelta = 0
      }
      rafId = null
    })
  }
}

function stopDrag() {
  isDragging.value = false
  document.removeEventListener('mousemove', onDrag)
  document.removeEventListener('mouseup', stopDrag)
  document.body.style.cursor = ''
  document.body.style.userSelect = ''

  // 清理 RAF
  if (rafId !== null) {
    cancelAnimationFrame(rafId)
    rafId = null
  }

  // 发送剩余的 delta
  if (pendingDelta !== 0) {
    emit('drag', pendingDelta)
    pendingDelta = 0
  }

  emit('drag-end')
}

onUnmounted(() => {
  document.removeEventListener('mousemove', onDrag)
  document.removeEventListener('mouseup', stopDrag)
  if (rafId !== null) {
    cancelAnimationFrame(rafId)
  }
})
</script>

<style lang="scss" scoped>
.splitter {
  width: 8px;
  min-width: 8px;
  background: var(--border-color);
  cursor: col-resize;
  display: flex;
  align-items: center;
  justify-content: center;
  flex-shrink: 0;
  position: relative;
  z-index: 10;
  // 仅在非拖拽时启用 transition
  transition: background 0.2s;

  &:hover {
    background: var(--accent-color);
  }

  // 拖拽时禁用所有 transition，提升流畅度
  &.dragging {
    background: var(--accent-color);
    transition: none;
  }

  &-handle {
    width: 4px;
    height: 48px;
    background: var(--text-tertiary);
    border-radius: 2px;
    pointer-events: none;
    transition: all 0.2s;
  }

  &:hover &-handle {
    background: white;
    height: 60px;
  }

  &.dragging &-handle {
    background: white;
    height: 60px;
    transition: none;
  }
}
</style>