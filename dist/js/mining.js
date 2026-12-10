import * as THREE from 'three';

export class Mining {
  constructor(scene, world, inventory) {
    this.scene = scene; this.world = world; this.inventory = inventory;
    this.physics = null;
    this.cooldown = 0;
    this.particles = [];
  }

  hit(target) {
    // find the resource node for this hit (trees move between LOD meshes)
    const node = this.world.nodeFromHit ? this.world.nodeFromHit(target)
      : this.world.resourceNodes.find(n => n.mesh === target.object);
    if (!node || node.depleted) {
      // maybe placed block removal handled elsewhere; try block
      const pt = target.point;
      const x=Math.round(pt.x), y=Math.round(pt.y), z=Math.round(pt.z);
      // nudge to block center
      return;
    }
    node.hp -= 1;
    this.spawnHit(target.point);
    if (node.hp <= 0) {
      node.depleted = true;
      this.world.setNodeVisible(node, false);
      const amt = node.kind==='tree'?4: (node.kind==='rock'?3:2);
      if (this.physics && this.physics.ready) {
        const itemMesh = new THREE.Mesh(new THREE.BoxGeometry(0.35,0.35,0.35), new THREE.MeshLambertMaterial({color: node.kind==='tree'?0x8b5a2b: (node.kind==='rock'?0x7a7a7a:0x555555)}));
        itemMesh.position.copy(node.pos || node.mesh.position);
        this.scene.add(itemMesh);
        const pid = this.physics.addDynamic(itemMesh.position.clone(), {x:0.35,y:0.35,z:0.35}, 0.6);
        this.physics.attachMesh(pid, itemMesh);
        itemMesh.userData.physicsId = pid;
        itemMesh.userData.itemType = node.type;
        itemMesh.userData.itemAmount = amt;
        itemMesh.userData.sapling = (node.kind==='tree') ? 1 : 0;
      } else {
        this.inventory.add(node.type, amt);
        if (node.kind==='tree') this.inventory.add('sapling',1);
      }
      // respawn after 20s
      setTimeout(()=>{ node.hp = node.kind==='tree'?3: (node.kind==='rock'?4:5); node.depleted=false; this.world.setNodeVisible(node, true); }, 20000);
    }
  }

  spawnHit(p) {
    for (let i=0;i<6;i++){
      const m = new THREE.Mesh(new THREE.BoxGeometry(0.12,0.12,0.12), new THREE.MeshBasicMaterial({color:0xffffff}));
      m.position.copy(p);
      this.scene.add(m);
      const v = new THREE.Vector3((Math.random()-0.5)*3, Math.random()*3, (Math.random()-0.5)*3);
      this.particles.push({m, v, life:0.5});
    }
  }

  update(dt) {
    for (let i=this.particles.length-1;i>=0;i--){
      const p=this.particles[i];
      p.life -= dt;
      p.m.position.addScaledVector(p.v, dt);
      p.v.y -= 9*dt;
      p.m.scale.setScalar(Math.max(0.01, p.life*2));
      if (p.life<=0){ this.scene.remove(p.m); this.particles.splice(i,1); }
    }
  }
}
