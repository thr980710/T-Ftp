import { defineStore } from 'pinia'
import { ref } from 'vue'

interface FileItem {
  name: string
  path: string
  size: number
  modified: string
  isDirectory: boolean
}

interface ServerConfig {
  id?: string
  host: string
  port: number
  username: string
  password: string
  protocol: string
}

interface Bridge {
  // FTP Left
  connectLeft: (host: string, port: number, username: string, password: string, protocol: string) => Promise<boolean>
  disconnectLeft: () => void
  listDirectoryLeft: (path: string) => Promise<FileItem[]>
  changeDirectoryLeft: (path: string) => Promise<boolean>
  getCurrentPathLeft: () => Promise<string>
  isConnectedLeft: () => boolean
  createDirectoryLeft: (name: string) => Promise<boolean>
  deleteFileLeft: (path: string) => Promise<boolean>
  deleteDirectoryLeft: (path: string) => Promise<boolean>

  // FTP Right
  connectRight: (host: string, port: number, username: string, password: string, protocol: string) => Promise<boolean>
  disconnectRight: () => void
  listDirectoryRight: (path: string) => Promise<FileItem[]>
  changeDirectoryRight: (path: string) => Promise<boolean>
  getCurrentPathRight: () => Promise<string>
  isConnectedRight: () => boolean
  createDirectoryRight: (name: string) => Promise<boolean>
  deleteFileRight: (path: string) => Promise<boolean>
  deleteDirectoryRight: (path: string) => Promise<boolean>

  // Local
  listLocalDirectory: (path: string) => Promise<FileItem[]>
  changeLocalDirectory: (path: string) => Promise<boolean>
  getLocalCurrentPath: () => Promise<string>
  getHomeDirectory: () => Promise<string>
  createLocalDirectory: (name: string) => Promise<boolean>
  deleteLocalFile: (path: string) => Promise<boolean>
  deleteLocalDirectory: (path: string) => Promise<boolean>
  openLocalFile: (path: string) => Promise<boolean>

  // Signals
  leftConnectionChanged: { connect: (callback: (connected: boolean) => void) => void }
  rightConnectionChanged: { connect: (callback: (connected: boolean) => void) => void }
  leftPathChanged: { connect: (callback: (path: string) => void) => void }
  rightPathChanged: { connect: (callback: (path: string) => void) => void }
  localPathChanged: { connect: (callback: (path: string) => void) => void }
}

export const useFtpStore = defineStore('ftp', () => {
  // 状态
  const leftConnected = ref(false)
  const rightConnected = ref(false)
  const leftPath = ref('/')
  const rightPath = ref('/')
  const localPath = ref('')
  const leftFiles = ref<FileItem[]>([])
  const rightFiles = ref<FileItem[]>([])
  const localFiles = ref<FileItem[]>([])

  // 当前连接的服务器 ID
  const leftServerId = ref<string | null>(null)
  const rightServerId = ref<string | null>(null)

  // 下载完成后需要定位的文件
  const pendingScrollToFile = ref<{ panel: string; fileName: string } | null>(null)

  // 获取 bridge
  function getBridge(): Bridge {
    return window.bridge as Bridge
  }

  // 初始化
  async function init() {
    const bridge = getBridge()

    // 连接信号
    bridge.leftConnectionChanged?.connect((connected: boolean) => {
      leftConnected.value = connected
    })
    bridge.rightConnectionChanged?.connect((connected: boolean) => {
      rightConnected.value = connected
    })
    bridge.leftPathChanged?.connect((path: string) => {
      leftPath.value = path
    })
    bridge.rightPathChanged?.connect((path: string) => {
      rightPath.value = path
    })
    bridge.localPathChanged?.connect((path: string) => {
      localPath.value = path
    })

    // 初始化本地文件
    localPath.value = await bridge.getHomeDirectory()
    await refresh('local')
  }

  // 连接 FTP
  async function connect(panel: 'left' | 'right', config: ServerConfig) {
    const bridge = getBridge()
    const { host, port, username, password, protocol, id } = config

    let success = false
    if (panel === 'left') {
      success = await bridge.connectLeft(host, port, username, password, protocol)
      if (success) {
        leftConnected.value = true
        leftServerId.value = id || null
        leftPath.value = await bridge.getCurrentPathLeft()
        await refresh('left')
      }
    } else {
      success = await bridge.connectRight(host, port, username, password, protocol)
      if (success) {
        rightConnected.value = true
        rightServerId.value = id || null
        rightPath.value = await bridge.getCurrentPathRight()
        await refresh('right')
      }
    }

    return success
  }

  // 断开连接
  function disconnect(panel: 'left' | 'right') {
    const bridge = getBridge()
    if (panel === 'left') {
      bridge.disconnectLeft()
      leftConnected.value = false
      leftServerId.value = null
      leftFiles.value = []
      leftPath.value = '/'
    } else {
      bridge.disconnectRight()
      rightConnected.value = false
      rightServerId.value = null
      rightFiles.value = []
      rightPath.value = '/'
    }
  }

  // 导航
  async function navigate(panel: 'left' | 'right' | 'local', path: string) {
    const bridge = getBridge()

    if (panel === 'left') {
      await bridge.changeDirectoryLeft(path)
      leftPath.value = await bridge.getCurrentPathLeft()
      await refresh('left')
    } else if (panel === 'right') {
      await bridge.changeDirectoryRight(path)
      rightPath.value = await bridge.getCurrentPathRight()
      await refresh('right')
    } else {
      await bridge.changeLocalDirectory(path)
      localPath.value = await bridge.getLocalCurrentPath()
      await refresh('local')
    }
  }

  // 刷新
  async function refresh(panel: 'left' | 'right' | 'local') {
    const bridge = getBridge()

    if (panel === 'left' && leftConnected.value) {
      const rawFiles = await bridge.listDirectoryLeft(leftPath.value)
      // 确保 isDirectory 是布尔值（Qt WebChannel 可能传递不同类型）
      leftFiles.value = rawFiles.map((f: FileItem) => ({
        ...f,
        isDirectory: Boolean(f.isDirectory)
      }))
    } else if (panel === 'right' && rightConnected.value) {
      const rawFiles = await bridge.listDirectoryRight(rightPath.value)
      rightFiles.value = rawFiles.map((f: FileItem) => ({
        ...f,
        isDirectory: Boolean(f.isDirectory)
      }))
    } else if (panel === 'local') {
      localFiles.value = await bridge.listLocalDirectory(localPath.value)
    }
  }

  // 创建文件夹
  async function createFolder(panel: string, name: string) {
    const bridge = getBridge()

    if (panel === 'left') {
      await bridge.createDirectoryLeft(name)
    } else if (panel === 'right') {
      await bridge.createDirectoryRight(name)
    } else {
      await bridge.createLocalDirectory(name)
    }

    await refresh(panel as 'left' | 'right' | 'local')
  }

  // 删除文件
  async function deleteFiles(panel: string, files: string[]) {
    const bridge = getBridge()

    for (const file of files) {
      const fileItem = (panel === 'left' ? leftFiles : panel === 'right' ? rightFiles : localFiles)
        .value.find(f => f.name === file)

      if (!fileItem) continue

      if (panel === 'left') {
        if (fileItem.isDirectory) {
          await bridge.deleteDirectoryLeft(fileItem.path)
        } else {
          await bridge.deleteFileLeft(fileItem.path)
        }
      } else if (panel === 'right') {
        if (fileItem.isDirectory) {
          await bridge.deleteDirectoryRight(fileItem.path)
        } else {
          await bridge.deleteFileRight(fileItem.path)
        }
      } else {
        if (fileItem.isDirectory) {
          await bridge.deleteLocalDirectory(fileItem.path)
        } else {
          await bridge.deleteLocalFile(fileItem.path)
        }
      }
    }

    await refresh(panel as 'left' | 'right' | 'local')
  }

  // 打开文件
  function openFile(path: string) {
    const bridge = getBridge()
    bridge.openLocalFile(path)
  }

  return {
    leftConnected,
    rightConnected,
    leftServerId,
    rightServerId,
    leftPath,
    rightPath,
    localPath,
    leftFiles,
    rightFiles,
    localFiles,
    pendingScrollToFile,
    init,
    connect,
    disconnect,
    navigate,
    refresh,
    createFolder,
    deleteFiles,
    openFile
  }
})
