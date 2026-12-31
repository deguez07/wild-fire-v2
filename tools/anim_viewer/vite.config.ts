import react from '@vitejs/plugin-react';
import { fileURLToPath } from 'node:url';
import { defineConfig } from 'vite';
import { timingsFile } from './timings-file';

// The emulator runs on its own thread, which browsers only allow on pages
// served with these two headers.
const headers = {
  'Cross-Origin-Opener-Policy': 'same-origin',
  'Cross-Origin-Embedder-Policy': 'require-corp',
};

export default defineConfig({
  plugins: [react(), timingsFile(fileURLToPath(new URL('./timings.json', import.meta.url)))],
  appType: 'mpa', // a missing ROM must be a 404, not index.html
  server: {
    port: 5178,
    strictPort: true,
    headers,
    // Saving a time or building the ROM must not reload the page.
    watch: { ignored: ['**/timings.json*', '**/build/**'] },
  },
  // It loads its own .wasm and worker by relative URL, so it can't be bundled.
  optimizeDeps: { exclude: ['@thenick775/mgba-wasm'] },
});
