<template>
  <div class="file-panel" tabindex="0" @focus="handlePanelFocus" @blur="handlePanelBlur" @click="handlePanelFocus">
    <!-- 面板头部 -->
    <div class="panel-header">
      <div class="panel-title">
        <span class="title-text">{{ title }}</span>
        <span v-if="isFtp" class="connection-status" :class="{ connected: isConnected }">
          {{ isConnected ? t('panel.connected') : t('panel.notConnected') }}
        </span>
      </div>
      <div class="panel-actions">
        <template v-if="isFtp">
          <button v-if="!isConnected" class="btn btn-primary btn-sm" @click="$emit('connect')">
            {{ t('panel.connect') }}
          </button>
          <button v-else class="btn btn-secondary btn-sm" @click="$emit('disconnect')">
            {{ t('panel.disconnect') }}
          </button>
        </template>
        <button class="icon-btn" @click="$emit('refresh')" :title="t('panel.refresh')">🔄</button>
        <button class="icon-btn" @click="$emit('create-folder')" :title="t('panel.newFolder')">📁</button>
      </div>
    </div>

    <!-- 路径导航 -->
    <div class="path-bar">
      <button class="path-btn" @click="navigateUp" :disabled="!canGoUp">⬆️</button>
      <div class="path-input-wrapper">
        <input
          type="text"
          class="path-input"
          :value="currentPath"
          @keyup.enter="navigateToPath"
          @blur="navigateToPath"
        />
      </div>
    </div>

    <!-- 搜索栏 -->
    <div v-if="searchVisible" class="search-bar">
      <input
        ref="searchInputRef"
        type="text"
        class="search-input"
        v-model="searchQuery"
        :placeholder="t('panel.searchPlaceholder')"
        @keyup.enter="findNext"
        @keyup.escape="closeSearch"
      />
      <span class="search-count" v-if="searchQuery">
        {{ currentMatchIndex + 1 }}/{{ matchedFiles.length }}
      </span>
      <button class="search-btn" @click="findPrev" title="上一个">▲</button>
      <button class="search-btn" @click="findNext" title="下一个">▼</button>
      <button class="search-btn" @click="closeSearch" title="关闭">✕</button>
    </div>

    <!-- 文件列表 -->
    <div
      ref="fileListRef"
      class="file-list"
      @dragover.prevent
      @drop="handleDrop"
      @mousedown="startSelection"
      @mousemove="updateSelection"
      @mouseup="endSelection"
      @mouseleave="endSelection"
    >
      <!-- 框选矩形 -->
      <div
        v-if="selectionBox.active"
        class="selection-box"
        :style="selectionBoxStyle"
      ></div>

      <div v-if="!isConnected && isFtp" class="empty-state">
        <div class="empty-icon">🔌</div>
        <div class="empty-text">{{ t('panel.clickToConnect') }}</div>
        <button class="btn btn-primary" @click="$emit('connect')">{{ t('panel.connectServer') }}</button>
      </div>

      <div v-else-if="files.length === 0" class="empty-state">
        <div class="empty-icon">📂</div>
        <div class="empty-text">{{ t('panel.emptyFolder') }}</div>
      </div>

      <template v-else>
        <div
          v-for="file in files"
          :key="file.name"
          :ref="el => setFileItemRef(file.name, el)"
          class="file-item"
          :class="{ selected: selectedFiles.includes(file.name), directory: file.isDirectory }"
          @click="selectFile(file, $event)"
          @dblclick="handleDoubleClick(file)"
          @contextmenu.prevent="showContextMenu($event, file)"
          draggable="true"
          @dragstart="handleDragStart($event, file)"
        >
          <div class="file-icon">{{ getFileIcon(file) }}</div>
          <div class="file-info">
            <div class="file-name">{{ file.name }}</div>
            <div class="file-meta">
              <span v-if="!file.isDirectory" class="file-size">{{ formatSize(file.size) }}</span>
              <span class="file-date">{{ file.modified }}</span>
            </div>
          </div>
        </div>
      </template>
    </div>

    <!-- 状态栏 -->
    <div class="status-bar">
      <span>{{ files.length }} {{ t('panel.items') }}</span>
      <span v-if="selectedFiles.length > 0">{{ t('panel.selected') }} {{ selectedFiles.length }}</span>
    </div>

    <!-- 右键菜单 -->
    <div
      v-if="contextMenu.visible"
      class="context-menu"
      :style="{ left: contextMenu.x + 'px', top: contextMenu.y + 'px' }"
      @click.stop
    >
      <!-- FTP 面板：显示下载选项 -->
      <template v-if="isFtp">
        <div class="menu-item" @click="handleDownloadSelected">{{ t('panel.downloadToLocal') }}</div>
        <div class="menu-divider"></div>
      </template>
      <!-- 本地面板：显示上传选项 -->
      <template v-else>
        <div
          v-if="ftpStore.leftConnected"
          class="menu-item"
          @click="handleUploadToLeft"
        >
          {{ t('panel.uploadToLeft') }}
        </div>
        <div
          v-if="ftpStore.rightConnected"
          class="menu-item"
          @click="handleUploadToRight"
        >
          {{ t('panel.uploadToRight') }}
        </div>
        <div
          v-if="ftpStore.leftConnected || ftpStore.rightConnected"
          class="menu-divider"
        ></div>
      </template>
      <div class="menu-item" @click="handleRename">{{ t('panel.rename') }}</div>
      <div class="menu-item danger" @click="handleDeleteSelected">{{ t('panel.delete') }}</div>
    </div>
  </div>
</template>

<script setup lang="ts">
import { ref, computed, onMounted, onUnmounted, nextTick, watch } from 'vue'
import { useFtpStore } from '../stores/ftpStore'
import { useI18n } from '../i18n'

const { t } = useI18n()

interface FileItem {
  name: string
  path: string
  size: number
  modified: string
  isDirectory: boolean
}

const props = defineProps<{
  panelId: string
  title: string
  isFtp: boolean
  isConnected: boolean
  currentPath: string
  files: FileItem[]
}>()

const emit = defineEmits<{
  connect: []
  disconnect: []
  navigate: [path: string]
  refresh: []
  upload: [files: string[]]
  download: [files: string[]]
  delete: [files: string[]]
  'create-folder': []
  open: [path: string]
  'drop-transfer': [data: { sourcePanel: string; sourceIsFtp: boolean; destPanel: string; destIsFtp: boolean; files: string[] }]
  'upload-to': [target: 'left' | 'right', files: string[]]
  'request-delete': [files: { name: string; path: string; isDirectory: boolean }[]]
  'panel-focus': []
}>()

const ftpStore = useFtpStore()

const selectedFiles = ref<string[]>([])
const contextMenu = ref({ visible: false, x: 0, y: 0, file: null as FileItem | null })

// 搜索相关
const searchVisible = ref(false)
const searchQuery = ref('')
const searchInputRef = ref<HTMLInputElement | null>(null)
const currentMatchIndex = ref(0)

// 键盘字母定位相关
const typeBuffer = ref('')
const typeTimeout = ref<number | null>(null)
const isFocused = ref(false)  // 面板焦点状态

// 框选相关
const fileListRef = ref<HTMLElement | null>(null)
const fileItemRefs = ref<Map<string, HTMLElement>>(new Map())
const selectionBox = ref({
  active: false,
  startX: 0,
  startY: 0,
  currentX: 0,
  currentY: 0
})

// 框选前的已选文件（用于 Ctrl 追加选择）
const preSelectionFiles = ref<string[]>([])

// RAF ID 用于优化框选性能
let selectionRafId: number | null = null

const canGoUp = computed(() => props.currentPath !== '/' && props.currentPath !== '')

// 匹配的文件列表
const matchedFiles = computed(() => {
  if (!searchQuery.value) return []
  const query = searchQuery.value.toLowerCase()
  return props.files.filter(f => f.name.toLowerCase().includes(query))
})

// 框选矩形样式
const selectionBoxStyle = computed(() => {
  const { startX, startY, currentX, currentY } = selectionBox.value
  const left = Math.min(startX, currentX)
  const top = Math.min(startY, currentY)
  const width = Math.abs(currentX - startX)
  const height = Math.abs(currentY - startY)
  return {
    left: `${left}px`,
    top: `${top}px`,
    width: `${width}px`,
    height: `${height}px`
  }
})

// 设置文件项引用
function setFileItemRef(name: string, el: unknown) {
  if (el) {
    fileItemRefs.value.set(name, el as HTMLElement)
  } else {
    fileItemRefs.value.delete(name)
  }
}

// 开始框选
function startSelection(event: MouseEvent) {
  // 如果点击的是文件项，不启动框选
  const target = event.target as HTMLElement
  if (target.closest('.file-item')) {
    return
  }

  const rect = fileListRef.value?.getBoundingClientRect()
  if (!rect) return

  // 记录框选前的选中状态（用于 Ctrl 追加）
  if (event.ctrlKey || event.metaKey) {
    preSelectionFiles.value = [...selectedFiles.value]
  } else {
    preSelectionFiles.value = []
    selectedFiles.value = []
  }

  selectionBox.value = {
    active: true,
    startX: event.clientX - rect.left + (fileListRef.value?.scrollLeft || 0),
    startY: event.clientY - rect.top + (fileListRef.value?.scrollTop || 0),
    currentX: event.clientX - rect.left + (fileListRef.value?.scrollLeft || 0),
    currentY: event.clientY - rect.top + (fileListRef.value?.scrollTop || 0)
  }
}

// 更新框选
function updateSelection(event: MouseEvent) {
  if (!selectionBox.value.active) return

  const rect = fileListRef.value?.getBoundingClientRect()
  if (!rect) return

  selectionBox.value.currentX = event.clientX - rect.left + (fileListRef.value?.scrollLeft || 0)
  selectionBox.value.currentY = event.clientY - rect.top + (fileListRef.value?.scrollTop || 0)

  // 使用 requestAnimationFrame 优化碰撞检测
  if (selectionRafId === null) {
    selectionRafId = requestAnimationFrame(() => {
      computeSelectedFiles()
      selectionRafId = null
    })
  }
}

// 计算选中的文件
function computeSelectedFiles() {
  // 计算框选矩形
  const boxRect = {
    left: Math.min(selectionBox.value.startX, selectionBox.value.currentX),
    top: Math.min(selectionBox.value.startY, selectionBox.value.currentY),
    right: Math.max(selectionBox.value.startX, selectionBox.value.currentX),
    bottom: Math.max(selectionBox.value.startY, selectionBox.value.currentY)
  }

  // 检测与文件项的碰撞
  const newSelected: string[] = [...preSelectionFiles.value]

  for (const file of props.files) {
    const el = fileItemRefs.value.get(file.name)
    if (!el) continue

    const itemRect = el.getBoundingClientRect()
    const listRect = fileListRef.value?.getBoundingClientRect()
    if (!listRect) continue

    // 转换为相对于 file-list 的坐标
    const itemRelRect = {
      left: itemRect.left - listRect.left + (fileListRef.value?.scrollLeft || 0),
      top: itemRect.top - listRect.top + (fileListRef.value?.scrollTop || 0),
      right: itemRect.right - listRect.left + (fileListRef.value?.scrollLeft || 0),
      bottom: itemRect.bottom - listRect.top + (fileListRef.value?.scrollTop || 0)
    }

    // 检测矩形相交
    const intersects = !(
      boxRect.right < itemRelRect.left ||
      boxRect.left > itemRelRect.right ||
      boxRect.bottom < itemRelRect.top ||
      boxRect.top > itemRelRect.bottom
    )

    if (intersects && !newSelected.includes(file.name)) {
      newSelected.push(file.name)
    }
  }

  selectedFiles.value = newSelected
}

// 结束框选
function endSelection() {
  selectionBox.value.active = false
  if (selectionRafId !== null) {
    cancelAnimationFrame(selectionRafId)
    selectionRafId = null
  }
}

function getFileIcon(file: FileItem): string {
  if (file.isDirectory) return '📁'
  const ext = file.name.split('.').pop()?.toLowerCase()
  const icons: Record<string, string> = {
    txt: '📄', md: '📝', pdf: '📕',
    jpg: '🖼️', jpeg: '🖼️', png: '🖼️', gif: '🖼️', svg: '🖼️',
    mp3: '🎵', wav: '🎵', flac: '🎵',
    mp4: '🎬', avi: '🎬', mkv: '🎬',
    zip: '📦', rar: '📦', '7z': '📦', tar: '📦', gz: '📦',
    js: '📜', ts: '📜', vue: '📜', jsx: '📜', tsx: '📜',
    html: '🌐', css: '🎨', scss: '🎨',
    json: '📋', xml: '📋', yaml: '📋',
    exe: '⚙️', app: '⚙️', dmg: '⚙️'
  }
  return icons[ext || ''] || '📄'
}

function formatSize(bytes: number): string {
  if (bytes === 0) return '0 B'
  const k = 1024
  const sizes = ['B', 'KB', 'MB', 'GB', 'TB']
  const i = Math.floor(Math.log(bytes) / Math.log(k))
  return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i]
}

function selectFile(file: FileItem, event: MouseEvent) {
  if (event.ctrlKey || event.metaKey) {
    // 多选
    const index = selectedFiles.value.indexOf(file.name)
    if (index > -1) {
      selectedFiles.value.splice(index, 1)
    } else {
      selectedFiles.value.push(file.name)
    }
  } else if (event.shiftKey && selectedFiles.value.length > 0) {
    // 范围选择
    const lastSelected = selectedFiles.value[selectedFiles.value.length - 1]
    const lastIndex = props.files.findIndex(f => f.name === lastSelected)
    const currentIndex = props.files.findIndex(f => f.name === file.name)
    const start = Math.min(lastIndex, currentIndex)
    const end = Math.max(lastIndex, currentIndex)
    selectedFiles.value = props.files.slice(start, end + 1).map(f => f.name)
  } else {
    // 单选
    selectedFiles.value = [file.name]
  }
}

function handleDoubleClick(file: FileItem) {
  if (file.isDirectory) {
    emit('navigate', file.path || file.name)
  } else if (!props.isFtp) {
    emit('open', file.path)
  }
}

function navigateUp() {
  emit('navigate', '..')
}

function navigateToPath(event: Event) {
  const input = event.target as HTMLInputElement
  emit('navigate', input.value)
}

function showContextMenu(event: MouseEvent, file: FileItem) {
  contextMenu.value = {
    visible: true,
    x: event.clientX,
    y: event.clientY,
    file
  }
  if (!selectedFiles.value.includes(file.name)) {
    selectedFiles.value = [file.name]
  }
}

function hideContextMenu() {
  contextMenu.value.visible = false
}

// 面板焦点处理
function handlePanelFocus() {
  isFocused.value = true
  emit('panel-focus')
}

function handlePanelBlur() {
  isFocused.value = false
}

// 搜索功能
function openSearch() {
  searchVisible.value = true
  searchQuery.value = ''
  currentMatchIndex.value = 0
  nextTick(() => {
    searchInputRef.value?.focus()
  })
}

function closeSearch() {
  searchVisible.value = false
  searchQuery.value = ''
  currentMatchIndex.value = 0
}

function findNext() {
  if (matchedFiles.value.length === 0) return
  currentMatchIndex.value = (currentMatchIndex.value + 1) % matchedFiles.value.length
  scrollToMatch()
}

function findPrev() {
  if (matchedFiles.value.length === 0) return
  currentMatchIndex.value = (currentMatchIndex.value - 1 + matchedFiles.value.length) % matchedFiles.value.length
  scrollToMatch()
}

function scrollToMatch() {
  const file = matchedFiles.value[currentMatchIndex.value]
  if (file) {
    selectedFiles.value = [file.name]
    const el = fileItemRefs.value.get(file.name)
    el?.scrollIntoView({ behavior: 'smooth', block: 'center' })
  }
}

function handleKeydown(event: KeyboardEvent) {
  // 只有当前面板获得焦点时才处理键盘事件
  if (!isFocused.value) {
    return
  }

  // Ctrl+F 打开搜索
  if ((event.ctrlKey || event.metaKey) && event.key === 'f') {
    event.preventDefault()
    openSearch()
    return
  }

  // Ctrl+A 全选
  if ((event.ctrlKey || event.metaKey) && event.key === 'a') {
    event.preventDefault()
    selectedFiles.value = props.files.map(f => f.name)
    return
  }

  // Delete 键删除
  if (event.key === 'Delete' && selectedFiles.value.length > 0) {
    event.preventDefault()
    handleDeleteSelected()
    return
  }

  // 如果搜索栏打开或有修饰键，不处理字母定位
  if (searchVisible.value || event.ctrlKey || event.metaKey || event.altKey) {
    return
  }

  // 处理字母/数字键定位文件
  const key = event.key.toLowerCase()
  if (key.length === 1 && /[a-z0-9]/.test(key)) {
    event.preventDefault()

    // 清除之前的超时
    if (typeTimeout.value) {
      clearTimeout(typeTimeout.value)
    }

    // 累积输入的字符
    typeBuffer.value += key

    // 查找匹配的文件
    const matchingFile = props.files.find(f =>
      f.name.toLowerCase().startsWith(typeBuffer.value)
    )

    if (matchingFile) {
      selectedFiles.value = [matchingFile.name]
      const el = fileItemRefs.value.get(matchingFile.name)
      el?.scrollIntoView({ behavior: 'smooth', block: 'center' })
    }

    // 500ms 后清空缓冲区
    typeTimeout.value = window.setTimeout(() => {
      typeBuffer.value = ''
    }, 500)
  }
}

function handleDownloadSelected() {
  emit('download', selectedFiles.value)
  hideContextMenu()
}

function handleUploadToLeft() {
  emit('upload-to', 'left', selectedFiles.value)
  hideContextMenu()
}

function handleUploadToRight() {
  emit('upload-to', 'right', selectedFiles.value)
  hideContextMenu()
}

function handleDeleteSelected() {
  // 获取选中文件的详细信息
  const filesToDelete = selectedFiles.value
    .map(name => props.files.find(f => f.name === name))
    .filter((f): f is FileItem => f !== undefined)
    .map(f => ({ name: f.name, path: f.path, isDirectory: f.isDirectory }))

  if (filesToDelete.length > 0) {
    emit('request-delete', filesToDelete)
  }
  hideContextMenu()
}

function handleRename() {
  if (selectedFiles.value.length === 1) {
    const newName = prompt(t('panel.renamePrompt'), selectedFiles.value[0])
    if (newName && newName !== selectedFiles.value[0]) {
      // 触发重命名事件
    }
  }
  hideContextMenu()
}

function handleDragStart(event: DragEvent, file: FileItem) {
  if (!selectedFiles.value.includes(file.name)) {
    selectedFiles.value = [file.name]
  }
  event.dataTransfer?.setData('text/plain', JSON.stringify({
    panel: props.panelId,
    isFtp: props.isFtp,
    files: selectedFiles.value
  }))
}

function handleDrop(event: DragEvent) {
  const data = event.dataTransfer?.getData('text/plain')
  if (data) {
    try {
      const { panel: sourcePanel, files, isFtp: sourceIsFtp } = JSON.parse(data)
      if (sourcePanel !== props.panelId) {
        // 从其他面板拖入
        // 传递源面板信息，让 App.vue 处理
        emit('drop-transfer', {
          sourcePanel,
          sourceIsFtp,
          destPanel: props.panelId,
          destIsFtp: props.isFtp,
          files
        })
      }
    } catch {
      // 忽略解析错误
    }
  }
}

// 监听下载完成后的文件定位
watch(
  () => ftpStore.pendingScrollToFile,
  (pending) => {
    if (pending && pending.panel === props.panelId) {
      nextTick(() => {
        const el = fileItemRefs.value.get(pending.fileName)
        if (el) {
          selectedFiles.value = [pending.fileName]
          el.scrollIntoView({ behavior: 'smooth', block: 'center' })
        }
        ftpStore.pendingScrollToFile = null
      })
    }
  },
  { immediate: true }
)

onMounted(() => {
  document.addEventListener('click', hideContextMenu)
  document.addEventListener('keydown', handleKeydown)
})

onUnmounted(() => {
  document.removeEventListener('click', hideContextMenu)
  document.removeEventListener('keydown', handleKeydown)
})

// 清除选中
function clearSelection() {
  selectedFiles.value = []
}

// 清除焦点状态
function clearFocus() {
  isFocused.value = false
}

// 暴露方法给父组件
defineExpose({
  clearSelection,
  clearFocus
})
</script>

<style lang="scss" scoped>
.file-panel {
  display: flex;
  flex-direction: column;
  background: var(--bg-secondary);
  min-width: 200px;
  flex-shrink: 0;
  overflow: hidden;
  contain: layout style;
  will-change: width;
}

.panel-header {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding: 12px 16px;
  border-bottom: 1px solid var(--border-color);
}

.panel-title {
  display: flex;
  align-items: center;
  gap: 8px;
}

.title-text {
  font-weight: 600;
}

.connection-status {
  font-size: 12px;
  padding: 2px 8px;
  border-radius: 10px;
  background: var(--error-color);
  color: white;

  &.connected {
    background: var(--success-color);
  }
}

.panel-actions {
  display: flex;
  gap: 8px;
}

.path-bar {
  display: flex;
  align-items: center;
  gap: 8px;
  padding: 8px 16px;
  border-bottom: 1px solid var(--border-color);
}

.path-btn {
  width: 32px;
  height: 32px;
  border-radius: var(--radius-sm);
  background: var(--bg-tertiary);
  border: 1px solid var(--border-color);

  &:hover:not(:disabled) {
    background: var(--hover-bg);
  }

  &:disabled {
    opacity: 0.5;
    cursor: not-allowed;
  }
}

.path-input-wrapper {
  flex: 1;
}

.path-input {
  width: 100%;
  height: 32px;
  padding: 0 12px;
  font-size: 13px;
}

.search-bar {
  display: flex;
  align-items: center;
  gap: 8px;
  padding: 8px 16px;
  background: var(--bg-tertiary);
  border-bottom: 1px solid var(--border-color);
}

.search-input {
  flex: 1;
  height: 28px;
  padding: 0 10px;
  font-size: 13px;
  border: 1px solid var(--border-color);
  border-radius: var(--radius-sm);
  background: var(--bg-primary);

  &:focus {
    outline: none;
    border-color: var(--accent-color);
  }
}

.search-count {
  font-size: 12px;
  color: var(--text-secondary);
  min-width: 40px;
  text-align: center;
}

.search-btn {
  width: 24px;
  height: 24px;
  padding: 0;
  border: none;
  background: transparent;
  cursor: pointer;
  border-radius: var(--radius-sm);
  font-size: 10px;

  &:hover {
    background: var(--hover-bg);
  }
}

.file-list {
  flex: 1;
  overflow-y: auto;
  padding: 16px;
  position: relative;
  user-select: none;
  contain: layout style;
  will-change: scroll-position;
}

.selection-box {
  position: absolute;
  border: 1px solid var(--accent-color);
  background: rgba(var(--accent-color-rgb, 59, 130, 246), 0.15);
  pointer-events: none;
  z-index: 10;
}

.empty-state {
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  height: 100%;
  gap: 16px;
  color: var(--text-secondary);
}

.empty-icon {
  font-size: 48px;
}

.empty-text {
  font-size: 14px;
}

.file-item {
  display: flex;
  align-items: center;
  gap: 12px;
  padding: 8px 12px;
  border-radius: var(--radius-sm);
  cursor: pointer;
  transition: background 0.1s ease-out;
  contain: layout style;

  &:hover {
    background: var(--hover-bg);
  }

  &.selected {
    background: var(--accent-color);
    color: white;

    .file-meta {
      color: rgba(255, 255, 255, 0.8);
    }
  }

  &.directory {
    font-weight: 500;
  }
}

.file-icon {
  font-size: 24px;
  width: 32px;
  text-align: center;
}

.file-info {
  flex: 1;
  min-width: 0;
}

.file-name {
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.file-meta {
  display: flex;
  gap: 12px;
  font-size: 12px;
  color: var(--text-secondary);
  margin-top: 2px;
}

.status-bar {
  display: flex;
  justify-content: space-between;
  padding: 8px 16px;
  font-size: 12px;
  color: var(--text-secondary);
  border-top: 1px solid var(--border-color);
}

.context-menu {
  position: fixed;
  background: var(--bg-secondary);
  border: 1px solid var(--border-color);
  border-radius: var(--radius-md);
  box-shadow: var(--shadow-lg);
  padding: 4px 0;
  min-width: 160px;
  z-index: 1000;
}

.menu-item {
  padding: 8px 16px;
  cursor: pointer;
  transition: background 0.15s;

  &:hover {
    background: var(--hover-bg);
  }

  &.danger {
    color: var(--error-color);
  }
}

.menu-divider {
  height: 1px;
  background: var(--border-color);
  margin: 4px 0;
}
</style>
