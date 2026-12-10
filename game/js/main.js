import * as THREE from 'three';
import { PointerLockControls } from 'three/addons/controls/PointerLockControls.js';

import { World } from './world.js';
import { Player } from './player.js';
import { Inventory } from './inventory.js';
import { Building } from './building.js';
import { Mining } from './mining.js';
import { TechTree } from './techtree.js';
import { Crafting } from './crafting.js';
import { UI } from './ui.js';
import { Multiplayer } from './multiplayer.js';
import { Physics } from './physics.js';

const app = document.getElementById('app');
const renderer = new THREE.WebGLRenderer({ antialias: false, powerPreference: 'low-power' });
renderer.setSize(window.innerWidth, window.innerHeight);
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 1.0));
renderer.shadowMap.enabled = false;
app.appendChild(renderer.domElement);

const scene = new THREE.Scene();
scene.background = new THREE.Color(0x87b5e8);
scene.fog = new THREE.Fog(0xbfe0f5, 90, 950);

const OPTS = JSON.parse(localStorage.getItem('wc_opts')||'{"fov":105,"sens":1.0,"day":1.0}');
const camera = new THREE.PerspectiveCamera(OPTS.fov||105, window.innerWidth / window.innerHeight, 0.1, 5000);
camera.position.set(0, 6, 0);

const controls = new PointerLockControls(camera, document.body);

const world = new World(scene);
const physics = new Physics();
const inventory = new Inventory();
const building = new Building(scene, world, inventory);
const mining = new Mining(scene, world, inventory);
const techtree = new TechTree(inventory);
const crafting = new Crafting(inventory, techtree);
const player = new Player(camera, controls, world);
player.sens = (OPTS.sens||1.0)*0.0025;
const ui = new UI(inventory, building, mining, techtree, crafting, player);
ui.daySpeed = OPTS.day||1.0;
const mp = new Multiplayer(scene, world, player, ui);

// low-power devices (phones, small screens, few cores) get lighter scenery
const LOW_POWER = (navigator.maxTouchPoints > 0) || Math.min(screen.width, screen.height) < 620
  || (navigator.hardwareConcurrency || 8) <= 4;
world.quality = LOW_POWER ? 'low' : 'high';

const loadingEl = document.getElementById('loading');
loadingEl.textContent = 'Growing forests…';
await world.loadModels();
world.generate();
world.setLodCamera(camera);
document.getElementById('loading').style.display = 'none';

// async physics init
physics.init().then((ok) => {
  world.physics = physics;
  building.physics = physics;
  mining.physics = physics;
  if (ok) ui.toast('Jolt physics ready');
});

// block selection / interaction
let selectedBlock = 'wood';
let mode = 'mine'; // mine | build

window.addEventListener('resize', () => {
  camera.aspect = window.innerWidth / window.innerHeight;
  camera.updateProjectionMatrix();
  renderer.setSize(window.innerWidth, window.innerHeight);
});

// pointer lock
const menu = document.getElementById('menu');
document.getElementById('playBtn').addEventListener('click', () => {
  menu.style.display = 'none';
  if (isTouch) { touchEl.classList.add('show'); window.__playing = true; }
  else controls.lock();
});
document.getElementById('mpInfoBtn').addEventListener('click', () => {
  alert('Multiplayer: one player clicks Host, shares the room code. Others type the code and click Join. Movement and placed blocks sync over WebRTC (PeerJS).');
});

controls.addEventListener('lock', () => { /* playing */ });
controls.addEventListener('unlock', () => { menu.style.display = 'flex'; });

// mouse
const raycaster = new THREE.Raycaster();
function getTarget() {
  raycaster.setFromCamera(new THREE.Vector2(0, 0), camera);
  const hits = raycaster.intersectObjects(world.collidables, false);
  if (hits.length === 0) return null;
  return hits[0];
}

document.addEventListener('mousedown', (e) => {
  if (!controls.isLocked) return;
  const t = getTarget();
  if (!t) return;
      if (e.button === 0) {
    if (mode === 'mine') mining.hit(t);
    else building.place(t, ui.selectedBlockType());
  } else if (e.button === 2) {
    building.remove(t);
  }
  mp.broadcastPlace();
});
document.addEventListener('contextmenu', (e) => e.preventDefault());

// hotbar keys
window.addEventListener('keydown', (e) => {
  if (e.code === 'Escape') { controls.unlock(); return; }
  if (!controls.isLocked) return;
  if (e.code.startsWith('Digit')) {
    const n = parseInt(e.code.replace('Digit',''),10);
    ui.selectHotbar(n-1);
    selectedBlock = ui.selectedBlockType();
  }
  if (e.code === 'KeyE') ui.togglePanel();
  if (e.code === 'KeyB') { mode = mode === 'build' ? 'mine' : 'build'; ui.setMode(mode); }
  if (e.code === 'KeyT') ui.openTab('tech');
});

// options modal
const optionsModal = document.getElementById('options');
document.getElementById('optionsBtn').addEventListener('click', () => { optionsModal.style.display='flex'; });
document.getElementById('optClose').addEventListener('click', () => { optionsModal.style.display='none'; });
document.getElementById('optSave').addEventListener('click', () => {
  const fov = +document.getElementById('fovSlider').value;
  const sens = +document.getElementById('sensSlider').value;
  const day = +document.getElementById('daySlider').value;
  localStorage.setItem('wc_opts', JSON.stringify({fov, sens, day}));
  camera.fov = fov; camera.updateProjectionMatrix();
  player.sens = sens*0.0025;
  ui.daySpeed = day;
  optionsModal.style.display='none';
  ui.toast('Options saved');
});
// sync sliders display
['fov','sens','day'].forEach(k=>{
  const sl = document.getElementById(k+'Slider');
  const vl = document.getElementById(k+'Val');
  if (sl && vl) sl.addEventListener('input', ()=> vl.textContent = sl.value);
});

// touch controls
const isTouch = ('ontouchstart' in window) || (navigator.maxTouchPoints > 0);
const touchEl = document.getElementById('touch');
// show touch controls only after starting play (see Play handler)

function setKey(code, v){ if (player && player.keys) player.keys[code] = v; }

// joystick
const joy = document.getElementById('joy');
const knob = document.getElementById('joyKnob');
let joyTouch = null, joyOrigin = null;
joy.addEventListener('touchstart', (e) => {
  e.preventDefault();
  const t = e.changedTouches[0];
  joyTouch = t.identifier;
  const r = joy.getBoundingClientRect();
  joyOrigin = {x: r.left + r.width/2, y: r.top + r.height/2};
}, {passive:false});
joy.addEventListener('touchmove', (e) => {
  e.preventDefault();
  for (const t of e.changedTouches) {
    if (t.identifier !== joyTouch) continue;
    const dx = t.clientX - joyOrigin.x;
    const dy = t.clientY - joyOrigin.y;
    const mag = Math.hypot(dx,dy);
    const max = 50;
    const cl = Math.min(mag, max);
    const nx = mag>0 ? dx/mag*cl : 0;
    const ny = mag>0 ? dy/mag*cl : 0;
    knob.style.transform = `translate(calc(-50% + ${nx}px), calc(-50% + ${ny}px))`;
    // map to keys
    // analog stick: push the knob further to walk faster
    const tx = Math.max(-1, Math.min(1, nx / 50));
    const ty = Math.max(-1, Math.min(1, ny / 50));
    player.touchMove.x = Math.abs(tx) < 0.16 ? 0 : tx;
    player.touchMove.y = Math.abs(ty) < 0.16 ? 0 : ty;
  }
}, {passive:false});
function endJoy(e){
  for (const t of e.changedTouches){ if (t.identifier===joyTouch){ joyTouch=null; knob.style.transform='translate(-50%,-50%)'; player.touchMove.x = 0; player.touchMove.y = 0; } }
}
joy.addEventListener('touchend', endJoy, {passive:false});
joy.addEventListener('touchcancel', endJoy, {passive:false});

// look pad
const lookpad = document.getElementById('lookpad');
let lookTouch = null, lastLook = null;
lookpad.addEventListener('touchstart', (e) => {
  e.preventDefault();
  const t = e.changedTouches[0];
  lookTouch = t.identifier;
  lastLook = {x: t.clientX, y: t.clientY};
}, {passive:false});
lookpad.addEventListener('touchmove', (e) => {
  e.preventDefault();
  for (const t of e.changedTouches) {
    if (t.identifier !== lookTouch) continue;
    if (lastLook) {
      player.look(t.clientX - lastLook.x, t.clientY - lastLook.y);
    }
    lastLook = {x: t.clientX, y: t.clientY};
  }
}, {passive:false});
lookpad.addEventListener('touchend', (e) => {
  for (const t of e.changedTouches) if (t.identifier===lookTouch){ lookTouch=null; lastLook=null; }
}, {passive:false});

// touch buttons
document.getElementById('tJump').addEventListener('touchstart', (e)=>{ e.preventDefault(); setKey('Space', true); setTimeout(()=>setKey('Space',false), 120); }, {passive:false});
document.getElementById('tMode').addEventListener('touchstart', (e)=>{ e.preventDefault(); mode = mode==='build'?'mine':'build'; ui.setMode(mode); }, {passive:false});
document.getElementById('tInv').addEventListener('touchstart', (e)=>{ e.preventDefault(); ui.togglePanel(); }, {passive:false});
document.getElementById('tMenu').addEventListener('touchstart', (e)=>{ e.preventDefault(); window.__playing=false; touchEl.classList.remove('show'); menu.style.display='flex'; }, {passive:false});
document.getElementById('tMine').addEventListener('touchstart', (e)=>{
  e.preventDefault();
  const t = getTarget();
  if (!t) { ui.toast('No target'); return; }
  if (mode === 'mine') mining.hit(t); else building.place(t, ui.selectedBlockType());
}, {passive:false});

// show touch controls when locked on touch device
controls.addEventListener('lock', () => { if (isTouch) touchEl.classList.add('show'); });
controls.addEventListener('unlock', () => { touchEl.classList.remove('show'); menu.style.display='flex'; });

// game loop
const clock = new THREE.Clock();
function loop() {
  requestAnimationFrame(loop);
  const dt = Math.min(clock.getDelta(), 0.1);
  const playing = controls.isLocked || window.__playing;
  if (playing) {
    player.update(dt);
    mining.update(dt);
    if (physics.ready) {
      physics.step(dt, player.pos || (player.camera && player.camera.position));
      physics.collectNear(player.camera.position, 2.2, (e) => {
        const mesh = e.mesh;
        const type = mesh.userData.itemType;
        const amt = mesh.userData.itemAmount || 1;
        if (type) inventory.add(type, amt);
        if (mesh.userData.sapling) inventory.add('sapling', mesh.userData.sapling);
        scene.remove(mesh);
        ui.toast('Picked up ' + type);
      });
    }
  }
  world.update(dt, 0.004 * (ui.daySpeed||1), camera);
  ui.update();
  mp.update(dt);
  renderer.render(scene, camera);
}
loop();

document.getElementById('loading').style.display = 'none';

// expose for debugging
window.__game = { scene, camera, world, inventory, building, mining, techtree, crafting, player, ui, mp, renderer, physics };
window.__renderer = renderer;
