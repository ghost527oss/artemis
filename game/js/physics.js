import * as THREE from 'three';

const JOLT_URL = 'https://cdn.jsdelivr.net/npm/jolt-physics@1.1.2/dist/jolt-physics.wasm-compat.js';

export class Physics {
  constructor() {
    this.Jolt = null;
    this.jolt = null;
    this.system = null;
    this.bodyInterface = null;
    this.ready = false;
    this.bodies = new Map(); // id -> { body, mesh, dynamic, mass }
    this._nextId = 1;
    this.gravity = 14;
  }

  async init() {
    try {
      const mod = await import(JOLT_URL);
      this.Jolt = await mod.default();
      const Jolt = this.Jolt;
      const settings = new Jolt.JoltSettings();
      // zero gravity; we apply radial gravity manually for dynamic bodies
      settings.mGravity = new Jolt.Vec3(0, 0, 0);
      const LAYER_NON_MOVING = 0, LAYER_MOVING = 1, NUM_OBJECT_LAYERS = 2, NUM_BROAD = 2;
      const objectFilter = new Jolt.ObjectLayerPairFilterTable(NUM_OBJECT_LAYERS);
      objectFilter.EnableCollision(LAYER_NON_MOVING, LAYER_MOVING);
      objectFilter.EnableCollision(LAYER_MOVING, LAYER_MOVING);
      const BP0 = new Jolt.BroadPhaseLayer(0);
      const BP1 = new Jolt.BroadPhaseLayer(1);
      const bpInterface = new Jolt.BroadPhaseLayerInterfaceTable(NUM_OBJECT_LAYERS, NUM_BROAD);
      bpInterface.MapObjectToBroadPhaseLayer(LAYER_NON_MOVING, BP0);
      bpInterface.MapObjectToBroadPhaseLayer(LAYER_MOVING, BP1);
      settings.mObjectLayerPairFilter = objectFilter;
      settings.mBroadPhaseLayerInterface = bpInterface;
      settings.mObjectVsBroadPhaseLayerFilter = new Jolt.ObjectVsBroadPhaseLayerFilterTable(bpInterface, NUM_BROAD, objectFilter, NUM_OBJECT_LAYERS);
      this.jolt = new Jolt.JoltInterface(settings);
      Jolt.destroy(settings);
      this.system = this.jolt.GetPhysicsSystem();
      this.bodyInterface = this.system.GetBodyInterface();
      // static planet sphere as ground
      try {
        const R = 400;
        const groundShape = new Jolt.SphereShape(R, null);
        const groundSettings = new Jolt.BodyCreationSettings(groundShape, new Jolt.RVec3(0,0,0), new Jolt.Quat(0,0,0,1), Jolt.EMotionType_Static, LAYER_NON_MOVING);
        const ground = this.bodyInterface.CreateBody(groundSettings);
        Jolt.destroy(groundSettings);
        this.bodyInterface.AddBody(ground.GetID(), Jolt.EActivation_DontActivate);
      } catch (e) { console.warn('ground body err', e); }
      this.ready = true;
      this.LAYER_NON_MOVING = LAYER_NON_MOVING;
      this.LAYER_MOVING = LAYER_MOVING;
      return true;
    } catch (e) {
      console.warn('Jolt failed to load:', e);
      this.ready = false;
      return false;
    }
  }

  _makeBody(pos, size, mass) {
    const Jolt = this.Jolt;
    const shape = new Jolt.BoxShape(new Jolt.Vec3(size.x/2, size.y/2, size.z/2), 0.05, null);
    const motion = mass > 0 ? Jolt.EMotionType_Dynamic : Jolt.EMotionType_Static;
    const layer = mass > 0 ? this.LAYER_MOVING : this.LAYER_NON_MOVING;
    const cs = new Jolt.BodyCreationSettings(shape, new Jolt.RVec3(pos.x, pos.y, pos.z), new Jolt.Quat(0,0,0,1), motion, layer);
    cs.mRestitution = 0.0;
    cs.mFriction = 0.8;
    const body = this.bodyInterface.CreateBody(cs);
    Jolt.destroy(cs);
    this.bodyInterface.AddBody(body.GetID(), Jolt.EActivation_Activate);
    if (mass > 0) {
      try {
        const mp = body.GetMotionProperties();
        const shapeMass = shape.GetMassProperties();
        mp.ScaleToMass(mass, shapeMass);
        mp.SetLinearDamping(0.6);
        mp.SetAngularDamping(0.6);
      } catch (e) {
        try { body.GetMotionProperties().SetInverseMass(1/mass); } catch (e2) {}
      }
    }
    try { this.bodyInterface.ActivateBody(body.GetID()); } catch (e) {}
    return body;
  }

  addStatic(pos, size = {x:1,y:1,z:1}) {
    if (!this.ready) return null;
    const body = this._makeBody(pos, size, 0);
    const id = this._nextId++;
    this.bodies.set(id, { body, mesh: null, dynamic: false, mass: 0, size });
    return id;
  }

  addDynamic(pos, size = {x:0.4,y:0.4,z:0.4}, mass = 1) {
    if (!this.ready) return null;
    const body = this._makeBody(pos, size, mass);
    const id = this._nextId++;
    this.bodies.set(id, { body, mesh: null, dynamic: true, mass, size });
    return id;
  }

  attachMesh(id, mesh) {
    const e = this.bodies.get(id);
    if (e) e.mesh = mesh;
  }

  remove(id) {
    if (!this.ready || id == null) return;
    const e = this.bodies.get(id);
    if (!e) return;
    try { this.bodyInterface.RemoveBody(e.body.GetID()); this.bodyInterface.DestroyBody(e.body.GetID()); } catch (err) {}
    this.bodies.delete(id);
  }

  step(dt, playerPos) {
    if (!this.ready) return;
    const Jolt = this.Jolt;
    // apply radial gravity to dynamic bodies
    for (const [id, e] of this.bodies) {
      if (!e.dynamic) continue;
      const pos = e.body.GetPosition();
      const px = pos.GetX(), py = pos.GetY(), pz = pos.GetZ();
      const len = Math.sqrt(px*px+py*py+pz*pz) || 1;
      const fx = -px/len * e.mass * this.gravity;
      const fy = -py/len * e.mass * this.gravity;
      const fz = -pz/len * e.mass * this.gravity;
      try { e.body.AddForce(new Jolt.Vec3(fx, fy, fz)); } catch (err) {}
    }
    try { this.jolt.Step(Math.min(dt, 1/30), 1); } catch (err) { console.warn('step err', err); }
    // sync meshes
    for (const [id, e] of this.bodies) {
      if (!e.mesh) continue;
      const pos = e.body.GetPosition();
      const rot = e.body.GetRotation();
      e.mesh.position.set(pos.GetX(), pos.GetY(), pos.GetZ());
      e.mesh.quaternion.set(rot.GetX(), rot.GetY(), rot.GetZ(), rot.GetW());
    }
  }

  // returns array of dynamic body entries within radius of a point
  collectNear(point, radius, onCollect) {
    if (!this.ready) return;
    const toRemove = [];
    for (const [id, e] of this.bodies) {
      if (!e.dynamic || !e.mesh) continue;
      if (e.mesh.position.distanceTo(point) < radius) {
        if (onCollect) onCollect(e);
        toRemove.push(id);
      }
    }
    for (const id of toRemove) this.remove(id);
  }
}