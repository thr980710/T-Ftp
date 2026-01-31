<template>
  <div class="dialog-overlay" @click.self="$emit('close')">
    <div class="dialog">
      <div class="dialog-header">
        <h2>{{ t('connect.title') }}</h2>
        <button class="close-btn" @click="$emit('close')">✕</button>
      </div>

      <div class="dialog-body">
        <!-- 快速选择已保存的服务器 -->
        <div class="section" v-if="availableServers.length > 0">
          <h3>{{ t('connect.quickSelect') }}</h3>
          <div class="form-group">
            <select v-model="selectedServerId" @change="onServerSelect" class="server-select">
              <option value="">{{ t('connect.selectSaved') }}</option>
              <option v-for="server in availableServers" :key="server.id" :value="server.id">
                {{ server.name || server.host }} ({{ server.protocol }}://{{ server.host }}:{{ server.port }})
              </option>
            </select>
          </div>
        </div>

        <!-- 快速连接 -->
        <div class="section">
          <h3>{{ t('connect.connectionInfo') }}</h3>
          <div class="form-grid">
            <div class="form-group">
              <label>{{ t('connect.protocol') }}</label>
              <select v-model="form.protocol">
                <option value="ftp">FTP</option>
                <option value="ftps">FTPS</option>
                <option value="sftp">SFTP</option>
              </select>
            </div>
            <div class="form-group">
              <label>{{ t('connect.host') }}</label>
              <input type="text" v-model="form.host" placeholder="ftp.example.com" />
            </div>
            <div class="form-group">
              <label>{{ t('connect.port') }}</label>
              <input type="number" v-model.number="form.port" />
            </div>
            <div class="form-group">
              <label>{{ t('connect.username') }}</label>
              <input type="text" v-model="form.username" placeholder="anonymous" />
            </div>
            <div class="form-group">
              <label>{{ t('connect.password') }}</label>
              <input type="password" v-model="form.password" />
            </div>
            <div class="form-group" v-if="!selectedServerId">
              <label>{{ t('connect.serverName') }}</label>
              <input type="text" v-model="form.name" :placeholder="t('connect.serverNamePlaceholder')" />
            </div>
          </div>
          <div class="form-actions">
            <label class="checkbox" v-if="!selectedServerId">
              <input type="checkbox" v-model="saveServer" />
              <span>{{ t('connect.saveServer') }}</span>
            </label>
            <div v-else></div>
            <div class="btn-group">
              <button class="btn btn-secondary" @click="$emit('close')">{{ t('connect.cancel') }}</button>
              <button class="btn btn-primary" @click="connect" :disabled="!isValid">{{ t('connect.connectBtn') }}</button>
            </div>
          </div>
        </div>

        <!-- 已保存的服务器列表 -->
        <div class="section" v-if="availableServers.length > 0">
          <h3>{{ t('connect.savedServers') }}</h3>
          <div class="server-list">
            <div
              v-for="server in availableServers"
              :key="server.id"
              class="server-item"
              :class="{ active: selectedServerId === server.id }"
              @click="selectServer(server)"
              @dblclick="connectToServer(server)"
            >
              <div class="server-icon">🖥️</div>
              <div class="server-info">
                <div class="server-name">{{ server.name || server.host }}</div>
                <div class="server-meta">{{ server.protocol }}://{{ server.host }}:{{ server.port }}</div>
              </div>
              <button class="icon-btn" @click.stop="deleteServer(server)" title="删除">🗑️</button>
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<script setup lang="ts">
import { ref, computed, watch } from 'vue'
import { useI18n } from '../i18n'

const { t } = useI18n()

interface ServerConfig {
  id?: string
  name?: string
  host: string
  port: number
  username: string
  password: string
  protocol: string
}

const props = defineProps<{
  panel: 'left' | 'right'
  servers: ServerConfig[]
  excludeServerId?: string | null
}>()

const emit = defineEmits<{
  connect: [config: ServerConfig]
  close: []
  saveServer: [config: ServerConfig]
}>()

// 过滤掉已被另一面板连接的服务器
const availableServers = computed(() => {
  if (!props.excludeServerId) {
    return props.servers
  }
  return props.servers.filter(s => s.id !== props.excludeServerId)
})

const form = ref<ServerConfig>({
  host: '',
  port: 21,
  username: '',
  password: '',
  protocol: 'ftp'
})

const saveServer = ref(false)
const selectedServerId = ref('')

const isValid = computed(() => {
  return form.value.host.trim() !== ''
})

watch(() => form.value.protocol, (protocol) => {
  if (protocol === 'sftp') {
    form.value.port = 22
  } else {
    form.value.port = 21
  }
})

function onServerSelect() {
  const server = availableServers.value.find(s => s.id === selectedServerId.value)
  if (server) {
    form.value = { ...server }
  }
}

function selectServer(server: ServerConfig) {
  selectedServerId.value = server.id || ''
  form.value = { ...server }
}

function connectToServer(server: ServerConfig) {
  emit('connect', server)
}

async function connect() {
  if (!isValid.value) return

  // 如果勾选了保存服务器，先保存
  if (saveServer.value && !selectedServerId.value) {
    emit('saveServer', { ...form.value })
  }

  emit('connect', { ...form.value })
}

async function deleteServer(server: ServerConfig) {
  const serverName = server.name || server.host
  if (confirm(t('connect.deleteConfirm', { name: serverName }))) {
    if (window.bridge && server.id) {
      await (window.bridge as { deleteServer: (id: string) => Promise<boolean> }).deleteServer(server.id)
      // 如果删除的是当前选中的服务器，清空选择
      if (selectedServerId.value === server.id) {
        selectedServerId.value = ''
      }
    }
  }
}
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

  &:hover {
    background: var(--hover-bg);
  }
}

.dialog-body {
  padding: 20px;
  overflow-y: auto;
}

.section {
  margin-bottom: 24px;

  &:last-child {
    margin-bottom: 0;
  }

  h3 {
    font-size: 14px;
    font-weight: 600;
    color: var(--text-secondary);
    margin-bottom: 12px;
  }
}

.form-grid {
  display: grid;
  grid-template-columns: repeat(2, 1fr);
  gap: 12px;
}

.form-group {
  display: flex;
  flex-direction: column;
  gap: 4px;

  label {
    font-size: 12px;
    color: var(--text-secondary);
  }

  input,
  select {
    height: 36px;
  }
}

.form-actions {
  display: flex;
  align-items: center;
  justify-content: space-between;
  margin-top: 16px;
}

.checkbox {
  display: flex;
  align-items: center;
  gap: 8px;
  cursor: pointer;
  font-size: 14px;

  input {
    width: 16px;
    height: 16px;
  }
}

.btn-group {
  display: flex;
  gap: 8px;
}

.server-list {
  display: flex;
  flex-direction: column;
  gap: 8px;
}

.server-item {
  display: flex;
  align-items: center;
  gap: 12px;
  padding: 12px;
  border-radius: var(--radius-md);
  background: var(--bg-tertiary);
  cursor: pointer;
  transition: background 0.15s, border-color 0.15s;
  border: 2px solid transparent;

  &:hover {
    background: var(--hover-bg);
  }

  &.active {
    border-color: var(--primary-color);
    background: var(--hover-bg);
  }
}

.server-select {
  width: 100%;
  height: 40px;
  font-size: 14px;
}

.server-icon {
  font-size: 24px;
}

.server-info {
  flex: 1;
}

.server-name {
  font-weight: 500;
}

.server-meta {
  font-size: 12px;
  color: var(--text-secondary);
}
</style>
