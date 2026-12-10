import * as THREE from 'three';
import { R, elevation } from './world.js';

export class Player {
  constructor(camera, controls, world) {
    this.camera = camera;
    this.controls = controls;
    this.world = world;
    const sd = new THREE.Vector3(0.4,0.85,0.15).normalize();
    this.pos = sd.clone().multiplyScalar(R + Math.max(elevation(sd),4) + 1.5);
    this.verticalVel = 0;
    this.onGround = false;
    this.speed = 8;
    this.jump = 6;
    this.gravity = -14;
    this.sens = 0.0025;
    this.yaw = 0;
    this.pitch = 0;
    this.height = 1.7; // eye height, so the ground and plants read at a human scale
    this.keys = {};
    this.touchMove = { x: 0, y: 0 };
    window.addEventListener('keydown', e => this.keys[e.code]=true);
    window.addEventListener('keyup', e => this.keys[e.code]=false);
    const _rad = this.pos.clone().normalize();
    const _wu = new THREE.Vector3(0,1,0);
    let _tg = new THREE.Vector3().crossVectors(_wu, _rad);
    if (_tg.length() < 0.01) _tg = new THREE.Vector3(1,0,0);
    _tg.normalize();
    this.camera.up.copy(_rad);
    this.camera.position.copy(this.pos);
    this.camera.lookAt(this.pos.clone().add(_tg));
    this.camera.rotateX(-0.10); // look a little down at the meadow
  }

  look(dx, dy) {
    this.camera.rotateY(-dx * this.sens);
    this.camera.rotateX(-dy * this.sens);
    // clamp pitch
    const euler = new THREE.Euler().setFromQuaternion(this.camera.quaternion, 'YXZ');
    euler.x = Math.max(-1.2, Math.min(1.2, euler.x));
    this.camera.quaternion.setFromEuler(euler);
  }

  update(dt) {
    dt = Math.min(dt, 0.05);
    const k = this.keys;
    const radial = this.pos.clone().normalize();
    const camF = new THREE.Vector3();
    this.camera.getWorldDirection(camF);
    let tf = camF.clone().sub(radial.clone().multiplyScalar(camF.dot(radial)));
    if (tf.length() < 0.01) tf.set(1,0,0);
    tf.normalize();
    const right = new THREE.Vector3().crossVectors(radial, tf).normalize();

    let move = new THREE.Vector3();
    if (k['KeyW']) move.add(tf);
    if (k['KeyS']) move.sub(tf);
    if (k['KeyA']) move.sub(right);
    if (k['KeyD']) move.add(right);
    const tm = this.touchMove;
    if (tm && (Math.abs(tm.x) > 0.08 || Math.abs(tm.y) > 0.08)) {
      move.addScaledVector(tf, -tm.y).addScaledVector(right, tm.x);
    }
    if (move.length() > 1) move.normalize();
    if (move.length() > 0) move.normalize().multiplyScalar(this.speed);

    this.pos.addScaledVector(move, dt);

    this.verticalVel += this.gravity * dt;
    if (k['Space'] && this.onGround) { this.verticalVel = this.jump; this.onGround = false; }
    this.pos.addScaledVector(radial, this.verticalVel * dt);

    const newRadial = this.pos.clone().normalize();
    const groundR = this.world.radiusAt(newRadial);
    const desiredR = groundR + this.height;
    if (this.pos.length() <= desiredR) {
      this.pos.setLength(desiredR);
      this.verticalVel = 0;
      this.onGround = true;
    } else {
      this.onGround = false;
    }

    this.camera.position.copy(this.pos);
    this.camera.up.copy(newRadial);
  }
}
