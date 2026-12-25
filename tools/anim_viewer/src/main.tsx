import { createRoot } from 'react-dom/client';
import { App } from './App';
import './styles.css';

// No StrictMode: it mounts twice in development, and the emulator can only be
// started once per page.
createRoot(document.getElementById('root')!).render(<App />);
