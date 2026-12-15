// mando.js - Carga el firmware (mando.wasm) y hace de hardware alrededor:
// mueve los pines al usar ratón, teclado o pantalla táctil y pinta la OLED en el canvas.

const PIN = { prev: 39, play: 34, next: 37, clk: 18, dt: 36, sw: 40, led: 15 };   // igual que config.h

const canvas = document.getElementById('oled');
const ctx = canvas.getContext('2d');
const imagen = ctx.createImageData(128, 128);
const COLOR = [102, 255, 255];

let wasm = null;
let memoria = null;
let simMs = 0;

const wasi = {
  fd_write(fd, iovs, n, pEscritos) { // printf() del firmware
    const dv = new DataView(memoria.buffer);
    let texto = '', total = 0;
    for (let i = 0; i < n; i++) {
      const p = dv.getUint32(iovs + i * 8, true), len = dv.getUint32(iovs + i * 8 + 4, true);
      texto += new TextDecoder().decode(new Uint8Array(memoria.buffer, p, len));
      total += len;
    }
    console.log('[firmware]', texto);
    dv.setUint32(pEscritos, total, true);
    return 0;
  },
  fd_close() { return 0; },
  fd_seek() { return 70; },
};

// Funciones de JS que llama el firmware
const env = {
  js_proyecto(i) { abrirPanelProyecto(i); },
};

async function arrancar() {
  const { instance } = await WebAssembly.instantiateStreaming(
    fetch('mando.wasm'), { env, wasi_snapshot_preview1: wasi });
  wasm = instance.exports;
  memoria = wasm.memory;
  wasm._initialize();
  wasm.web_tiempo(0);
  wasm.web_setup();
  requestAnimationFrame(bucle);
}

// loop() se ejecuta una vez por milisegundo simulado (como con delay(1) en el ESP32)
// y la pantalla se dibuja una vez por fotograma del navegador.
const colaPines = [];
let ultimoReal = performance.now();

function bucle(ahora) {
  const pasos = Math.min(100, Math.round(ahora - ultimoReal));
  ultimoReal += pasos;
  if ((ahora - ultimoReal) > 100) {
    ultimoReal = ahora;   // en segundo plano se descarta el tiempo perdido
  }

  for (let i = 0; i < pasos; i++) {
    simMs++;
    wasm.web_tiempo(simMs);
    while (colaPines.length && colaPines[0].t <= simMs) {
      const e = colaPines.shift();
      wasm.web_pin(e.pin, e.nivel);
    }
    wasm.web_loop();
  }

  wasm.web_fotograma();
  pintarOled();
  document.getElementById('led').classList.toggle('on', wasm.web_salida(PIN.led) === 1);
  requestAnimationFrame(bucle);
}

// El buffer de U8g2 son 16 franjas de 128 bytes; cada byte es una columna de 8 píxeles
// (bit 0 arriba). El firmware lo espeja para el holograma, así que aquí se deshace (127 - x).
function pintarOled() {
  const buf = new Uint8Array(memoria.buffer, wasm.web_pantalla(), 2048);
  const px = imagen.data;
  const ahora = performance.now();

  // Franja de refresco
  const PERIODO = 4000;       // ms que tarda en bajar
  const ANCHO_FRANJA = 12;
  const FUERZA = 0.4;         // intensidad con la que brilla el barrido (0..1)
  const BAILE = 0.5;          // píxeles que se desplaza para efecto jitter
  const BRILLO_VECINOS = 120; // opacidad máxima de la luz que se escapa (0..255)
  const franjaY = (ahora % PERIODO) / PERIODO * (128 + 2 * ANCHO_FRANJA) - ANCHO_FRANJA;

  const encendido = (x, y) => {
    if (x < 0 || x > 127 || y < 0 || y > 127) return false;
    return (buf[(y >> 3) * 128 + (127 - x)] >> (y & 7)) & 1;
  };

  for (let y = 0; y < 128; y++) {
    const cerca = Math.max(0, 1 - Math.abs(y - franjaY) / ANCHO_FRANJA);
    const desp = Math.round(Math.sin(y * 0.9 + ahora / 60) * BAILE * cerca); //temblor de la fila

    for (let x = 0; x < 128; x++) {
      const xs = x - desp;
      const on = encendido(xs, y);
      const vecino = !on && cerca > 0 &&
        (encendido(xs - 1, y) || encendido(xs + 1, y) || encendido(xs, y - 1) || encendido(xs, y + 1));

      const i = (y * 128 + x) * 4;
      if (on) {
        const extra = cerca * FUERZA;
        px[i]     = COLOR[0] + (255 - COLOR[0]) * extra;
        px[i + 1] = COLOR[1] + (255 - COLOR[1]) * extra;
        px[i + 2] = COLOR[2] + (255 - COLOR[2]) * extra;
        px[i + 3] = 255;
      } else if (vecino) {
        px[i] = COLOR[0]; px[i + 1] = COLOR[1]; px[i + 2] = COLOR[2];
        px[i + 3] = BRILLO_VECINOS * cerca;
      } else {
        px[i] = px[i + 1] = px[i + 2] = 0;
        px[i + 3] = 0; //si no hay pixel encendido ni vecino, transparente para que se vea el fondo
      }
    }
  }
  ctx.putImageData(imagen, 0, 0);
}

const HOLD_MIN = 60;   // ms mínimos pulsado para pasar el antirrebote del firmware
const tPulsado = {};

function pulsar(nombre) {
  if (tPulsado[nombre] !== undefined) return;
  tPulsado[nombre] = simMs;
  encolarPin(simMs, PIN[nombre], 0);   // INPUT_PULLUP: pulsado = LOW
  marcarVisual(nombre, true);
}

function soltar(nombre) {
  if (tPulsado[nombre] === undefined) return;
  const t = Math.max(simMs, tPulsado[nombre] + HOLD_MIN);
  delete tPulsado[nombre];
  encolarPin(t, PIN[nombre], 1);
  setTimeout(() => marcarVisual(nombre, false), Math.max(0, t - simMs));
}

function encolarPin(t, pin, nivel) {
  colaPines.push({ t, pin, nivel });
  colaPines.sort((a, b) => a.t - b.t);
}

// Un clic del encoder son 4 cambios en cuadratura, igual que el encoder real
let tEncoder = 0, anguloPomo = 0;
function girar(sentido) {
  let t = Math.max(simMs, tEncoder) + 1;
  const secuencia = sentido > 0
    ? [[PIN.clk, 0], [PIN.dt, 0], [PIN.clk, 1], [PIN.dt, 1]]
    : [[PIN.dt, 0], [PIN.clk, 0], [PIN.dt, 1], [PIN.clk, 1]];
  for (const [pin, nivel] of secuencia) { encolarPin(t, pin, nivel); t += 2; }
  tEncoder = t;
  anguloPomo += sentido * 18;
  document.getElementById('pomo').style.transform = `rotate(${anguloPomo}deg)`;
}

function marcarVisual(nombre, on) {
  const el = nombre === 'sw'
    ? document.getElementById('encoder')
    : document.querySelector(`.tecla[data-pin="${nombre}"]`);
  if (el) el.classList.toggle('pulsada', on);
}

// Teclado
const TECLAS = { '1': 'prev', '2': 'play', '3': 'next', 'Enter': 'sw', ' ': 'sw' };
addEventListener('keydown', (e) => {
  if (e.repeat) return;
  quitarInvitacion();
  if (TECLAS[e.key]) { pulsar(TECLAS[e.key]); e.preventDefault(); }
  if (e.key === 'ArrowRight' || e.key === 'ArrowDown') { girar(+1); e.preventDefault(); }
  if (e.key === 'ArrowLeft' || e.key === 'ArrowUp') { girar(-1); e.preventDefault(); }
});
addEventListener('keyup', (e) => { if (TECLAS[e.key]) soltar(TECLAS[e.key]); });

// Rueda del ratón
let acumRueda = 0;
addEventListener('wheel', (e) => {
  e.preventDefault();
  quitarInvitacion();
  acumRueda += e.deltaY;
  while (acumRueda >= 60) { girar(+1); acumRueda -= 60; }
  while (acumRueda <= -60) { girar(-1); acumRueda += 60; }
}, { passive: false });

// Teclas en pantalla (ratón y táctil)
document.querySelectorAll('.tecla').forEach((b) => {
  b.addEventListener('pointerdown', (e) => { b.setPointerCapture(e.pointerId); pulsar(b.dataset.pin); });
  b.addEventListener('pointerup', () => soltar(b.dataset.pin));
  b.addEventListener('pointercancel', () => soltar(b.dataset.pin));
});

// Pomo: clic = pulsar, arrastrar en círculo = girar
const encoder = document.getElementById('encoder');
let estadoPomo = 'REPOSO';
let angPomo = 0;
let temporizador = null;

// Estado DUDANDO para que girar no cuente como pulsación
// Quita el brillo del pomo en cuanto el visitante lo usa
function quitarInvitacion() {
  document.getElementById('pomo').classList.remove('invita');
}

encoder.addEventListener('pointerdown', (e) => {
  quitarInvitacion();
  encoder.setPointerCapture(e.pointerId);
  estadoPomo = 'DUDANDO';
  angPomo = anguloRaton(e);
  temporizador = setTimeout(() => {
    if (estadoPomo === 'DUDANDO') {
      estadoPomo = 'MANTENIENDO';
      pulsar('sw');
    }
  }, 300);
});

encoder.addEventListener('pointermove', (e) => {
  let d = anguloRaton(e) - angPomo;
  if (d > 180) d -= 360;
  if (d < -180) d += 360;
  if (Math.abs(d) >= 20) {
    if (estadoPomo === 'DUDANDO') {
      estadoPomo = 'GIRANDO';
      clearTimeout(temporizador);
    }
    if (estadoPomo === 'GIRANDO') {
      girar(Math.sign(d));
      angPomo += Math.sign(d) * 20;
    }
  }
});

function terminarPomo() {
  if (estadoPomo === 'DUDANDO') {
    clearTimeout(temporizador);
    pulsar('sw');
    soltar('sw');
  }
  if (estadoPomo === 'MANTENIENDO') soltar('sw');
  estadoPomo = 'REPOSO';
}

encoder.addEventListener('pointerup', terminarPomo);
encoder.addEventListener('pointercancel', terminarPomo);
encoder.addEventListener('contextmenu', (e) => e.preventDefault()); // evitar menú contextual al mantener pulsado el pomo

function anguloRaton(e) {
  const r = encoder.getBoundingClientRect();
  return Math.atan2(e.clientY - (r.top + r.height / 2), e.clientX - (r.left + r.width / 2)) * 180 / Math.PI;
}

function abrirPanelProyecto(i) {
  console.log('Abrir fotos del proyecto', i);
}

arrancar();
