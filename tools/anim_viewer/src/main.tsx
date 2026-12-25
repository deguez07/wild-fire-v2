import { createRoot } from 'react-dom/client';
import { App } from './App';
import './styles.css';

// For dev/review.mjs.
if (new URLSearchParams(location.search).has('capture')) await import(/* @vite-ignore */ new URL('/dev/capture.mjs', location.origin).href);

// No StrictMode: it mounts twice in development, and the emulator can only be
// started once per page.
createRoot(document.getElementById('root')!).render(<App />);
