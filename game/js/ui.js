import * as THREE from 'three';
import { RECIPES } from './crafting.js';
import { TECHS } from './techtree.js';

export class UI {
  constructor(inventory, building, mining, techtree, crafting, player) {
    this.inventory = inventory; this.building = building; this.mining = mining;
    this.techtree = techtree; this.crafting = crafting; this.player = player;
    this.panelOpen = true;
    this.tab = 'inv';
    this.mode = 'mine';
    this._buildHotbar();
    this._bindTabs();
    window.__toast = (m) => this.toast(m);
  }

  _buildHotbar() {
    const hb = document.getElementById('hotbar');
    hb.innerHTML = '';
    for (let i=0;i<9;i++){
      const d = document.createElement('div');
      d.className = 'slot' + (i===this.inventory.selected?' active':'');
      d.dataset.i = i;
      d.addEventListener('click', ()=>{ this.inventory.select(i); this._refreshHotbar(); window.__selectedBlock = this.selectedBlockType(); });
      hb.appendChild(d);
    }
    this._refreshHotbar();
  }

  _refreshHotbar() {
    const slots = document.querySelectorAll('#hotbar .slot');
    slots.forEach((s,i)=>{
      s.className = 'slot' + (i===this.inventory.selected?' active':'');
      const t = this.inventory.hotbar[i];
      s.innerHTML = `<span>${t}</span><span class="count">${this.inventory.count(t)}</span>`;
    });
  }

  selectedBlockType(){ return this.inventory.hotbar[this.inventory.selected]; }

  selectHotbar(i){ this.inventory.select(i); this._refreshHotbar(); }

  setMode(m){ this.mode = m; document.getElementById('status').textContent = `Mode: ${m.toUpperCase()} · WASD move · Mouse look · LMB ${m==='mine'?'mine':'build'} · RMB remove · E panel · B toggle mode · 1-9 hotbar`; }

  togglePanel(){ this.panelOpen = !this.panelOpen; document.getElementById('panel').style.display = this.panelOpen?'block':'none'; }

  openTab(t){ this.tab=t; this.panelOpen=true; document.getElementById('panel').style.display='block'; this.renderTab(); }

  _bindTabs() {
    document.querySelectorAll('#panel [data-tab]').forEach(b=>{
      b.addEventListener('click', ()=>{ this.tab=b.dataset.tab; this.renderTab(); });
    });
  }

  renderTab() {
    const c = document.getElementById('tabContent');
    if (this.tab==='inv') {
      let html = '<h3>Inventory</h3>';
      for (const [k,v] of Object.entries(this.inventory.items)) {
        html += `<div class="item"><b>${k}</b>: ${v}</div>`;
      }
      c.innerHTML = html;
    } else if (this.tab==='build') {
      let html = '<h3>Build (B to toggle mode)</h3>';
      const types = ['wood','stone','brick','glass','metal','leaf'];
      for (const t of types) {
        html += `<div class="item"><b>${t}</b> <button data-build="${t}">Select</button></div>`;
      }
      c.innerHTML = html;
      c.querySelectorAll('[data-build]').forEach(b=>b.addEventListener('click',()=>{ 
        const idx = this.inventory.hotbar.indexOf(b.dataset.build);
        if (idx<0) { this.inventory.hotbar[this.inventory.selected]=b.dataset.build; }
        this.inventory.select(this.inventory.hotbar.indexOf(b.dataset.build));
        this._refreshHotbar();
      }));
    } else if (this.tab==='tech') {
      let html = '<h3>Tech Tree</h3>';
      for (const t of TECHS) {
        const unlocked = this.techtree.isUnlocked(t.id);
        const can = this.techtree.canUnlock(t);
        html += `<div class="item"><b>${t.name}</b> <span style="opacity:.6">(${t.age})</span><br/><span style="font-size:11px">${t.explain}</span><br/>`;
        html += `Requires: ${(t.requires||[]).join(', ')||'none'}<br/>Needs: ${Object.entries(t.need).map(([k,v])=>`${v} ${k}`).join(', ')||'nothing'}<br/>`;
        if (unlocked) html += `<span style="color:#5aff8a">UNLOCKED</span>`;
        else html += `<button data-tech="${t.id}" ${can?'':'disabled'}>Unlock</button>`;
        html += `</div>`;
      }
      c.innerHTML = html;
      c.querySelectorAll('[data-tech]').forEach(b=>b.addEventListener('click',()=>{
        const ok = this.techtree.unlock(b.dataset.tech);
        this.toast(ok?'Technology unlocked!':'Not enough resources.');
        this.renderTab();
      }));
    } else if (this.tab==='craft') {
      let html = '<h3>Crafting</h3>';
      for (const r of RECIPES) {
        const can = this.crafting.canCraft(r);
        html += `<div class="item"><b>${r.name}</b> (${Object.entries(r.out).map(([k,v])=>`${v} ${k}`).join(',')})<br/>Cost: ${Object.entries(r.cost).map(([k,v])=>`${v} ${k}`).join(', ')}<br/>`;
        html += `<button data-craft="${r.id}" ${can?'':'disabled'}>Craft</button></div>`;
      }
      c.innerHTML = html;
      c.querySelectorAll('[data-craft]').forEach(b=>b.addEventListener('click',()=>{
        const r = RECIPES.find(x=>x.id===b.dataset.craft);
        const ok = this.crafting.craft(r);
        this.toast(ok?'Crafted!':'Missing resources or tech.');
        this.renderTab();
        this._refreshHotbar();
      }));
    }
  }

  update() {
    this._refreshTimer = (this._refreshTimer||0) + 1;
    if (this._refreshTimer % 6 === 0) this._refreshHotbar();
    const stats = document.getElementById('stats');
    stats.textContent = `HP: 100 · Unlocked tech: ${this.techtree.unlocked.size} · Mode: ${this.mode}`;
  }

  toast(msg) {
    const t = document.getElementById('toast');
    t.textContent = msg; t.classList.add('show');
    clearTimeout(this._tt); this._tt = setTimeout(()=>t.classList.remove('show'), 2200);
  }
}
