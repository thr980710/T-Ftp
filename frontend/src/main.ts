import { createApp } from 'vue'
import { createPinia } from 'pinia'
import App from './App.vue'
import './styles/main.scss'

// 等待 QWebChannel 初始化
declare global {
  interface Window {
    qt: {
      webChannelTransport: unknown
    }
    QWebChannel: new (
      transport: unknown,
      callback: (channel: { objects: { bridge: unknown } }) => void
    ) => void
    bridge: unknown
  }
}

const app = createApp(App)
const pinia = createPinia()

app.use(pinia)

// 初始化 QWebChannel
function initWebChannel(): Promise<void> {
  return new Promise((resolve) => {
    if (typeof window.QWebChannel !== 'undefined' && window.qt?.webChannelTransport) {
      new window.QWebChannel(window.qt.webChannelTransport, (channel) => {
        window.bridge = channel.objects.bridge
        resolve()
      })
    } else {
      // 开发模式 - 使用 mock bridge
      console.warn('QWebChannel not available, using mock bridge')
      window.bridge = createMockBridge()
      resolve()
    }
  })
}

// Mock bridge for development
function createMockBridge() {
  return {
    // FTP Left
    connectLeft: () => Promise.resolve(true),
    disconnectLeft: () => {},
    listDirectoryLeft: () => Promise.resolve([]),
    changeDirectoryLeft: () => Promise.resolve(true),
    isConnectedLeft: () => false,
    getCurrentPathLeft: () => '/',

    // FTP Right
    connectRight: () => Promise.resolve(true),
    disconnectRight: () => {},
    listDirectoryRight: () => Promise.resolve([]),
    changeDirectoryRight: () => Promise.resolve(true),
    isConnectedRight: () => false,
    getCurrentPathRight: () => '/',

    // Local
    listLocalDirectory: () => Promise.resolve([
      { name: 'Documents', isDirectory: true, size: 0, modified: '2024-01-01' },
      { name: 'Downloads', isDirectory: true, size: 0, modified: '2024-01-01' },
      { name: 'test.txt', isDirectory: false, size: 1024, modified: '2024-01-01' }
    ]),
    changeLocalDirectory: () => Promise.resolve(true),
    getLocalCurrentPath: () => 'C:/Users',
    getHomeDirectory: () => 'C:/Users',
    getDrives: () => Promise.resolve([
      { name: 'C:', path: 'C:/', totalSize: 500000000000, freeSize: 200000000000 }
    ]),

    // Transfer
    getTransferTasks: () => Promise.resolve([]),
    uploadToLeft: () => 'task-1',
    uploadToRight: () => 'task-2',
    downloadFromLeft: () => 'task-3',
    downloadFromRight: () => 'task-4',

    // Config
    getServers: () => Promise.resolve([]),
    saveServer: () => Promise.resolve(true),
    deleteServer: () => Promise.resolve(true),
    getSettings: () => Promise.resolve({ theme: 'light' }),
    saveSettings: () => Promise.resolve(true),

    // Signals (mock)
    leftConnectionChanged: { connect: () => {} },
    rightConnectionChanged: { connect: () => {} },
    leftPathChanged: { connect: () => {} },
    rightPathChanged: { connect: () => {} },
    localPathChanged: { connect: () => {} },
    transferProgress: { connect: () => {} },
    transferCompleted: { connect: () => {} }
  }
}

initWebChannel().then(() => {
  app.mount('#app')
})
