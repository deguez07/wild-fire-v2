// Loaded by main.tsx when the address has ?capture. Makes the browser keep the game's
// last picture, so that dev/review.mjs can read it at any time and any speed.
const original = HTMLCanvasElement.prototype.getContext;
HTMLCanvasElement.prototype.getContext = function (type, attributes) {
  return original.call(this, type, type.startsWith('webgl') ? { ...attributes, preserveDrawingBuffer: true } : attributes);
};
