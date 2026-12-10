export const RECIPES = [
  { id:'planks', name:'Wood Planks', cost:{wood:2}, out:{planks:4}, needTech:null },
  { id:'brick', name:'Brick', cost:{stone:2, coal:1}, out:{brick:2}, needTech:'pottery' },
  { id:'metal', name:'Metal Ingot', cost:{iron:2, coal:1}, out:{metal:1}, needTech:'iron' },
  { id:'glass', name:'Glass', cost:{stone:2, coal:1}, out:{glass:1}, needTech:'pottery' },
  { id:'circuit', name:'Circuit Board', cost:{copper:2, metal:1}, out:{circuit:1}, needTech:'electricity' },
  { id:'fuel', name:'Fuel', cost:{coal:3}, out:{fuel:1}, needTech:'combustion' },
  { id:'sapling2', name:'Plant Sapling', cost:{sapling:1}, out:{sapling:1}, needTech:null },
];

export class Crafting {
  constructor(inventory, techtree) {
    this.inventory = inventory; this.techtree = techtree;
  }
  canCraft(r) {
    if (r.needTech && !this.techtree.isUnlocked(r.needTech)) return false;
    return Object.entries(r.cost).every(([k,v]) => this.inventory.count(k)>=v);
  }
  craft(r) {
    if (!this.canCraft(r)) return false;
    for (const [k,v] of Object.entries(r.cost)) this.inventory.remove(k,v);
    for (const [k,v] of Object.entries(r.out)) this.inventory.add(k,v);
    return true;
  }
}
