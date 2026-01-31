import { defineStore } from 'pinia'
import { ref } from 'vue'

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

interface Bridge {
  getTransferTasks: () => Promise<TransferTask[]>
  uploadToLeft: (localPath: string, remotePath: string) => string
  uploadToRight: (localPath: string, remotePath: string) => string
  downloadFromLeft: (remotePath: string, localPath: string, isDirectory?: boolean) => string
  downloadFromRight: (remotePath: string, localPath: string, isDirectory?: boolean) => string
  pauseTransfer: (taskId: string) => Promise<boolean>
  resumeTransfer: (taskId: string) => Promise<boolean>
  cancelTransfer: (taskId: string) => Promise<boolean>
  clearCompletedTransfers: () => void
  transferProgress: { connect: (callback: (taskId: string, progress: number, current: number, total: number) => void) => void }
  transferStatusChanged: { connect: (callback: (taskId: string, status: string) => void) => void }
  transferCompleted: { connect: (callback: (taskId: string, success: boolean) => void) => void }
  transferAdded: { connect: (callback: (task: TransferTask) => void) => void }
  transferError: { connect: (callback: (taskId: string, error: string) => void) => void }
}

export const useTransferStore = defineStore('transfer', () => {
  const tasks = ref<TransferTask[]>([])

  function getBridge(): Bridge {
    return window.bridge as Bridge
  }

  async function init() {
    const bridge = getBridge()

    // 加载现有任务
    tasks.value = await bridge.getTransferTasks()

    // 连接信号
    bridge.transferProgress?.connect((taskId: string, progress: number, current: number, total: number) => {
      const task = tasks.value.find(t => t.id === taskId)
      if (task) {
        task.progress = progress
        task.transferredSize = current
        task.totalSize = total
        task.status = 'inProgress'
      }
    })

    bridge.transferStatusChanged?.connect((taskId: string, status: string) => {
      const task = tasks.value.find(t => t.id === taskId)
      if (task) {
        task.status = status as TransferTask['status']
      }
    })

    bridge.transferCompleted?.connect((taskId: string, success: boolean) => {
      const task = tasks.value.find(t => t.id === taskId)
      if (task) {
        task.status = success ? 'completed' : 'failed'
        task.progress = success ? 100 : task.progress
      }
    })

    bridge.transferAdded?.connect((task: TransferTask) => {
      // 检查是否已存在
      if (!tasks.value.find(t => t.id === task.id)) {
        tasks.value.push(task)
      }
    })

    bridge.transferError?.connect((taskId: string, error: string) => {
      const task = tasks.value.find(t => t.id === taskId)
      if (task) {
        task.errorMessage = error
        task.status = 'failed'
      }
    })
  }

  // 下载文件：从 FTP 到本地
  interface FileItem {
    path: string
    isDirectory: boolean
  }

  function downloadFiles(ftpPanel: 'left' | 'right', files: FileItem[], localDir: string) {
    const bridge = getBridge()

    for (const file of files) {
      const fileName = file.path.split('/').pop() || file.path
      const localPath = localDir.endsWith('/') || localDir.endsWith('\\')
        ? localDir + fileName
        : localDir + '/' + fileName

      // 确保 isDirectory 是严格的 boolean 类型
      // Qt WebChannel 可能对非严格 boolean 值处理不正确
      const isDir = file.isDirectory === true

      // 只调用后端，不在前端添加任务
      // 后端会通过 transferAdded 信号添加任务
      if (ftpPanel === 'left') {
        bridge.downloadFromLeft(file.path, localPath, isDir)
      } else {
        bridge.downloadFromRight(file.path, localPath, isDir)
      }
    }
  }

  // 上传文件：从本地到 FTP
  function uploadFiles(ftpPanel: 'left' | 'right', localPaths: string[], remoteDir: string) {
    const bridge = getBridge()

    for (const localPath of localPaths) {
      const fileName = localPath.split('/').pop()?.split('\\').pop() || localPath
      const remotePath = remoteDir.endsWith('/')
        ? remoteDir + fileName
        : remoteDir + '/' + fileName

      // 只调用后端，不在前端添加任务
      // 后端会通过 transferAdded 信号添加任务
      if (ftpPanel === 'left') {
        bridge.uploadToLeft(localPath, remotePath)
      } else {
        bridge.uploadToRight(localPath, remotePath)
      }
    }
  }

  // 保留旧的 API 以兼容
  function addUploadTasks(panel: string, files: string[]) {
    uploadFiles(panel as 'left' | 'right', files, '/')
  }

  function addDownloadTasks(panel: string, files: { path: string; isDirectory: boolean }[]) {
    downloadFiles(panel as 'left' | 'right', files, '')
  }

  async function pause(taskId: string) {
    const bridge = getBridge()
    await bridge.pauseTransfer(taskId)
  }

  async function resume(taskId: string) {
    const bridge = getBridge()
    await bridge.resumeTransfer(taskId)
  }

  async function cancel(taskId: string) {
    const bridge = getBridge()
    await bridge.cancelTransfer(taskId)
    tasks.value = tasks.value.filter(t => t.id !== taskId)
  }

  function clearCompleted() {
    const bridge = getBridge()
    bridge.clearCompletedTransfers()
    tasks.value = tasks.value.filter(t =>
      t.status !== 'completed' && t.status !== 'failed' && t.status !== 'cancelled'
    )
  }

  return {
    tasks,
    init,
    downloadFiles,
    uploadFiles,
    addUploadTasks,
    addDownloadTasks,
    pause,
    resume,
    cancel,
    clearCompleted
  }
})
