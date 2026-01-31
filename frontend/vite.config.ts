import { defineConfig } from 'vite'
import vue from '@vitejs/plugin-vue'
import { resolve } from 'path'
import { copyFileSync, existsSync } from 'fs'

export default defineConfig({
  plugins: [
    vue(),
    {
      name: 'copy-qwebchannel',
      closeBundle() {
        const src = resolve(__dirname, 'public/qwebchannel.js')
        const dest = resolve(__dirname, '../resources/frontend/qwebchannel.js')
        if (existsSync(src)) {
          copyFileSync(src, dest)
          console.log('Copied qwebchannel.js to resources/frontend/')
        }
      }
    }
  ],
  resolve: {
    alias: {
      '@': resolve(__dirname, 'src')
    }
  },
  base: './',
  build: {
    outDir: '../resources/frontend',
    emptyOutDir: true,
    rollupOptions: {
      output: {
        // 使用固定文件名，避免每次构建后需要更新 resources.qrc
        entryFileNames: 'assets/index.js',
        chunkFileNames: 'assets/[name].js',
        assetFileNames: 'assets/[name][extname]',
        manualChunks: {
          vue: ['vue', 'pinia']
        }
      }
    }
  },
  server: {
    port: 5173,
    host: true
  }
})
