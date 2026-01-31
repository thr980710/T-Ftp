<template>
  <div class="app" :class="{ 'dark-theme': isDarkTheme }">
    <!-- 标题栏 -->
    <header class="title-bar">
      <div class="title-bar-content">
        <h1 class="app-title">{{ t('app.title') }}</h1>
        <div class="title-bar-actions">
          <button class="icon-btn" @click="toggleTheme" :title="isDarkTheme ? t('app.toggleLight') : t('app.toggleDark')">
            <span v-if="isDarkTheme">☀️</span>
            <span v-else>🌙</span>
          </button>
          <button class="icon-btn" @click="showSettings = true" :title="t('app.settings')">⚙️</button>
        </div>
      </div>
    </header>

    <!-- 主内容区 -->
    <main class="main-content" :class="{ 'is-resizing': isSplitterDragging }">
      <!-- 左侧 FTP 面板 -->
      <FilePanel
        ref="leftPanelRef"
        panel-id="left"
        :title="t('panel.leftFtp')"
        :is-ftp="true"
        :is-connected="leftConnected"
        :current-path="leftPath"
        :files="leftFiles"
        :style="{ width: panelWidths.left + 'px' }"
        @connect="showConnectDialog('left')"
        @disconnect="disconnectLeft"
        @navigate="navigateLeft"
        @refresh="refreshLeft"
        @upload="handleUpload('left', $event)"
        @download="handleDownload('left', $event)"
        @delete="handleDelete('left', $event)"
        @create-folder="handleCreateFolder('left')"
        @drop-transfer="handleDropTransfer"
        @request-delete="handleRequestDelete('left', $event)"
        @panel-focus="handlePanelFocus('left')"
      />

      <!-- 左侧分割条 -->
      <Splitter
        @drag="handleLeftSplitterDrag"
        @drag-start="onSplitterDragStart"
        @drag-end="onSplitterDragEnd"
      />

      <!-- 中间本地面板 -->
      <FilePanel
        ref="localPanelRef"
        panel-id="local"
        :title="t('panel.local')"
        :is-ftp="false"
        :is-connected="true"
        :current-path="localPath"
        :files="localFiles"
        :style="{ flex: 1 }"
        @navigate="navigateLocal"
        @refresh="refreshLocal"
        @upload="handleUpload('local', $event)"
        @download="handleDownload('local', $event)"
        @delete="handleDelete('local', $event)"
        @create-folder="handleCreateFolder('local')"
        @open="handleOpenFile"
        @drop-transfer="handleDropTransfer"
        @upload-to="handleUploadTo"
        @request-delete="handleRequestDelete('local', $event)"
        @panel-focus="handlePanelFocus('local')"
      />

      <!-- 右侧分割条 -->
      <Splitter
        @drag="handleRightSplitterDrag"
        @drag-start="onSplitterDragStart"
        @drag-end="onSplitterDragEnd"
      />

      <!-- 右侧 FTP 面板 -->
      <FilePanel
        ref="rightPanelRef"
        panel-id="right"
        :title="t('panel.rightFtp')"
        :is-ftp="true"
        :is-connected="rightConnected"
        :current-path="rightPath"
        :files="rightFiles"
        :style="{ width: panelWidths.right + 'px' }"
        @connect="showConnectDialog('right')"
        @disconnect="disconnectRight"
        @navigate="navigateRight"
        @refresh="refreshRight"
        @upload="handleUpload('right', $event)"
        @download="handleDownload('right', $event)"
        @delete="handleDelete('right', $event)"
        @create-folder="handleCreateFolder('right')"
        @drop-transfer="handleDropTransfer"
        @request-delete="handleRequestDelete('right', $event)"
        @panel-focus="handlePanelFocus('right')"
      />
    </main>

    <!-- 底部传输队列 -->
    <TransferProgress
      :tasks="transferTasks"
      @pause="pauseTransfer"
      @resume="resumeTransfer"
      @cancel="cancelTransfer"
      @clear="clearCompleted"
    />

    <!-- 连接对话框 -->
    <ConnectDialog
      v-if="showConnect"
      :panel="connectPanel"
      :servers="savedServers"
      :exclude-server-id="connectPanel === 'left' ? ftpStore.rightServerId : ftpStore.leftServerId"
      @connect="handleConnect"
      @saveServer="handleSaveServer"
      @close="showConnect = false"
    />

    <!-- 设置对话框 -->
    <SettingsDialog
      v-if="showSettings"
      :settings="settings"
      @save="saveSettings"
      @close="showSettings = false"
    />

    <!-- 下载确认对话框 -->
    <DownloadDialog
      v-if="showDownloadDialog"
      :source-path="downloadDialogData.sourcePath"
      :destination-path="downloadDialogData.destinationPath"
      :files="downloadDialogData.files"
      @confirm="confirmDownload"
      @cancel="showDownloadDialog = false"
    />

    <!-- 错误提示对话框 -->
    <ErrorDialog
      v-if="showErrorDialog"
      :title="errorDialogData.title"
      :message="errorDialogData.message"
      :detail="errorDialogData.detail"
      @close="showErrorDialog = false"
    />

    <!-- 删除确认对话框 -->
    <DeleteDialog
      v-if="showDeleteDialog"
      :files="deleteDialogData.files"
      @confirm="confirmDelete"
      @cancel="showDeleteDialog = false"
    />
  </div>
</template>

<script setup lang="ts">
import { ref, onMounted, computed } from 'vue'
import FilePanel from './components/FilePanel.vue'
import Splitter from './components/Splitter.vue'
import TransferProgress from './components/TransferProgress.vue'
import ConnectDialog from './components/ConnectDialog.vue'
import SettingsDialog from './components/SettingsDialog.vue'
import DownloadDialog from './components/DownloadDialog.vue'
import ErrorDialog from './components/ErrorDialog.vue'
import DeleteDialog from './components/DeleteDialog.vue'
import { useFtpStore } from './stores/ftpStore'
import { useTransferStore } from './stores/transferStore'
import { useI18n, setGlobalLocale } from './i18n'

interface ServerConfig {
  id?: string
  name?: string
  host: string
  port: number
  username: string
  password: string
  protocol: string
}

interface Settings {
  theme: string
  language: string
  showHiddenFiles: boolean
  confirmDelete: boolean
  maxConcurrentTransfers: number
}

const ftpStore = useFtpStore()
const transferStore = useTransferStore()
const { t } = useI18n()

// 状态
const showConnect = ref(false)
const connectPanel = ref<'left' | 'right'>('left')
const showSettings = ref(false)
const settings = ref<Settings>({
  theme: 'light',
  language: 'zh-CN',
  showHiddenFiles: false,
  confirmDelete: true,
  maxConcurrentTransfers: 3
})
const savedServers = ref<ServerConfig[]>([])

// 下载确认弹窗状态
const showDownloadDialog = ref(false)
const downloadDialogData = ref<{
  sourcePath: string
  destinationPath: string
  files: { name: string; path: string; isDirectory: boolean }[]
  panel: 'left' | 'right'
}>({
  sourcePath: '',
  destinationPath: '',
  files: [],
  panel: 'left'
})

// 错误提示弹窗状态
const showErrorDialog = ref(false)
const errorDialogData = ref({
  title: '',
  message: '',
  detail: ''
})

// 删除确认弹窗状态
const showDeleteDialog = ref(false)
const deleteDialogData = ref<{
  panel: string
  files: { name: string; path: string; isDirectory: boolean }[]
}>({
  panel: '',
  files: []
})

// 面板引用
const leftPanelRef = ref<InstanceType<typeof FilePanel> | null>(null)
const localPanelRef = ref<InstanceType<typeof FilePanel> | null>(null)
const rightPanelRef = ref<InstanceType<typeof FilePanel> | null>(null)

// 面板宽度
const panelWidths = ref({
  left: 320,
  right: 320
})
const MIN_PANEL_WIDTH = 200
const MAX_PANEL_WIDTH = 600
const isSplitterDragging = ref(false)

// 拖拽时的临时宽度（用于直接 DOM 操作）
let dragLeftWidth = 320
let dragRightWidth = 320
let leftPanelEl: HTMLElement | null = null
let rightPanelEl: HTMLElement | null = null

// 计算属性
const isDarkTheme = computed(() => settings.value.theme === 'dark')
const leftConnected = computed(() => ftpStore.leftConnected)
const rightConnected = computed(() => ftpStore.rightConnected)
const leftPath = computed(() => ftpStore.leftPath)
const rightPath = computed(() => ftpStore.rightPath)
const localPath = computed(() => ftpStore.localPath)
const leftFiles = computed(() => ftpStore.leftFiles)
const rightFiles = computed(() => ftpStore.rightFiles)
const localFiles = computed(() => ftpStore.localFiles)
const transferTasks = computed(() => transferStore.tasks)

// 方法
function toggleTheme() {
  settings.value.theme = isDarkTheme.value ? 'light' : 'dark'
  saveSettings(settings.value)
}

// 分割条拖拽处理 - 直接操作 DOM 提升性能
function handleLeftSplitterDrag(delta: number) {
  if (!leftPanelEl) return
  dragLeftWidth = Math.max(MIN_PANEL_WIDTH, Math.min(MAX_PANEL_WIDTH, dragLeftWidth + delta))
  leftPanelEl.style.width = dragLeftWidth + 'px'
}

function handleRightSplitterDrag(delta: number) {
  if (!rightPanelEl) return
  dragRightWidth = Math.max(MIN_PANEL_WIDTH, Math.min(MAX_PANEL_WIDTH, dragRightWidth - delta))
  rightPanelEl.style.width = dragRightWidth + 'px'
}

function onSplitterDragStart() {
  isSplitterDragging.value = true
  // 获取 DOM 元素引用
  leftPanelEl = leftPanelRef.value?.$el as HTMLElement || null
  rightPanelEl = rightPanelRef.value?.$el as HTMLElement || null
  // 初始化拖拽宽度
  dragLeftWidth = panelWidths.value.left
  dragRightWidth = panelWidths.value.right
}

function onSplitterDragEnd() {
  isSplitterDragging.value = false
  // 将最终宽度同步回 Vue 状态
  panelWidths.value = {
    left: dragLeftWidth,
    right: dragRightWidth
  }
  // 清理引用
  leftPanelEl = null
  rightPanelEl = null
}

function showConnectDialog(panel: 'left' | 'right') {
  connectPanel.value = panel
  showConnect.value = true
}

async function handleConnect(config: ServerConfig) {
  const panel = connectPanel.value
  const success = await ftpStore.connect(panel, config)

  if (success) {
    showConnect.value = false
  } else {
    // 连接失败，显示错误弹窗
    errorDialogData.value = {
      title: t('error.connectionFailed'),
      message: t('error.connectionFailedMessage', { host: config.host, port: config.port }),
      detail: t('error.connectionFailedDetail')
    }
    showErrorDialog.value = true
  }
}

async function handleSaveServer(config: ServerConfig) {
  if (window.bridge) {
    const bridge = window.bridge as { saveServer: (config: ServerConfig) => Promise<boolean> }
    await bridge.saveServer(config)
    // 刷新服务器列表
    const getServers = (window.bridge as { getServers: () => Promise<ServerConfig[]> }).getServers
    if (getServers) {
      savedServers.value = await getServers()
    }
  }
}

function disconnectLeft() {
  ftpStore.disconnect('left')
}

function disconnectRight() {
  ftpStore.disconnect('right')
}

async function navigateLeft(path: string) {
  await ftpStore.navigate('left', path)
}

async function navigateRight(path: string) {
  await ftpStore.navigate('right', path)
}

async function navigateLocal(path: string) {
  await ftpStore.navigate('local', path)
}

async function refreshLeft() {
  await ftpStore.refresh('left')
}

async function refreshRight() {
  await ftpStore.refresh('right')
}

async function refreshLocal() {
  await ftpStore.refresh('local')
}

function handleUpload(panel: string, files: string[]) {
  // 从本地上传到 FTP
  if (panel === 'left' || panel === 'right') {
    // 获取选中的本地文件完整路径
    const localFilePaths = files.map(fileName => {
      const file = localFiles.value.find(f => f.name === fileName)
      return file?.path || localPath.value + '/' + fileName
    })
    const remoteDir = panel === 'left' ? leftPath.value : rightPath.value
    transferStore.uploadFiles(panel as 'left' | 'right', localFilePaths, remoteDir)
  }
}

function handleDownload(panel: string, files: string[]) {
  // 从 FTP 下载到本地
  if (panel === 'left' || panel === 'right') {
    // 获取选中的远程文件完整信息（包括 isDirectory）
    const fileList = panel === 'left' ? leftFiles.value : rightFiles.value

    const fileItems = files
      .map(fileName => fileList.find(f => f.name === fileName))
      .filter(file => file !== undefined)
      .map(file => ({ name: file!.name, path: file!.path, isDirectory: file!.isDirectory }))

    if (fileItems.length === 0) return

    // 显示下载确认弹窗
    const sourcePath = panel === 'left' ? leftPath.value : rightPath.value
    downloadDialogData.value = {
      sourcePath,
      destinationPath: localPath.value,
      files: fileItems,
      panel: panel as 'left' | 'right'
    }
    showDownloadDialog.value = true
  }
}

async function handleDelete(panel: string, files: string[]) {
  await ftpStore.deleteFiles(panel, files)
}

// 请求删除（显示确认弹窗）
function handleRequestDelete(panel: string, files: { name: string; path: string; isDirectory: boolean }[]) {
  deleteDialogData.value = { panel, files }
  showDeleteDialog.value = true
}

// 确认删除
async function confirmDelete() {
  const { panel, files } = deleteDialogData.value
  const fileNames = files.map(f => f.name)
  await ftpStore.deleteFiles(panel, fileNames)
  showDeleteDialog.value = false
}

// 上传到指定服务器
function handleUploadTo(target: 'left' | 'right', files: string[]) {
  const localFilePaths = files.map(fileName => {
    const file = localFiles.value.find(f => f.name === fileName)
    return file?.path || localPath.value + '/' + fileName
  })
  const remoteDir = target === 'left' ? leftPath.value : rightPath.value
  transferStore.uploadFiles(target, localFilePaths, remoteDir)
}

// 面板焦点切换，清除其他面板选中和焦点
function handlePanelFocus(panel: string) {
  if (panel !== 'left' && leftPanelRef.value) {
    leftPanelRef.value.clearSelection()
    leftPanelRef.value.clearFocus()
  }
  if (panel !== 'local' && localPanelRef.value) {
    localPanelRef.value.clearSelection()
    localPanelRef.value.clearFocus()
  }
  if (panel !== 'right' && rightPanelRef.value) {
    rightPanelRef.value.clearSelection()
    rightPanelRef.value.clearFocus()
  }
}

async function handleCreateFolder(panel: string) {
  const name = prompt(t('common.folderNamePrompt'))
  if (name) {
    await ftpStore.createFolder(panel, name)
  }
}

function handleOpenFile(path: string) {
  ftpStore.openFile(path)
}

// 确认下载
function confirmDownload() {
  const { files, panel, destinationPath } = downloadDialogData.value
  // 从原始数据源获取 isDirectory，避免 Vue 响应式系统的问题
  const fileList = panel === 'left' ? leftFiles.value : rightFiles.value
  const fileItems = files.map(f => {
    // 从原始文件列表中查找，确保 isDirectory 正确
    const originalFile = fileList.find(item => item.path === f.path)
    const isDir = originalFile ? originalFile.isDirectory === true : f.isDirectory === true
    return { path: f.path, isDirectory: isDir }
  })
  transferStore.downloadFiles(panel, fileItems, destinationPath)
  showDownloadDialog.value = false
}

// 显示传输错误
function showTransferError(title: string, message: string, detail?: string) {
  errorDialogData.value = { title, message, detail: detail || '' }
  showErrorDialog.value = true
}

// 处理拖拽传输
interface DropTransferData {
  sourcePanel: string
  sourceIsFtp: boolean
  destPanel: string
  destIsFtp: boolean
  files: string[]
}

function handleDropTransfer(data: DropTransferData) {
  const { sourcePanel, sourceIsFtp, destPanel, destIsFtp, files } = data

  // 获取源文件列表
  let sourceFiles: { name: string; path: string; size: number; modified: string; isDirectory: boolean }[]

  if (sourcePanel === 'left') {
    sourceFiles = leftFiles.value
  } else if (sourcePanel === 'right') {
    sourceFiles = rightFiles.value
  } else {
    sourceFiles = localFiles.value
  }

  // 获取所有选中项的信息（包括文件和文件夹）
  const fileItems = files
    .map(fileName => sourceFiles.find(f => f.name === fileName))
    .filter(file => file !== undefined)
    .map(file => ({ path: file!.path, isDirectory: file!.isDirectory }))

  if (fileItems.length === 0) {
    console.warn('No files to transfer')
    return
  }

  // 获取目标路径
  let destPath: string
  if (destPanel === 'left') {
    destPath = leftPath.value
  } else if (destPanel === 'right') {
    destPath = rightPath.value
  } else {
    destPath = localPath.value
  }

  // 根据源和目标类型决定操作
  if (sourceIsFtp && !destIsFtp) {
    // FTP -> 本地：显示下载确认弹窗
    const sourcePath = sourcePanel === 'left' ? leftPath.value : rightPath.value
    const filesWithName = fileItems.map(f => {
      const file = sourceFiles.find(sf => sf.path === f.path)
      return { name: file?.name || f.path.split('/').pop() || '', path: f.path, isDirectory: f.isDirectory }
    })
    downloadDialogData.value = {
      sourcePath,
      destinationPath: destPath,
      files: filesWithName,
      panel: sourcePanel as 'left' | 'right'
    }
    showDownloadDialog.value = true
  } else if (!sourceIsFtp && destIsFtp) {
    // 本地 -> FTP：上传
    const localPaths = fileItems.map(f => f.path)
    transferStore.uploadFiles(destPanel as 'left' | 'right', localPaths, destPath)
  } else if (sourceIsFtp && destIsFtp && sourcePanel !== destPanel) {
    // FTP -> FTP：先下载到本地临时目录，再上传（暂不支持，提示用户）
    console.warn('FTP to FTP transfer not yet supported')
  }
}

function pauseTransfer(taskId: string) {
  transferStore.pause(taskId)
}

function resumeTransfer(taskId: string) {
  transferStore.resume(taskId)
}

function cancelTransfer(taskId: string) {
  transferStore.cancel(taskId)
}

function clearCompleted() {
  transferStore.clearCompleted()
}

async function saveSettings(newSettings: Settings) {
  settings.value = newSettings
  // 应用语言设置
  setGlobalLocale(newSettings.language)
  // 保存到后端
  if (window.bridge) {
    await (window.bridge as { saveSettings: (s: Settings) => Promise<boolean> }).saveSettings(newSettings)
  }
}

// 初始化
onMounted(async () => {
  // 禁用浏览器默认右键菜单
  document.addEventListener('contextmenu', (e) => {
    e.preventDefault()
  })

  await ftpStore.init()
  await transferStore.init()

  // 监听传输错误
  if (window.bridge) {
    const bridge = window.bridge as {
      getSettings: () => Promise<Settings>
      getServers: () => Promise<ServerConfig[]>
      transferError: { connect: (callback: (taskId: string, error: string) => void) => void }
      transferCompleted: { connect: (callback: (taskId: string, success: boolean) => void) => void }
    }

    // 监听传输失败
    bridge.transferError?.connect((taskId: string, error: string) => {
      const task = transferStore.tasks.find(t => t.id === taskId)
      const fileName = task?.fileName || 'unknown'
      const isUpload = task?.type === 'upload'
      const title = isUpload ? t('error.uploadFailed') : t('error.downloadFailed')
      const action = isUpload ? t('error.uploadFailed') : t('error.downloadFailed')
      const message = t('error.fileFailed', { name: fileName, action })
      showTransferError(title, message, error)
    })

    // 监听传输完成，刷新对应目录
    bridge.transferCompleted?.connect((taskId: string, success: boolean) => {
      if (success) {
        const task = transferStore.tasks.find(t => t.id === taskId)
        if (task) {
          if (task.type === 'download' && task.destPanel === 'local') {
            // 下载完成，设置定位文件并刷新本地目录
            const fileName = task.fileName
            ftpStore.pendingScrollToFile = { panel: 'local', fileName }
            ftpStore.refresh('local')
          } else if (task.type === 'upload') {
            // 上传完成，设置定位文件并刷新目标 FTP 目录
            const fileName = task.fileName
            if (task.destPanel === 'left') {
              ftpStore.pendingScrollToFile = { panel: 'left', fileName }
              ftpStore.refresh('left')
            } else if (task.destPanel === 'right') {
              ftpStore.pendingScrollToFile = { panel: 'right', fileName }
              ftpStore.refresh('right')
            }
          }
        }
      }
    })

    // 加载设置
    settings.value = await bridge.getSettings()
    // 应用语言设置
    setGlobalLocale(settings.value.language)
    savedServers.value = await bridge.getServers()
  }
})
</script>

<style lang="scss">
.app {
  display: flex;
  flex-direction: column;
  height: 100vh;
  background: var(--bg-primary);
  color: var(--text-primary);
}

.title-bar {
  height: 48px;
  background: var(--accent-color);
  border-bottom: 1px solid var(--border-color);
  -webkit-app-region: drag;

  &-content {
    display: flex;
    align-items: center;
    justify-content: space-between;
    height: 100%;
    padding: 0 16px;
  }

  &-actions {
    display: flex;
    gap: 8px;
    -webkit-app-region: no-drag;
  }
}

.app-title {
  font-size: 16px;
  font-weight: 600;
  margin: 0;
  color: white;
}

.icon-btn {
  width: 32px;
  height: 32px;
  border: none;
  border-radius: 6px;
  background: transparent;
  cursor: pointer;
  display: flex;
  align-items: center;
  justify-content: center;
  transition: background 0.2s;

  &:hover {
    background: rgba(255, 255, 255, 0.2);
  }
}

.main-content {
  flex: 1;
  display: flex;
  background: var(--border-color);
  overflow: hidden;

  &.is-resizing {
    // 拖拽时禁用所有 transition 和动画
    * {
      transition: none !important;
      animation: none !important;
    }

    // 禁用面板内的鼠标事件，防止触发重绘
    .file-panel {
      pointer-events: none;
      will-change: width;
      contain: layout style;
    }
  }
}
</style>
