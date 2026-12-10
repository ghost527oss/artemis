import * as THREE from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js';

export const R = 400; // planet radius (units); circumference ~ 2500 units
const SEG_X = 200, SEG_Y = 100; // terrain grid, also used to sample the real surface
const UP = new THREE.Vector3(0, 1, 0);
const SPAWN = new THREE.Vector3(0.4, 0.85, 0.15).normalize();

/* ---------- deterministic value noise (3D, smooth) ---------- */
function hash(x, y, z) {
  const n = Math.sin(x * 127.1 + y * 311.7 + z * 74.7) * 43758.5453123;
  return n - Math.floor(n);
}
function vnoise(x, y, z) {
  const xi = Math.floor(x), yi = Math.floor(y), zi = Math.floor(z);
  const xf = x - xi, yf = y - yi, zf = z - zi;
  const u = xf * xf * (3 - 2 * xf), v = yf * yf * (3 - 2 * yf), w = zf * zf * (3 - 2 * zf);
  const x00 = hash(xi, yi, zi) + (hash(xi + 1, yi, zi) - hash(xi, yi, zi)) * u;
  const x10 = hash(xi, yi + 1, zi) + (hash(xi + 1, yi + 1, zi) - hash(xi, yi + 1, zi)) * u;
  const x01 = hash(xi, yi, zi + 1) + (hash(xi + 1, yi, zi + 1) - hash(xi, yi, zi + 1)) * u;
  const x11 = hash(xi, yi + 1, zi + 1) + (hash(xi + 1, yi + 1, zi + 1) - hash(xi, yi + 1, zi + 1)) * u;
  const y0 = x00 + (x10 - x00) * v;
  const y1 = x01 + (x11 - x01) * v;
  return y0 + (y1 - y0) * w;
}
function fbm(x, y, z, oct = 3) {
  let a = 0.5, s = 0, f = 1, norm = 0;
  for (let i = 0; i < oct; i++) { s += a * vnoise(x * f, y * f, z * f); norm += a; f *= 2.03; a *= 0.5; }
  return (s / norm) * 2 - 1; // -1..1
}

/* ---------- height field ---------- */
export function elevation(d) {
  const x = d.x, y = d.y, z = d.z;
  const cont = fbm(x * 1.7 + 11.3, y * 1.7 + 4.7, z * 1.7 + 8.1, 3);
  const hills = fbm(x * 4.6 + 2.2, y * 4.6 + 9.4, z * 4.6 + 1.6, 4);
  const ridged = 1 - Math.abs(fbm(x * 2.9 + 5.5, y * 2.9 + 7.7, z * 2.9 + 3.3, 3));
  let h = cont * 9 + hills * 5 + (ridged * ridged - 0.50) * 16;
  // guaranteed green meadow at the spawn point
  const dd = d.dot(SPAWN);
  if (dd > 0.88) {
    const t = (dd - 0.88) / 0.12;
    h += t * t * (3 - 2 * t) * 7;
  }
  // shallow ocean floor
  if (h < -1) h = -1 - (-1 - h) * 0.35;
  return h;
}

function slopeAt(d) {
  let t1 = new THREE.Vector3().crossVectors(UP, d);
  if (t1.lengthSq() < 1e-6) t1.set(1, 0, 0);
  t1.normalize();
  const t2 = new THREE.Vector3().crossVectors(d, t1).normalize();
  const e = 0.01;
  const h0 = elevation(d);
  const ha = elevation(d.clone().addScaledVector(t1, e).normalize());
  const hb = elevation(d.clone().addScaledVector(t2, e).normalize());
  return Math.max(Math.abs(ha - h0), Math.abs(hb - h0));
}
export function slope(d) { return slopeAt(d); }

function mkRng(seed) {
  return (i) => { const x = Math.sin(i * 9301 + seed * 49297) * 49297; return x - Math.floor(x); };
}

/* ---------- geometry helpers ---------- */
function colorize(geo, color) {
  const c = new THREE.Color(color);
  const n = geo.attributes.position.count;
  const arr = new Float32Array(n * 3);
  for (let i = 0; i < n; i++) { arr[i * 3] = c.r; arr[i * 3 + 1] = c.g; arr[i * 3 + 2] = c.b; }
  geo.setAttribute('color', new THREE.BufferAttribute(arr, 3));
  return geo;
}

// merge many parts into one geometry with baked vertex colors (1 draw call)
function mergeParts(parts) {
  const cleaned = parts.map((g) => {
    let geo = g.clone();
    if (!geo.attributes.normal) geo.computeVertexNormals();
    for (const name of Object.keys(geo.attributes)) {
      if (!['position', 'normal', 'color'].includes(name)) geo.deleteAttribute(name);
    }
    return geo.index ? geo.toNonIndexed() : geo;
  }).filter((g) => g.attributes.position && g.attributes.position.count > 0);
  const merged = mergeGeometries(cleaned, false);
  merged.computeBoundingBox();
  return merged;
}

/* low-poly plants: 60 triangles per bush, 12 per grass tuft, 20 per fern */
function makeBush() {
  return mergeParts([
    colorize(new THREE.IcosahedronGeometry(0.55, 0).scale(1, 0.82, 1).translate(0, 0.38, 0), 0x3a7028),
    colorize(new THREE.IcosahedronGeometry(0.40, 0).translate(0.38, 0.30, 0.12), 0x477f31),
    colorize(new THREE.IcosahedronGeometry(0.34, 0).translate(-0.34, 0.28, -0.14), 0x316326),
  ]);
}
function makeGrassTuft() {
  const parts = [];
  for (let i = 0; i < 4; i++) {
    const a = (i / 4) * Math.PI * 2 + 0.3;
    const g = new THREE.ConeGeometry(0.05, 0.42, 3, 1, true)
      .rotateZ(0.22 + Math.cos(a) * 0.18)
      .rotateX(Math.sin(a) * 0.18)
      .rotateY(a)
      .translate(Math.cos(a) * 0.07, 0.2, Math.sin(a) * 0.07);
    parts.push(colorize(g, i % 2 ? 0x8fbd5e : 0x7aae4c));
  }
  return mergeParts(parts);
}
function makeFern() {
  const parts = [];
  for (let i = 0; i < 4; i++) {
    const a = (i / 4) * Math.PI * 2;
    const g = new THREE.ConeGeometry(0.06, 0.55, 3, 1, true);
    g.rotateZ(0.55);
    g.rotateY(a);
    g.translate(Math.cos(a) * 0.12, 0.28, -Math.sin(a) * 0.12);
    parts.push(colorize(g, i % 2 ? 0x2f6b2e : 0x3a7a34));
  }
  return mergeParts(parts);
}
function makeFlower() {
  return mergeParts([
    colorize(new THREE.CylinderGeometry(0.015, 0.02, 0.32, 4).translate(0, 0.16, 0), 0x4c7a33),
    colorize(new THREE.IcosahedronGeometry(0.07, 0).translate(0, 0.35, 0), 0xffffff),
  ]);
}
function makeMushroom() {
  return mergeParts([
    colorize(new THREE.CylinderGeometry(0.02, 0.03, 0.13, 5).translate(0, 0.07, 0), 0xefe6d0),
    colorize(new THREE.SphereGeometry(0.09, 6, 4, 0, Math.PI * 2, 0, Math.PI / 2).translate(0, 0.13, 0), 0xc4442f),
  ]);
}

/* ---------- world ---------- */
export class World {
  constructor(scene) {
    this.scene = scene;
    this.collidables = [];
    this.blocks = new Map();
    this.resourceNodes = [];
    this.time = 0;
    this.physics = null;
    this.sunLight = null;
    this.ambient = null;
    this.skyMesh = null;
    this.models = null;
    this.clouds = null;
    this.stars = null;
    this.instancedTrees = [];
    this.treeItems = [];
    this.treeMeshes = [];
    this.quality = 'high';
    this.gridH = null;
    this.lodCamera = null;
    this.lodTimer = 0;
  }

  key(x, y, z) { return `${x.toFixed(2)},${y.toFixed(2)},${z.toFixed(2)}`; }

  /* height of the rendered terrain mesh (bilinear on the real grid),
     so things placed on it sit on the surface instead of floating */
  groundH(d) {
    if (!this.gridH) return elevation(d);
    const theta = Math.acos(Math.max(-1, Math.min(1, d.y)));
    let phi = Math.atan2(d.z, -d.x);
    if (phi < 0) phi += Math.PI * 2;
    const fx = (phi / (Math.PI * 2)) * SEG_X;
    const fy = (theta / Math.PI) * SEG_Y;
    const x0 = Math.min(SEG_X - 1, Math.floor(fx));
    const y0 = Math.min(SEG_Y - 1, Math.floor(fy));
    const tx = fx - x0, ty = fy - y0;
    const w = SEG_X + 1;
    const h00 = this.gridH[y0 * w + x0], h10 = this.gridH[y0 * w + x0 + 1];
    const h01 = this.gridH[(y0 + 1) * w + x0], h11 = this.gridH[(y0 + 1) * w + x0 + 1];
    const a = h00 + (h10 - h00) * tx;
    const b = h01 + (h11 - h01) * tx;
    return a + (b - a) * ty;
  }

  radiusAt(d) { return R + this.groundH(d); }

  async loadModels() {
    const loader = new GLTFLoader();
    const names = ['oak', 'pine', 'birch'];
    const out = {};
    await Promise.all(names.map(async (name) => {
      try {
        const gltf = await loader.loadAsync(`models/${name}.glb`);
        gltf.scene.updateMatrixWorld(true);
        const parts = [];
        gltf.scene.traverse((o) => {
          if (!o.isMesh) return;
          let g = o.geometry.clone();
          g.applyMatrix4(o.matrixWorld);
          const base = o.material && o.material.color ? o.material.color : new THREE.Color(0xffffff);
          g = colorize(g, base.getHex());
          parts.push(g);
        });
        out[name] = mergeParts(parts);
      } catch (e) {
        console.warn('model load failed:', name, e);
      }
    }));
    this.models = out;
  }

  generate() {
    this.buildTerrain();
    this.buildSky();
    this.populate();
    this.buildLighting();
    this.buildClouds();
  }

  buildTerrain() {
    const geo = new THREE.SphereGeometry(R, SEG_X, SEG_Y);
    const pos = geo.attributes.position;
    const heights = new Float32Array(pos.count);
    const dirs = [];
    for (let i = 0; i < pos.count; i++) {
      const d = new THREE.Vector3(pos.getX(i), pos.getY(i), pos.getZ(i)).normalize();
      const h = elevation(d);
      heights[i] = h;
      dirs.push(d);
      const r = R + h;
      pos.setXYZ(i, d.x * r, d.y * r, d.z * r);
    }
    this.gridH = heights;
    geo.computeVertexNormals();
    const nrm = geo.attributes.normal;

    const col = new Float32Array(pos.count * 3);
    const c = new THREE.Color();
    const deep = new THREE.Color(0x123c58);
    const shallow = new THREE.Color(0x2e7f8f);
    const sand = new THREE.Color(0xe3cd93);
    const grassDry = new THREE.Color(0x8aab57);
    const grassLush = new THREE.Color(0x4b8a3d);
    const forestFloor = new THREE.Color(0x2f5a30);
    const rock = new THREE.Color(0x7c786e);
    const rockWarm = new THREE.Color(0x9c7f63);
    const savanna = new THREE.Color(0xa89a54);
    const snow = new THREE.Color(0xf3f7fb);
    for (let i = 0; i < pos.count; i++) {
      const d = dirs[i], h = heights[i];
      const nx = nrm.getX(i), ny = nrm.getY(i), nz = nrm.getZ(i);
      const flat = Math.max(0, nx * d.x + ny * d.y + nz * d.z); // 1 = flat, 0 = cliff
      const forestBand = fbm(d.x * 3.4 + 21.2, d.y * 3.4 + 5.9, d.z * 3.4 + 13.1, 3);
      const dryBand = fbm(d.x * 2.1 + 41.5, d.y * 2.1 + 17.3, d.z * 2.1 + 29.7, 3);
      if (h < -0.4) {
        c.copy(deep).lerp(shallow, Math.min(1, (h + 8) / 8));
      } else if (h < 1.5) {
        c.copy(sand).lerp(shallow, Math.max(0, -h / 1.5) * 0.5);
        c.lerp(grassDry, Math.max(0, (h - 0.8) / 0.7) * 0.4);
      } else {
        const moist = 0.5 + forestBand * 0.5;
        c.copy(grassDry).lerp(grassLush, Math.min(1, moist + 0.2));
        c.lerp(forestFloor, Math.max(0, forestBand - 0.15) * 0.8);
        if (dryBand > 0.2) c.lerp(savanna, Math.min(0.75, (dryBand - 0.2) * 1.6));
        if (h > 14) c.lerp(dryBand > 0.1 ? rockWarm : rock, Math.min(0.65, (h - 14) / 10));
        if (h > 19) c.lerp(snow, Math.min(1, (h - 19) / 4));
      }
      if (h > 0.5 && flat < 0.86) c.lerp(rock, Math.min(0.85, (0.86 - flat) * 4));
      const jitter = 0.93 + vnoise(d.x * 90, d.y * 90, d.z * 90) * 0.14;
      col[i * 3] = c.r * jitter; col[i * 3 + 1] = c.g * jitter; col[i * 3 + 2] = c.b * jitter;
    }
    geo.setAttribute('color', new THREE.BufferAttribute(col, 3));
    const groundTex = makeGroundTexture();
    const mat = new THREE.MeshLambertMaterial({ vertexColors: true, map: groundTex, bumpMap: groundTex, bumpScale: 0.22 });
    const terrain = new THREE.Mesh(geo, mat);
    this.scene.add(terrain);
    this.collidables.push(terrain);
    this.terrain = terrain;

    // ocean
    const water = new THREE.Mesh(
      new THREE.SphereGeometry(R - 0.55, 72, 36),
      new THREE.MeshPhongMaterial({ color: 0x2a6fa8, specular: 0xbfe6ff, shininess: 90, transparent: true, opacity: 0.84 })
    );
    this.scene.add(water);
    this.water = water;

    // thin atmosphere rim
    const atm = new THREE.Mesh(
      new THREE.SphereGeometry(R + 7, 48, 24),
      new THREE.MeshBasicMaterial({ color: 0x9ec8ff, transparent: true, opacity: 0.10, side: THREE.BackSide, depthWrite: false, fog: false })
    );
    this.scene.add(atm);
  }

  buildSky() {
    const skyGeo = new THREE.SphereGeometry(R * 5.5, 32, 16);
    this.skyUniforms = {
      top: { value: new THREE.Color(0x3f7fd4) },
      bottom: { value: new THREE.Color(0xbfe0f5) },
    };
    const skyMat = new THREE.ShaderMaterial({
      uniforms: this.skyUniforms,
      side: THREE.BackSide,
      depthWrite: false,
      fog: false,
      vertexShader: `varying vec3 vPos; void main(){ vPos = position; gl_Position = projectionMatrix * modelViewMatrix * vec4(position,1.0); }`,
      fragmentShader: `uniform vec3 top; uniform vec3 bottom; varying vec3 vPos;
        void main(){ float h = clamp(normalize(vPos).y*1.4+0.25, 0.0, 1.0); gl_FragColor = vec4(mix(bottom, top, pow(h,0.75)), 1.0); }`,
    });
    this.skyMesh = new THREE.Mesh(skyGeo, skyMat);
    this.skyMesh.renderOrder = -1;
    this.scene.add(this.skyMesh);

    // stars
    const starCount = 900;
    const sp = new Float32Array(starCount * 3);
    for (let i = 0; i < starCount; i++) {
      const y = 1 - (i / (starCount - 1)) * 2;
      const r = Math.sqrt(Math.max(0, 1 - y * y));
      const th = Math.PI * (3 - Math.sqrt(5)) * i;
      const rad = R * 4.2;
      sp[i * 3] = Math.cos(th) * r * rad;
      sp[i * 3 + 1] = y * rad;
      sp[i * 3 + 2] = Math.sin(th) * r * rad;
    }
    const sg = new THREE.BufferGeometry();
    sg.setAttribute('position', new THREE.BufferAttribute(sp, 3));
    this.stars = new THREE.Points(sg, new THREE.PointsMaterial({
      color: 0xdfe8ff, size: 2.2, sizeAttenuation: false, transparent: true, opacity: 0, depthWrite: false, fog: false,
    }));
    this.scene.add(this.stars);

    // sun and moon
    this.sunMesh = new THREE.Mesh(new THREE.SphereGeometry(7, 16, 12), new THREE.MeshBasicMaterial({ color: 0xffe3a6, fog: false }));
    this.sunMesh.position.set(1, 0.5, 0).normalize().multiplyScalar(R * 3.5);
    this.scene.add(this.sunMesh);
    this.moonMesh = new THREE.Mesh(new THREE.SphereGeometry(4.5, 14, 10), new THREE.MeshBasicMaterial({ color: 0xdbe6ff, fog: false }));
    this.scene.add(this.moonMesh);
  }

  buildLighting() {
    this.ambient = new THREE.HemisphereLight(0xbfd8ff, 0x584a34, 0.55);
    this.scene.add(this.ambient);
    this.sunLight = new THREE.DirectionalLight(0xfff4d6, 1.0);
    this.sunLight.position.set(R * 2, R * 0.6, R * 2);
    this.scene.add(this.sunLight);
  }

  buildClouds() {
    const group = new THREE.Group();
    // one cloud = a cluster of flattened spheres
    const lobes = [[0, 0, 0, 1], [0.9, 0.08, 0.15, 0.72], [-0.85, 0.02, -0.1, 0.68], [0.15, 0.22, 0.7, 0.6], [-0.2, 0.18, -0.65, 0.55]];
    const parts = lobes.map(([x, y, z, r]) => {
      const g = new THREE.SphereGeometry(1, 7, 5);
      g.scale(r, r * 0.5, r);
      g.translate(x, y, z);
      g.deleteAttribute('uv');
      return g.index ? g.toNonIndexed() : g;
    });
    const geo = mergeGeometries(parts, false);
    const mat = new THREE.MeshBasicMaterial({ color: 0xf8fbff, transparent: true, opacity: 0.92, depthWrite: false, fog: false });
    const rng = mkRng(31);
    const puffs = 10;
    const im = new THREE.InstancedMesh(geo, mat, puffs);
    const m = new THREE.Matrix4();
    const q = new THREE.Quaternion();
    const scale = new THREE.Vector3();
    const p = new THREE.Vector3();
    for (let i = 0; i < puffs; i++) {
      const y = (rng(i) - 0.5) * 2;
      const r = Math.sqrt(Math.max(0, 1 - y * y));
      const th = rng(i + 99) * Math.PI * 2;
      const rad = R + 105 + rng(i + 7) * 45;
      p.set(Math.cos(th) * r, y * 0.85, Math.sin(th) * r).normalize().multiplyScalar(rad);
      const s = 7 + rng(i + 13) * 6;
      scale.set(s, s, s);
      q.setFromUnitVectors(UP, p.clone().normalize());
      m.compose(p, q, scale);
      im.setMatrixAt(i, m);
    }
    im.instanceMatrix.needsUpdate = true;
    group.add(im);
    this.scene.add(group);
    this.clouds = group;
  }

  populate() {
    const rng = mkRng(7);
    const phi = Math.PI * (3 - Math.sqrt(5));
    const N = 2200;
    const treeBuf = { oak: [], pine: [], birch: [] };
    const bushBuf = [];
    const grassBuf = [];
    const fernBuf = [];
    const flowerBuf = [];
    const mushroomBuf = [];

    const addMat = (buf, d, h, yaw, s, lift = 0) => {
      const pos = d.clone().multiplyScalar(R + h + lift);
      const q = new THREE.Quaternion().setFromUnitVectors(UP, d);
      q.multiply(new THREE.Quaternion().setFromAxisAngle(UP, yaw));
      buf.push(new THREE.Matrix4().compose(pos, q, new THREE.Vector3(s, s, s)));
      return pos;
    };

    /* trees: evenly spaced, rooted into the ground, one size band per type */
    const spacing = 4.6;
    const cellK = 1 / (spacing / R);
    const treeCells = new Map();
    const plantTree = (type, d, h, yaw, s) => {
      const pos = d.clone().multiplyScalar(R + h - 0.18 * s); // sink the trunk base into the soil
      const cx = Math.floor(pos.x * cellK), cy = Math.floor(pos.y * cellK), cz = Math.floor(pos.z * cellK);
      for (let ax = -1; ax <= 1; ax++) for (let ay = -1; ay <= 1; ay++) for (let az = -1; az <= 1; az++) {
        const bucket = treeCells.get(`${cx + ax},${cy + ay},${cz + az}`);
        if (!bucket) continue;
        for (const p of bucket) if (p.distanceToSquared(pos) < spacing * spacing) return false;
      }
      const key = `${cx},${cy},${cz}`;
      if (!treeCells.has(key)) treeCells.set(key, []);
      treeCells.get(key).push(pos);
      const q = new THREE.Quaternion().setFromUnitVectors(UP, d)
        .multiply(new THREE.Quaternion().setFromAxisAngle(UP, yaw));
      treeBuf[type].push(new THREE.Matrix4().compose(pos, q, new THREE.Vector3(s, s, s)));
      return true;
    };
    const treeScale = (type, r) => type === 'pine' ? 1.02 + r * 0.18 : (type === 'birch' ? 0.92 + r * 0.16 : 0.94 + r * 0.18);

    for (let i = 0; i < N; i++) {
      const y = 1 - ((i + 0.5) / N) * 2;
      const rr = Math.sqrt(Math.max(0, 1 - y * y));
      const th = phi * i + rng(i) * 0.22;
      const d = new THREE.Vector3(Math.cos(th) * rr, y, Math.sin(th) * rr).normalize();
      const h = this.groundH(d);
      if (h < 0.7) continue;
      const forest = fbm(d.x * 3.4 + 21.2, d.y * 3.4 + 5.9, d.z * 3.4 + 13.1, 3); // same field as the terrain tint
      const dry = fbm(d.x * 2.1 + 41.5, d.y * 2.1 + 17.3, d.z * 2.1 + 29.7, 3);
      const nearSpawn = d.dot(SPAWN) > 0.982;
      const sl = slopeAt(d);

      // --- trees: clustered by the forest field, thinner in dry grassland ---
      if (sl < 1.1 && h < 15 && (forest > 0.06 || (nearSpawn && rng(i + 3) > 0.55))
        && (dry < 0.34 || rng(i + 4) > 0.78)) {
        if (rng(i + 11) > 0.35) {
          const n = vnoise(d.x * 5.5 + 3.3, d.y * 5.5 + 1.7, d.z * 5.5 + 9.9);
          let type = forest > 0.42 && h > 6 ? 'pine' : (n > 0.62 ? 'birch' : 'oak');
          if (n < 0.2 && h < 9) type = 'pine';
          if (h < 4 && n > 0.4) type = 'birch';
          plantTree(type, d, h, rng(i + 5) * Math.PI * 2, treeScale(type, rng(i + 21)));
        }
        // undergrowth near forests
        if (rng(i + 31) > 0.7) addMat(bushBuf, d, h, rng(i + 41) * 6.28, 0.6 + rng(i + 51) * 0.7, -0.05);
        if (rng(i + 61) > 0.55) addMat(fernBuf, d, h, rng(i + 71) * 6.28, 0.7 + rng(i + 81) * 0.6, -0.02);
        if (rng(i + 91) > 0.7) addMat(mushroomBuf, d, h, rng(i + 101) * 6.28, 0.6 + rng(i + 111) * 0.8, -0.01);
      }

      // --- meadow plants everywhere that is flat and green ---
      if (sl < 1.3 && h > 0.8 && h < 13) {
        if (rng(i + 121) > 0.42) addMat(grassBuf, d, h, rng(i + 131) * 6.28, 0.75 + rng(i + 141) * 0.7, -0.04);
        if (rng(i + 151) > 0.86) addMat(flowerBuf, d, h, rng(i + 161) * 6.28, 0.8 + rng(i + 171) * 0.6, 0);
        if (nearSpawn && rng(i + 181) > 0.5) addMat(grassBuf, d, h, rng(i + 191) * 6.28, 0.9 + rng(i + 201) * 0.5, -0.04);
      }
    }

    // --- dense meadow and a small grove around the spawn point (first view) ---
    const t1 = new THREE.Vector3().crossVectors(UP, SPAWN);
    if (t1.lengthSq() < 1e-6) t1.set(1, 0, 0);
    t1.normalize();
    const t2 = new THREE.Vector3().crossVectors(SPAWN, t1).normalize();
    const nearDir = (a, r) => SPAWN.clone()
      .addScaledVector(t1, Math.cos(a) * r / R)
      .addScaledVector(t2, Math.sin(a) * r / R).normalize();

    const meadowCount = this.quality === 'low' ? 3000 : 7500;
    for (let i = 0; i < meadowCount; i++) {
      const a = rng(i + 500) * Math.PI * 2;
      const r = 0.9 + Math.pow(rng(i + 600), 0.7) * 88; // denser right at the player
      const d = nearDir(a, r);
      const h = this.groundH(d);
      if (h < 0.5) continue;
      const roll = rng(i + 710);
      if (roll > 0.18) addMat(grassBuf, d, h, rng(i + 700) * 6.28, 0.85 + rng(i + 800) * 0.6, -0.04);
      if (roll < 0.035) addMat(flowerBuf, d, h, rng(i + 760) * 6.28, 0.9 + rng(i + 770) * 0.5, 0);
      if (roll > 0.90) addMat(fernBuf, d, h, rng(i + 780) * 6.28, 0.8 + rng(i + 790) * 0.5, -0.02);
      if (roll > 0.955) addMat(bushBuf, d, h, rng(i + 795) * 6.28, 0.7 + rng(i + 796) * 0.5, -0.05);
    }
    // scenic grove directly in front of the first-person view
    const viewDir = new THREE.Vector3().crossVectors(UP, SPAWN).normalize();
    const viewSide = new THREE.Vector3().crossVectors(SPAWN, viewDir).normalize();
    for (let i = 0; i < 200; i++) {
      const a = (rng(i + 1200) - 0.5) * 3.0;
      const r = 0.02 + Math.sqrt(rng(i + 1210)) * 0.26;
      const d = SPAWN.clone().multiplyScalar(Math.cos(r))
        .addScaledVector(viewDir, Math.cos(a) * Math.sin(r))
        .addScaledVector(viewSide, Math.sin(a) * Math.sin(r)).normalize();
      const h = this.groundH(d);
      if (h < 6) continue;
      let type = 'oak';
      const roll = rng(i + 1230);
      if (roll < 0.3) type = 'birch'; else if (roll > 0.82) type = 'pine';
      plantTree(type, d, h, rng(i + 1250) * Math.PI * 2, treeScale(type, rng(i + 1240)));
      if (rng(i + 1260) > 0.5) addMat(bushBuf, d, h + 0.2, rng(i + 1270) * 6.28, 0.7 + rng(i + 1280) * 0.5, -0.05);
    }

    // ferns and boulders near the start, for close-up detail
    for (let i = 0; i < 90; i++) {
      const a = rng(i + 1310) * Math.PI * 2;
      const r = 8 + Math.sqrt(rng(i + 1320)) * 45;
      const d = nearDir(a, r);
      const h = this.groundH(d);
      if (h < 0.8) continue;
      addMat(fernBuf, d, h, rng(i + 1330) * 6.28, 0.9 + rng(i + 1340) * 0.7, -0.02);
      if (rng(i + 1350) > 0.55) addMat(flowerBuf, d, h, rng(i + 1360) * 6.28, 1.0 + rng(i + 1370) * 0.5, 0);
    }
    const boulderGeo = new THREE.DodecahedronGeometry(1, 0);
    const boulderMat = new THREE.MeshLambertMaterial({ color: 0x8b887f });
    for (let i = 0; i < 9; i++) {
      const a = rng(i + 1410) * Math.PI * 2;
      const r = 9 + Math.sqrt(rng(i + 1420)) * 40;
      const d = nearDir(a, r);
      const h = this.groundH(d);
      if (h < 0.8) continue;
      const size = 0.6 + rng(i + 1430) * 0.9;
      const mesh = new THREE.Mesh(boulderGeo, boulderMat);
      mesh.scale.set(size, size * 0.75, size);
      mesh.position.copy(d).multiplyScalar(R + h + size * 0.25);
      this.orientToNormal(mesh, d);
      mesh.rotateY(rng(i + 1440) * 6.28);
      this.scene.add(mesh);
      this.collidables.push(mesh);
      this.resourceNodes.push({ pos: mesh.position.clone(), type: 'stone', hp: 4, mesh, depleted: false, kind: 'rock', normal: d.clone() });
    }

    // a few trees close to the start so the forest is in view
    for (let i = 0; i < 70; i++) {
      const a = rng(i + 860) * Math.PI * 2;
      const r = 14 + Math.sqrt(rng(i + 870)) * 62;
      const d = nearDir(a, r);
      const h = this.groundH(d);
      if (h < 0.8) continue;
      if (slopeAt(d) > 2.2) continue;
      const roll = rng(i + 880);
      if (roll < 0.55) {
        const type = roll < 0.18 ? 'pine' : (roll < 0.33 ? 'birch' : 'oak');
        plantTree(type, d, h, rng(i + 900) * Math.PI * 2, treeScale(type, rng(i + 890)));
      } else if (roll < 0.85) {
        addMat(bushBuf, d, h, rng(i + 910) * 6.28, 0.7 + rng(i + 920) * 0.5, -0.05);
      }
    }

    // --- trees: real models close up, cheap silhouettes in the distance ---
    const treeGeo = {
      oak: (this.models && this.models.oak) || makeOakFallback(),
      pine: (this.models && this.models.pine) || makePineFallback(),
      birch: (this.models && this.models.birch) || makeBirchFallback(),
    };
    const treeMat = new THREE.MeshLambertMaterial({ vertexColors: true });
    const low = this.quality === 'low';
    this.nearDist = low ? 120 : 200;
    this.farDist = low ? 440 : 620;
    for (const type of ['oak', 'pine', 'birch']) {
      const list = treeBuf[type];
      const nearIM = new THREE.InstancedMesh(treeGeo[type], treeMat, Math.max(1, list.length));
      const farIM = new THREE.InstancedMesh(farTreeGeometry(type), treeMat, Math.max(1, list.length));
      for (const [im, tag] of [[nearIM, 'near'], [farIM, 'far']]) {
        im.name = 'tree_' + type + '_' + tag;
        im.count = 0;
        im.frustumCulled = false;
        im.userData.treeMap = [];
        this.scene.add(im);
        this.collidables.push(im);
        this.instancedTrees.push(im);
        this.treeMeshes.push(im);
      }
      list.forEach((m) => {
        const pos = new THREE.Vector3().setFromMatrixPosition(m);
        const node = {
          pos, type: 'wood', hp: 3, mesh: null, instanceId: -1,
          matrix: m.clone(), depleted: false, kind: 'tree', normal: pos.clone().normalize(),
        };
        this.resourceNodes.push(node);
        this.treeItems.push({ node, nearIM, farIM, isNear: false });
      });
    }

    const leafMat = new THREE.MeshLambertMaterial({ vertexColors: true });
    const makeIM = (geo, list, name, mat = leafMat) => {
      if (!list.length) return;
      const im = new THREE.InstancedMesh(geo, mat, list.length);
      list.forEach((m, i) => im.setMatrixAt(i, m));
      im.instanceMatrix.needsUpdate = true;
      im.frustumCulled = false;
      im.name = name;
      this.scene.add(im);
    };
    makeIM(makeBush(), bushBuf, 'bushes');
    makeIM(makeGrassTuft(), grassBuf, 'grass', new THREE.MeshLambertMaterial({ vertexColors: true }));
    makeIM(makeFern(), fernBuf, 'ferns');
    const flowerIM = new THREE.InstancedMesh(makeFlower(), new THREE.MeshLambertMaterial({ vertexColors: true }), Math.max(1, flowerBuf.length));
    const flowerColors = [0xffd95e, 0xff8fb1, 0xffffff, 0xb18cff, 0xff9a5a];
    flowerBuf.forEach((m, i) => {
      flowerIM.setMatrixAt(i, m);
      flowerIM.setColorAt(i, new THREE.Color(flowerColors[i % flowerColors.length]));
    });
    flowerIM.instanceMatrix.needsUpdate = true;
    if (flowerIM.instanceColor) flowerIM.instanceColor.needsUpdate = true;
    flowerIM.frustumCulled = false;
    flowerIM.count = flowerBuf.length;
    this.scene.add(flowerIM);
    makeIM(makeMushroom(), mushroomBuf, 'mushrooms');

    // --- rocks and ore (separate meshes so they can be mined) ---
    const rockGeo = new THREE.DodecahedronGeometry(1, 0);
    const rockMat = new THREE.MeshLambertMaterial({ color: 0x8d8a82 });
    for (let i = 0; i < 110; i++) {
      const y = (rng(i * 3 + 2) - 0.5) * 2;
      const rr = Math.sqrt(Math.max(0, 1 - y * y));
      const th = rng(i * 7 + 4) * Math.PI * 2;
      const d = new THREE.Vector3(Math.cos(th) * rr, y, Math.sin(th) * rr).normalize();
      const h = this.groundH(d);
      if (h < 0.5 || h > 17) continue;
      if (slopeAt(d) > 1.6) continue;
      const size = 0.45 + rng(i * 11 + 5) * 1.1;
      const mesh = new THREE.Mesh(rockGeo, rockMat);
      mesh.scale.set(size, size * 0.8, size);
      mesh.position.copy(d).multiplyScalar(R + h + size * 0.3);
      this.orientToNormal(mesh, d);
      mesh.rotateY(rng(i + 900) * 6.28);
      this.scene.add(mesh);
      this.collidables.push(mesh);
      this.resourceNodes.push({ pos: mesh.position.clone(), type: 'stone', hp: 4, mesh, depleted: false, kind: 'rock', normal: d.clone() });
    }

    const oreColors = { coal: 0x2a2a2e, iron: 0xb0713f, copper: 0xc97a3a, gold: 0xf3c85a };
    const oreGeo = new THREE.DodecahedronGeometry(0.62, 0);
    const oreMats = {};
    for (const k of Object.keys(oreColors)) oreMats[k] = new THREE.MeshLambertMaterial({ color: oreColors[k], emissive: new THREE.Color(oreColors[k]).multiplyScalar(0.12) });
    const ores = ['coal', 'iron', 'copper', 'gold'];
    for (let i = 0; i < 60; i++) {
      const y = (rng(i * 5 + 9) - 0.5) * 2;
      const rr = Math.sqrt(Math.max(0, 1 - y * y));
      const th = rng(i * 13 + 6) * Math.PI * 2;
      const d = new THREE.Vector3(Math.cos(th) * rr, y, Math.sin(th) * rr).normalize();
      const h = this.groundH(d);
      if (h < 0.5 || h > 17) continue;
      const type = ores[Math.floor(rng(i * 17 + 3) * ores.length)];
      const mesh = new THREE.Mesh(oreGeo, oreMats[type]);
      mesh.position.copy(d).multiplyScalar(R + h + 0.35);
      this.orientToNormal(mesh, d);
      this.scene.add(mesh);
      this.collidables.push(mesh);
      this.resourceNodes.push({ pos: mesh.position.clone(), type, hp: 5, mesh, depleted: false, kind: 'ore', normal: d.clone() });
    }

    // --- mines / landmarks ---
    const mineGeo = new THREE.BoxGeometry(1.8, 2.2, 1.0);
    const mineMat = new THREE.MeshLambertMaterial({ color: 0x3a3a4a });
    for (let i = 0; i < 6; i++) {
      const y = (rng(i * 23 + 1) - 0.5) * 2;
      const rr = Math.sqrt(Math.max(0, 1 - y * y));
      const th = rng(i * 29 + 8) * Math.PI * 2;
      const d = new THREE.Vector3(Math.cos(th) * rr, y, Math.sin(th) * rr).normalize();
      const h = this.groundH(d);
      if (h < 0.5) continue;
      const mesh = new THREE.Mesh(mineGeo, mineMat);
      mesh.position.copy(d).multiplyScalar(R + h + 1.1);
      this.orientToNormal(mesh, d);
      this.scene.add(mesh);
      this.collidables.push(mesh);
    }

    // --- fireflies over the forest at night ---
    const ffCount = 160;
    const fp = new Float32Array(ffCount * 3);
    for (let i = 0; i < ffCount; i++) {
      const y = (rng(i * 37 + 2) - 0.5) * 2;
      const rr = Math.sqrt(Math.max(0, 1 - y * y));
      const th = rng(i * 41 + 5) * Math.PI * 2;
      const d = new THREE.Vector3(Math.cos(th) * rr, y, Math.sin(th) * rr).normalize();
      const h = Math.max(1, this.groundH(d));
      fp[i * 3] = d.x * (R + h + 1.2);
      fp[i * 3 + 1] = d.y * (R + h + 1.2);
      fp[i * 3 + 2] = d.z * (R + h + 1.2);
    }
    const fg = new THREE.BufferGeometry();
    fg.setAttribute('position', new THREE.BufferAttribute(fp, 3));
    this.fireflies = new THREE.Points(fg, new THREE.PointsMaterial({
      color: 0xffe27a, size: 2.4, transparent: true, opacity: 0, depthWrite: false, blending: THREE.AdditiveBlending, fog: false,
    }));
    this.scene.add(this.fireflies);
  }

  orientToNormal(mesh, d) {
    mesh.quaternion.setFromUnitVectors(UP, d);
  }

  setNodeVisible(node, visible) {
    if (node.kind === 'tree') {
      node.depleted = !visible;
      this.rebuildTreeLOD(true);
      return;
    }
    if (node.mesh) node.mesh.visible = visible;
  }

  /* map a raycast hit on a tree instance back to its resource node */
  nodeFromHit(target) {
    const mesh = target.object;
    if (mesh && mesh.isInstancedMesh && mesh.userData.treeMap) {
      return mesh.userData.treeMap[target.instanceId] || null;
    }
    return this.resourceNodes.find((n) => n.mesh === mesh) || null;
  }

  setLodCamera(camera) {
    this.lodCamera = camera;
    this.lodCamPos = null;
    this.rebuildTreeLOD(true);
  }

  /* put every tree into the near (real model) or far (silhouette) set */
  rebuildTreeLOD(force = false) {
    const cam = this.lodCamera;
    if (!cam) return;
    const p = cam.position;
    const near2 = this.nearDist * this.nearDist;
    const far2 = this.farDist * this.farDist;
    const nearLimit = this.nearDist * 1.15;
    const counts = new Map();
    for (const im of this.treeMeshes) { counts.set(im, 0); im.userData.treeMap.length = 0; }
    for (const item of this.treeItems) {
      const node = item.node;
      if (node.depleted) continue;
      const d2 = p.distanceToSquared(node.pos);
      if (item.isNear ? d2 < nearLimit * nearLimit : d2 < near2) item.isNear = true;
      else item.isNear = false;
      const im = item.isNear ? item.nearIM : item.farIM;
      if (!item.isNear && d2 > far2) continue;
      const n = counts.get(im);
      im.setMatrixAt(n, node.matrix);
      im.userData.treeMap[n] = node;
      node.mesh = im;
      node.instanceId = n;
      counts.set(im, n + 1);
    }
    for (const [im, n] of counts) {
      im.count = n;
      if (n > 0) im.instanceMatrix.needsUpdate = true;
    }
  }

  placeBlock(pos, normal, type) {
    const colors = { wood: 0x8b5a2b, stone: 0x9a9a9a, brick: 0xb04a2a, glass: 0x9fd6ff, metal: 0xaaaaaa, leaf: 0x3f9a4a, sapling: 0x3f9a4a };
    const geo = new THREE.BoxGeometry(1, 1, 1);
    const mat = new THREE.MeshLambertMaterial({ color: colors[type] || 0xffffff, transparent: type === 'glass', opacity: type === 'glass' ? 0.6 : 1 });
    const mesh = new THREE.Mesh(geo, mat);
    mesh.position.copy(pos);
    if (normal) this.orientToNormal(mesh, normal.clone().normalize());
    this.scene.add(mesh);
    this.collidables.push(mesh);
    const k = this.key(pos.x, pos.y, pos.z);
    this.blocks.set(k, { type, mesh, normal: normal ? normal.clone() : null });
    if (this.physics && this.physics.ready) {
      const pid = this.physics.addStatic(pos, { x: 1, y: 1, z: 1 });
      this.physics.attachMesh(pid, mesh);
      mesh.userData.physicsId = pid;
    }
    return mesh;
  }

  removeBlock(pos) {
    let best = null, bestD = 1.5;
    for (const [k, b] of this.blocks) {
      const dd = b.mesh.position.distanceTo(pos);
      if (dd < bestD) { bestD = dd; best = { k, b }; }
    }
    if (!best) return null;
    if (best.b.mesh.userData && best.b.mesh.userData.physicsId) { this.physics && this.physics.remove(best.b.mesh.userData.physicsId); }
    this.scene.remove(best.b.mesh);
    const idx = this.collidables.indexOf(best.b.mesh);
    if (idx >= 0) this.collidables.splice(idx, 1);
    this.blocks.delete(best.k);
    return best.b.type;
  }

  getBlock(pos) {
    return this.blocks.get(this.key(pos.x, pos.y, pos.z));
  }

  update(dt, sunSpeed = 0.004, camera = null) {
    if (camera) {
      if (this.lodCamera !== camera) this.setLodCamera(camera);
      this.lodTimer += dt;
      const moved = !this.lodCamPos || camera.position.distanceToSquared(this.lodCamPos) > 16;
      if (this.lodTimer > 0.35 && moved) {
        this.lodTimer = 0;
        this.lodCamPos = camera.position.clone();
        this.rebuildTreeLOD();
      }
    }
    this.time += dt * sunSpeed;
    const a = this.time;
    const sunDir = new THREE.Vector3(Math.cos(a) * 0.6, Math.sin(a) * 0.9, Math.sin(a) * 0.8).normalize();
    this.sunLight.position.copy(sunDir).multiplyScalar(R * 3);
    this.sunMesh.position.copy(sunDir).multiplyScalar(R * 3.5);
    this.moonMesh.position.copy(sunDir).multiplyScalar(-R * 3.5);

    const h = sunDir.y;
    const dayTop = new THREE.Color(0x3f7fd4), dayBot = new THREE.Color(0xc7e4f7);
    const duskTop = new THREE.Color(0x2c3a68), duskBot = new THREE.Color(0xff9a5a);
    const nightTop = new THREE.Color(0x040814), nightBot = new THREE.Color(0x0e1830);
    const top = new THREE.Color(), bot = new THREE.Color();
    if (h > 0.28) {
      top.copy(dayTop); bot.copy(dayBot);
    } else if (h > 0.02) {
      const t = (h - 0.02) / 0.26;
      top.copy(duskTop).lerp(dayTop, t); bot.copy(duskBot).lerp(dayBot, t);
    } else if (h > -0.2) {
      const t = (h + 0.2) / 0.22;
      top.copy(nightTop).lerp(duskTop, t); bot.copy(nightBot).lerp(duskBot, t);
    } else {
      top.copy(nightTop); bot.copy(nightBot);
    }
    if (this.skyUniforms) { this.skyUniforms.top.value.copy(top); this.skyUniforms.bottom.value.copy(bot); }
    this.scene.background = bot.clone();
    if (this.scene.fog) this.scene.fog.color.copy(bot);

    const intensity = Math.max(0.08, h * 0.85 + 0.22);
    this.sunLight.intensity = intensity;
    if (h < 0.2) this.sunLight.color.set(0xffa060); else this.sunLight.color.set(0xfff4d6);
    this.ambient.intensity = 0.18 + Math.max(0, h) * 0.42;
    if (this.stars) this.stars.material.opacity = Math.max(0, Math.min(1, -h * 3.2));
    if (this.fireflies) this.fireflies.material.opacity = Math.max(0, Math.min(0.9, -h * 2.2));
    if (this.clouds) this.clouds.rotation.y += dt * 0.01;
  }
}

function makeGroundTexture() {
  const size = 256;
  const c = document.createElement('canvas');
  c.width = c.height = size;
  const ctx = c.getContext('2d');
  // soft soil patches
  const rnd = (() => { let s = 12345; return () => ((s = (s * 16807) % 2147483647) / 2147483647); })();
  ctx.fillStyle = '#f4f4ec';
  ctx.fillRect(0, 0, size, size);
  for (let i = 0; i < 160; i++) {
    const x = rnd() * size, y = rnd() * size, r = 4 + rnd() * 14;
    const g = ctx.createRadialGradient(x, y, 0, x, y, r);
    const dark = rnd() > 0.5;
    g.addColorStop(0, dark ? 'rgba(118,114,86,0.22)' : 'rgba(255,255,238,0.20)');
    g.addColorStop(1, 'rgba(255,255,255,0)');
    ctx.fillStyle = g;
    ctx.beginPath(); ctx.arc(x, y, r, 0, Math.PI * 2); ctx.fill();
  }
  // fine grain and tiny blades
  for (let i = 0; i < 5200; i++) {
    const x = Math.floor(rnd() * size), y = Math.floor(rnd() * size);
    const v = 150 + Math.floor(rnd() * 105);
    ctx.fillStyle = `rgba(${v},${v + 6},${Math.floor(v * 0.88)},0.55)`;
    if (rnd() > 0.78) ctx.fillRect(x, y, 1, 2); else ctx.fillRect(x, y, 1, 1);
  }
  // faint pebbles
  for (let i = 0; i < 90; i++) {
    const x = rnd() * size, y = rnd() * size, r = 1 + rnd() * 2.2;
    ctx.fillStyle = `rgba(140,138,128,${0.25 + rnd() * 0.3})`;
    ctx.beginPath(); ctx.arc(x, y, r, 0, Math.PI * 2); ctx.fill();
  }
  const tex = new THREE.CanvasTexture(c);
  tex.wrapS = tex.wrapT = THREE.RepeatWrapping;
  tex.repeat.set(168, 84); // about 15 units per tile, one terrain quad
  tex.anisotropy = 4;
  tex.colorSpace = THREE.SRGBColorSpace;
  return tex;
}

/* one cheap silhouette per tree type, for trees far from the camera */
function farTreeGeometry(type) {
  if (type === 'pine') {
    return mergeParts([
      colorize(new THREE.CylinderGeometry(0.16, 0.24, 1.4, 4, 1, true).translate(0, 0.7, 0), 0x3a2a1a),
      colorize(new THREE.ConeGeometry(1.25, 4.9, 5).translate(0, 3.2, 0), 0x1d4a29),
      colorize(new THREE.ConeGeometry(0.9, 2.4, 5).translate(0, 4.6, 0), 0x245731),
    ]);
  }
  if (type === 'birch') {
    return mergeParts([
      colorize(new THREE.CylinderGeometry(0.11, 0.16, 2.6, 4, 1, true).translate(0, 1.3, 0), 0xcfccc2),
      colorize(new THREE.IcosahedronGeometry(0.98, 0).scale(0.95, 1.35, 0.95).translate(0, 3.5, 0), 0x5c9440),
    ]);
  }
  return mergeParts([
    colorize(new THREE.CylinderGeometry(0.2, 0.3, 2.4, 4, 1, true).translate(0, 1.2, 0), 0x4d3119),
    colorize(new THREE.IcosahedronGeometry(1.3, 0).scale(1.1, 0.95, 1.05).translate(0, 3.0, 0), 0x2f6a31),
  ]);
}

/* procedural fallbacks, used only if the Forma GLB models cannot load */
function makeOakFallback() {
  return mergeParts([
    colorize(new THREE.CylinderGeometry(0.2, 0.3, 2.4, 7).translate(0, 1.2, 0), 0x53341d),
    colorize(new THREE.IcosahedronGeometry(1.3, 1).translate(0, 3.0, 0), 0x347335),
    colorize(new THREE.IcosahedronGeometry(1.0, 1).translate(0.9, 2.6, 0.2), 0x3c7d3a),
  ]);
}
function makePineFallback() {
  return mergeParts([
    colorize(new THREE.CylinderGeometry(0.14, 0.22, 2.0, 7).translate(0, 1.0, 0), 0x4a2f1a),
    colorize(new THREE.ConeGeometry(1.45, 2.3, 8).translate(0, 2.1, 0), 0x1f4d2c),
    colorize(new THREE.ConeGeometry(1.1, 2.0, 8).translate(0, 3.3, 0), 0x24572f),
    colorize(new THREE.ConeGeometry(0.75, 1.7, 8).translate(0, 4.4, 0), 0x2a6034),
  ]);
}
function makeBirchFallback() {
  return mergeParts([
    colorize(new THREE.CylinderGeometry(0.1, 0.16, 3.4, 6).translate(0, 1.7, 0), 0xdad7cc),
    colorize(new THREE.IcosahedronGeometry(1.0, 1).translate(0, 3.8, 0), 0x659b3c),
  ]);
}
