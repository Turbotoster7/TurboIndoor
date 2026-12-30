import { readFileSync, writeFileSync } from 'node:fs'
import { gzipSync } from 'node:zlib'
import { defineConfig } from 'vite'
import react from '@vitejs/plugin-react'
import { viteSingleFile } from 'vite-plugin-singlefile'

// npm run dev with the real board:  $env:BOARD='http://192.168.x.x'; npm run dev
const board = process.env.BOARD

// dist/index.html.gz goes into the firmware (see main/CMakeLists.txt)
const gzip = {
  name: 'gzip',
  apply: 'build' as const,
  closeBundle() { writeFileSync('dist/index.html.gz', gzipSync(readFileSync('dist/index.html'), { level: 9 })) },
}

export default defineConfig({
  plugins: [react(), viteSingleFile(), gzip],
  server: board ? { proxy: { '/api': board } } : {},
  build: { target: 'es2020' },
})
