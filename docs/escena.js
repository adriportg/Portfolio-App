import * as THREE from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { OrbitControls } from 'three/addons/controls/OrbitControls.js';
import { RoomEnvironment } from 'three/addons/environments/RoomEnvironment.js';

const lienzo = document.getElementById('escena');

const renderer = new THREE.WebGLRenderer({ canvas: lienzo, antialias: true, alpha: true });
renderer.setPixelRatio(window.devicePixelRatio);
renderer.toneMapping = THREE.ACESFilmicToneMapping;

// Escena y luz de entorno
const escena = new THREE.Scene();
escena.environment = new THREE.PMREMGenerator(renderer)
  .fromScene(new RoomEnvironment(), 0.04).texture;

const luzDir = new THREE.DirectionalLight(0xffffff, 1.5);
luzDir.position.set(-1, 2, 1);
escena.add(luzDir);

const camara = new THREE.PerspectiveCamera(30, 1, 0.001, 10);

const controles = new OrbitControls(camara, lienzo);
controles.enableDamping = true;
controles.enableZoom = false;
controles.enablePan = false;

let textura;
let bisagra = null;

new GLTFLoader().load('modelo/mando.glb', (gltf) => {
  const mando = gltf.scene;
  escena.add(mando);

  const encoder = mando.getObjectByName('encoder');
  const marca = mando.getObjectByName('marca');
  if (encoder && marca) {
    bisagra = new THREE.Group();
    mando.updateMatrixWorld(true);
    const centroEncoder = new THREE.Box3().setFromObject(encoder).getCenter(new THREE.Vector3());
    bisagra.position.copy(centroEncoder);
    mando.add(bisagra);
    bisagra.attach(encoder);
    bisagra.attach(marca);
  }

  const caja = new THREE.Box3().setFromObject(mando);
  const centro = caja.getCenter(new THREE.Vector3());
  const radio = caja.getBoundingSphere(new THREE.Sphere()).radius;

  const objetivo = centro.clone();
  objetivo.y += caja.getSize(new THREE.Vector3()).y * 0.30;
  objetivo.x += caja.getSize(new THREE.Vector3()).x * -0.05;

  controles.target.copy(objetivo);
  controles.maxPolarAngle = Math.PI / 2.5;

  const fovV = THREE.MathUtils.degToRad(camara.fov);
  const fovH = 2 * Math.atan(Math.tan(fovV / 2) * camara.aspect);
  const fovEfectivo = Math.min(fovV, fovH);
  const distancia = radio / Math.sin(fovEfectivo / 2);
  const factor = camara.aspect < 1 ? 0.94 : 1.15;
  // Dirección (0.1, 0.1, 0.16): X positiva = se ve el lado derecho, con el encoder
  camara.position
    .copy(objetivo)
    .add(new THREE.Vector3(0.1, 0.1, 0.16).normalize().multiplyScalar(distancia * factor));

  const oled = document.getElementById('oled');
  textura = new THREE.CanvasTexture(oled);
  textura.magFilter = THREE.NearestFilter; // píxeles nítidos, sin difuminar
  textura.colorSpace = THREE.SRGBColorSpace;

  const material = new THREE.MeshBasicMaterial({
    map: textura,
    transparent: true, // los píxeles apagados son transparentes
    blending: THREE.AdditiveBlending,
    depthWrite: false,
  });

  const objPantalla = mando.getObjectByName('pantalla');
  if (!objPantalla) {
    console.warn('No se encontró el objeto "pantalla" en el modelo.');
    return;
  }

  const cajaPantalla = new THREE.Box3().setFromObject(objPantalla);
  const centroPantalla = cajaPantalla.getCenter(new THREE.Vector3());

  const plano = new THREE.Mesh(new THREE.PlaneGeometry(0.034, 0.034), material);
  plano.position.copy(centroPantalla);
  plano.position.y = cajaPantalla.max.y + 0.0003;
  plano.position.x -= 0.002;
  plano.rotation.x = -Math.PI / 2;
  plano.rotation.z = Math.PI;
  escena.add(plano);

  // Cubo de vidrio (beam splitter)
  const LADO = 0.035;
  const vidrio = new THREE.MeshPhysicalMaterial({
    color: 0xffffff,
    roughness: 0.05,
    metalness: 0,
    transparent: true,
    opacity: 0.12,
    depthWrite: false,
    envMapIntensity: 1.5,
  });

  const cubo = new THREE.Mesh(new THREE.BoxGeometry(LADO, LADO, LADO), vidrio);
  cubo.position.copy(centroPantalla);
  cubo.position.y = cajaPantalla.max.y + LADO / 2;
  cubo.position.x -= 0.002;
  escena.add(cubo);

  // Diagonal semirreflectante
  const diagonal = new THREE.Mesh(
    new THREE.PlaneGeometry(LADO, LADO * Math.SQRT2),
    new THREE.MeshPhysicalMaterial({
      color: 0xffffff,
      transparent: true,
      opacity: 0.15,
      roughness: 0.1,
      depthWrite: false,
      side: THREE.DoubleSide,
    })
  );
  diagonal.position.copy(cubo.position);
  diagonal.rotation.x = Math.PI / 4;
  escena.add(diagonal);

  // Imagen reflejada en la cara posterior
  const reflejo = new THREE.Mesh(new THREE.PlaneGeometry(0.034, 0.034), material);
  reflejo.position.copy(cubo.position);
  reflejo.position.z -= LADO / 2 - 0.001;
  reflejo.renderOrder = 1;
  escena.add(reflejo);

  // Reflejo en espejo en la cara posterior del cubo
  const geoEspejo = new THREE.PlaneGeometry(0.034, 0.034);
  const uv = geoEspejo.attributes.uv;
  for (let i = 0; i < uv.count; i++) {
    uv.setX(i, 1 - uv.getX(i));
  }
  uv.needsUpdate = true;

  const reflejo_post = new THREE.Mesh(geoEspejo, material);
  reflejo_post.position.copy(cubo.position);
  reflejo_post.position.z -= LADO / 2 - 0.001;
  reflejo_post.rotation.z = Math.PI;
  reflejo_post.rotation.x = Math.PI;
  reflejo_post.renderOrder = 2;
  escena.add(reflejo_post);
});

const rayo = new THREE.Raycaster();
const puntero = new THREE.Vector2();
let teclaPulsada = null;
let punteroCapturado = null;
let girandoEncoder = false;
let ultimoY = 0;
let inicioY = 0;
let movidoEncoder = false;
let anguloAcumulado = 0;
let punteroEncoder = null;
let encoderHundido = false;
let timerEncoder = null;
let timerMantenerEncoder = null;
let manteniendoEncoder = false;

const HUNDIR = new THREE.Vector3(0, -0.707, -0.707).multiplyScalar(0.002);
const HUNDIR_ENCODER = new THREE.Vector3(-0.002, 0, 0);
const PASO_RAD = Math.PI / 12; // 15° por clic
const SENSIBILIDAD_Y = 0.02;

function piezaBajo(e) {
  const r = lienzo.getBoundingClientRect();
  puntero.x = ((e.clientX - r.left) / r.width) * 2 - 1;
  puntero.y = -((e.clientY - r.top) / r.height) * 2 + 1; //en Three.js el eje y esta invertido
  rayo.setFromCamera(puntero, camara);
  const toques = rayo.intersectObjects(escena.children, true);
  if (!toques.length) return null;

  let obj = toques[0].object;
  while (obj && !obj.name) obj = obj.parent;
  return obj ? obj.name : null;
}

function moverPieza(id, delta) {
  for (const prefijo of ['tecla', 'leyenda']) {
    const obj = escena.getObjectByName(`${prefijo}_${id}`);
    if (obj) obj.position.add(delta);
  }
}

function animarClicEncoder() {
  if (!bisagra) return;
  clearTimeout(timerEncoder);

  if (!encoderHundido) {
    bisagra.position.add(HUNDIR_ENCODER);
    encoderHundido = true;
  }
  if (typeof pulsar === 'function') pulsar('sw');

  timerEncoder = setTimeout(() => {
    if (bisagra && encoderHundido) {
      bisagra.position.sub(HUNDIR_ENCODER);
      encoderHundido = false;
    }
    if (typeof soltar === 'function') soltar('sw');
  }, 120);
}

function liberarMantenidoEncoder() {
  clearTimeout(timerMantenerEncoder);
  timerMantenerEncoder = null;
  if (!manteniendoEncoder) return;

  manteniendoEncoder = false;
  if (bisagra && encoderHundido) {
    bisagra.position.sub(HUNDIR_ENCODER);
    encoderHundido = false;
  }
  if (typeof soltar === 'function') soltar('sw');
}

function liberarTecla(e) {
  if (punteroCapturado !== null && e && e.pointerId === punteroCapturado) {
    if (lienzo.hasPointerCapture(e.pointerId)) {
      lienzo.releasePointerCapture(e.pointerId);
    }
    punteroCapturado = null;
  }
  if (!teclaPulsada) return;

  soltar(teclaPulsada);
  moverPieza(teclaPulsada, HUNDIR.clone().negate());
  teclaPulsada = null;
  if (!girandoEncoder) {
    controles.enabled = true;
  }
}

function soltarEncoder(e) {
  if (!girandoEncoder) return;
  if (e && e.pointerId !== punteroEncoder) return;

  if (manteniendoEncoder) {
    liberarMantenidoEncoder();
  } else if (!movidoEncoder && e && e.type === 'pointerup') {
    clearTimeout(timerMantenerEncoder);
    timerMantenerEncoder = null;
    animarClicEncoder();
  }

  if (punteroEncoder !== null && lienzo.hasPointerCapture(punteroEncoder)) {
    lienzo.releasePointerCapture(punteroEncoder);
  }
  girandoEncoder = false;
  punteroEncoder = null;
  if (!teclaPulsada) {
    controles.enabled = true;
  }
}

lienzo.addEventListener('pointerdown', (e) => {
  const nombre = piezaBajo(e);
  if (!nombre) return;

  if (nombre === 'tuerca' || nombre === 'encoder' || nombre === 'marca') {
    controles.enabled = false;
    if (nombre === 'encoder' || nombre === 'marca') {
      girandoEncoder = true;
      ultimoY = e.clientY;
      inicioY = e.clientY;
      movidoEncoder = false;
      anguloAcumulado = 0;
      punteroEncoder = e.pointerId;
      lienzo.setPointerCapture(e.pointerId);
      e.stopPropagation();

      clearTimeout(timerMantenerEncoder);
      manteniendoEncoder = false;
      timerMantenerEncoder = setTimeout(() => {
        if (!girandoEncoder || movidoEncoder || !bisagra) return;
        manteniendoEncoder = true;
        if (!encoderHundido) {
          bisagra.position.add(HUNDIR_ENCODER);
          encoderHundido = true;
        }
        if (typeof pulsar === 'function') pulsar('sw');
      }, 300);
    }
    return;
  }

  const partes = nombre.split('_');
  if (partes[0] === 'tecla' || partes[0] === 'leyenda') {
    teclaPulsada = partes[1];
    punteroCapturado = e.pointerId;
    lienzo.setPointerCapture(e.pointerId);

    controles.enabled = false; // si se pulsa no gira el 3d
    pulsar(teclaPulsada);
    moverPieza(teclaPulsada, HUNDIR);
  }
}, { capture: true });

lienzo.addEventListener('pointermove', (e) => {
  if (!girandoEncoder || e.pointerId !== punteroEncoder || !bisagra) return;

  if (Math.abs(e.clientY - inicioY) > 4) {
    movidoEncoder = true;
    liberarMantenidoEncoder();
  }

  const dy = e.clientY - ultimoY;
  ultimoY = e.clientY;

  const deltaAngulo = -dy * SENSIBILIDAD_Y;
  bisagra.rotation.x += deltaAngulo;
  anguloAcumulado += deltaAngulo;

  while (Math.abs(anguloAcumulado) >= PASO_RAD) {
    if (anguloAcumulado > 0) {
      girar(1);
      anguloAcumulado -= PASO_RAD;
    } else {
      girar(-1);
      anguloAcumulado += PASO_RAD;
    }
  }
});

lienzo.addEventListener('pointerup', (e) => {
  liberarTecla(e);
  soltarEncoder(e);
});
lienzo.addEventListener('pointercancel', (e) => {
  liberarTecla(e);
  soltarEncoder(e);
});
lienzo.addEventListener('contextmenu', (e) => {
  if (girandoEncoder || piezaBajo(e) === 'encoder' || piezaBajo(e) === 'marca') {
    e.preventDefault();
  }
}); // evitar menú contextual al mantener pulsado el pomo

// El canvas mide lo que diga el css
function ajustar() {
  const w = lienzo.clientWidth;
  const h = lienzo.clientHeight;
  renderer.setSize(w, h, false);
  camara.aspect = w / h;
  camara.updateProjectionMatrix();
}
addEventListener('resize', ajustar);
ajustar();

function animar() {
  controles.update();
  if (textura) textura.needsUpdate = true;
  renderer.render(escena, camara);
  requestAnimationFrame(animar);
}
animar();