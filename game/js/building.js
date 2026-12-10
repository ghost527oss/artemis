import * as THREE from 'three';

export class Building {
  constructor(scene, world, inventory) {
    this.scene = scene; this.world = world; this.inventory = inventory;
    this.physics = null;
  }

  place(target, type) {
    if (!target) return;
    const pt = target.point.clone();
    const n = target.face.normal.clone().transformDirection(target.object.matrixWorld).normalize();
    // offset outward along normal
    const pos = pt.clone().addScaledVector(n, 0.5);
    const cost = this.cost(type);
    for (const [k,v] of Object.entries(cost)) {
      if (this.inventory.count(k) < v) { this.toast(`Need ${v} ${k}`); return; }
    }
    for (const [k,v] of Object.entries(cost)) this.inventory.remove(k, v);
    this.world.placeBlock(pos, n, type);
  }

  remove(target) {
    if (!target) return;
    // find nearest block to hit point
    const t = this.world.removeBlock(target.point);
    if (t) {
      const refund = this.cost(t);
      for (const [k,v] of Object.entries(refund)) this.inventory.add(k, Math.max(1, Math.floor(v/2)));
    }
  }

  cost(type) {
    const map = {
      wood: { wood:2 },
      stone: { stone:2 },
      brick: { stone:1, coal:1 },
      glass: { stone:2 },
      metal: { iron:2 },
      leaf: { sapling:1 },
      sapling: { sapling:1 },
    };
    return map[type] || {};
  }

  toast(msg){ window.__toast && window.__toast(msg); }
}
