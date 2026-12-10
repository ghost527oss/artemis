import * as THREE from 'three';

export class Multiplayer {
  constructor(scene, world, player, ui) {
    this.scene = scene; this.world = world; this.player = player; this.ui = ui;
    this.peer = null; this.conn = null; this.conns = [];
    this.isHost = false;
    this.remotePlayers = new Map();
    this._bindButtons();
    this.syncTimer = 0;
  }

  _bindButtons() {
    document.getElementById('hostBtn').addEventListener('click', () => {
      const code = document.getElementById('roomInput').value.trim() || ('room'+Math.floor(Math.random()*9999));
      document.getElementById('roomInput').value = code;
      this.host(code);
    });
    document.getElementById('joinBtn').addEventListener('click', () => {
      const code = document.getElementById('roomInput').value.trim();
      if (!code) { this.ui.toast('Enter a room code'); return; }
      this.join(code);
    });
  }

  setDot(on){ document.getElementById('mpdot').classList.toggle('on', on); }

  host(code) {
    if (this.peer) this.peer.destroy();
    this.peer = new Peer(code);
    this.peer.on('open', id => { this.isHost=true; this.ui.toast('Hosting room: '+id); this.setDot(true); });
    this.peer.on('connection', c => {
      this.conns.push(c);
      c.on('data', d => this.handleData(c, d));
      c.on('open', () => { c.send({type:'welcome', blocks:[...this.world.blocks.entries()].map(([k,v])=>({k, type:v.type}))}); });
    });
    this.peer.on('error', e => { this.ui.toast('Peer error: '+e.type); });
  }

  join(code) {
    if (this.peer) this.peer.destroy();
    this.peer = new Peer();
    this.peer.on('open', () => {
      const c = this.peer.connect(code);
      this.conn = c;
      c.on('open', () => { this.ui.toast('Connected to '+code); this.setDot(true); });
      c.on('data', d => this.handleData(c, d));
      c.on('close', () => { this.setDot(false); this.ui.toast('Disconnected'); });
    });
    this.peer.on('error', e => { this.ui.toast('Peer error: '+e.type); });
  }

  handleData(c, d) {
    if (!d || !d.type) return;
    if (d.type === 'pos') {
      this.updateRemote(c.peer, d);
    } else if (d.type === 'place') {
      if (d.action === 'add' && d.block) {
        const [x,y,z] = d.block.pos;
        if (!this.world.getBlock(x,y,z)) this.world.placeBlock(new THREE.Vector3(x,y,z), null, d.block.type);
      } else if (d.action === 'remove' && d.block) {
        const [x,y,z] = d.block.pos;
        this.world.removeBlock(new THREE.Vector3(x,y,z));
      }
    } else if (d.type === 'welcome') {
      (d.blocks||[]).forEach(b => {
        const [x,y,z] = b.k.split(',').map(Number);
        if (!this.world.getBlock(x,y,z)) this.world.placeBlock(new THREE.Vector3(x,y,z), null, b.type);
      });
    }
  }

  updateRemote(id, d) {
    if (!this.remotePlayers.has(id)) {
      const mesh = new THREE.Mesh(new THREE.CapsuleGeometry(0.35,1.2,4,8), new THREE.MeshLambertMaterial({color:0xff7a7a}));
      this.scene.add(mesh);
      const label = new THREE.Mesh(new THREE.PlaneGeometry(1,0.3), new THREE.MeshBasicMaterial({color:0xffffff,transparent:true,opacity:0.8}));
      this.scene.add(label);
      this.remotePlayers.set(id, {mesh, label});
    }
    const rp = this.remotePlayers.get(id);
    rp.mesh.position.set(d.x, d.y, d.z);
    rp.targetYaw = d.yaw;
  }

  broadcastPlace() {
    const msg = {type:'place', action:'sync'};
    // We broadcast last placed block differences is complex; instead send a full sync periodically.
  }

  update(dt) {
    // send position periodically
    this.syncTimer += dt;
    if (this.syncTimer < 0.1) return;
    this.syncTimer = 0;
    if (!this.peer) return;
    const msg = {type:'pos', x:this.player.camera.position.x, y:this.player.camera.position.y, z:this.player.camera.position.z, yaw:this.player.camera.rotation.y};
    const send = (c) => { try { c.send(msg); } catch(e){} };
    if (this.isHost) this.conns.forEach(send);
    else if (this.conn && this.conn.open) send(this.conn);

    // sync placed blocks: broadcast new blocks by tracking count
    if (!this._lastBlockCount) this._lastBlockCount = this.world.blocks.size;
    if (this.world.blocks.size !== this._lastBlockCount) {
      // send the latest block
      const entries = [...this.world.blocks.entries()];
      const last = entries[entries.length-1];
      const bmsg = {type:'place', action:'add', block:{pos:last[0].split(',').map(Number), type:last[1].type}};
      const bsend = (c)=>{try{c.send(bmsg);}catch(e){}};
      if (this.isHost) this.conns.forEach(bsend);
      else if (this.conn && this.conn.open) bsend(this.conn);
      this._lastBlockCount = this.world.blocks.size;
    }

    // animate remote players (lerp yaw)
    this.remotePlayers.forEach(rp => {
      if (rp.targetYaw !== undefined) rp.mesh.rotation.y += (rp.targetYaw - rp.mesh.rotation.y)*0.2;
    });
  }
}
