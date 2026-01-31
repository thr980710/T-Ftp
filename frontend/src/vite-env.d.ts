/// <reference types="vite/client" />

declare module '*.vue' {
  import type { DefineComponent } from 'vue'
  const component: DefineComponent<{}, {}, any>
  export default component
}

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

interface Bridge {
  // FTP 操作
  connect: (panel: string, config: ServerConfig) => Promise<boolean>
  disconnect: (panel: string) => void
  listDirectory: (panel: string, path: string) => Promise<any[]>

  // 配置管理
  getSettings: () => Promise<Settings>
  saveSettings: (settings: Settings) => Promise<boolean>
  getServers: () => Promise<ServerConfig[]>
  saveServer: (config: ServerConfig) => Promise<boolean>
  deleteServer: (id: string) => Promise<boolean>

  // 传输操作
  downloadFile: (panel: string, remotePath: string, localPath: string) => void
  uploadFile: (panel: string, localPath: string, remotePath: string) => void

  // 信号
  transferProgress: { connect: (callback: (taskId: string, current: number, total: number) => void) => void }
  transferError: { connect: (callback: (taskId: string, error: string) => void) => void }
}

declare global {
  interface Window {
    bridge?: Bridge
  }
}
