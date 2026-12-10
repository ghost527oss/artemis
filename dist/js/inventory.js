export class Inventory {
  constructor() {
    this.items = {
      wood:0, stone:0, coal:0, iron:0, copper:0, gold:0,
      planks:0, brick:0, glass:0, metal:0, circuit:0, fuel:0,
      sapling:0, seed:0
    };
    this.hotbar = ['wood','stone','planks','brick','glass','metal','sapling','seed','coal'];
    this.selected = 0;
    this.load();
  }
  add(type, n=1){ if(this.items[type]===undefined) this.items[type]=0; this.items[type]+=n; this.save(); }
  remove(type, n=1){ if((this.items[type]||0)<n) return false; this.items[type]-=n; this.save(); return true; }
  has(type,n=1){ return (this.items[type]||0)>=n; }
  count(type){ return this.items[type]||0; }
  save(){ try{ localStorage.setItem('wc.inv', JSON.stringify(this.items)); }catch(e){} }
  load(){ try{ const d=localStorage.getItem('wc.inv'); if(d) Object.assign(this.items, JSON.parse(d)); }catch(e){} }
  selectedType(){ return this.hotbar[this.selected]; }
  select(i){ this.selected = ((i%9)+9)%9; }
}
