// Technologies are grouped by age. Each has a real explanation of how it is built.
export const TECHS = [
  { id:'stone_tools', name:'Stone Tools', age:'Stone Age', need:{stone:5}, requires:[], explain:'Strike a hard stone (flint) against a softer stone to chip off sharp flakes. The flake becomes a cutting edge; the core becomes a chopper. No heat needed.' },
  { id:'fire', name:'Fire', age:'Stone Age', need:{wood:5, stone:2}, requires:['stone_tools'], explain:'Friction (hand drill) or sparks (flint on iron pyrite) heat dry tinder until it glows. Add kindling, then fuel wood. Fire gives warmth, light, cooking and protection.' },
  { id:'shelter', name:'Shelter', age:'Stone Age', need:{wood:8, leaf:2}, requires:['stone_tools'], explain:'Frame of bent saplings covered with leaves, bark or animal hides. Keeps rain and wind out; raised floor avoids damp ground.' },
  { id:'farming', name:'Farming', age:'Neolithic', need:{wood:6, stone:4, water:0}, requires:['shelter'], explain:'Select seeds from wild plants, clear ground, plant in rows, water, weed, harvest. Needs a hoe (stone) and storage (clay pots). Domesticated wheat and rice follow.' },
  { id:'pottery', name:'Pottery', age:'Neolithic', need:{stone:6}, requires:['fire'], explain:'Dig clay, remove stones, shape on a wheel or by hand, dry, then fire in a kiln at ~1000C. Hardens the clay so it holds water and food.' },
  { id:'bronze', name:'Bronze', age:'Bronze Age', need:{copper:4, coal:2}, requires:['pottery'], explain:'Smelt copper ore with charcoal in a furnace (~1100C). Add tin (or arsenic) to copper to make bronze, which is harder than pure copper. Cast into molds.' },
  { id:'iron', name:'Iron Smelting', age:'Iron Age', need:{iron:6, coal:4}, requires:['bronze'], explain:'Bloomery furnace: iron ore + charcoal + forced air (bellows) at ~1200C. The iron does not melt; it forms a spongy "bloom" that is hammered to remove slag. Steel adds a little carbon.' },
  { id:'wheel', name:'Wheel', age:'Iron Age', need:{wood:6, stone:2}, requires:['stone_tools'], explain:'Solid wooden disk with a hole for an axle, turning on grease. First used for pottery, then carts. Reduces friction so heavy loads move easily.' },
  { id:'writing', name:'Writing', age:'Iron Age', need:{stone:2}, requires:['pottery'], explain:'Marks on clay tablets (cuneiform) or papyrus record trade, laws and stories. Needs a stylus and a flat surface; later printing presses multiply copies.' },
  { id:'steam', name:'Steam Engine', age:'Industrial', need:{iron:8, coal:6, water:0}, requires:['iron','wheel'], explain:'Boil water in a closed boiler; steam pressure pushes a piston in a cylinder. The piston turns a wheel via a crank. Needs tight seals, strong metal and a heat source.' },
  { id:'electricity', name:'Electricity', age:'Industrial', need:{copper:6, coal:4}, requires:['steam'], explain:'Move a magnet near a coil of copper wire (Faraday induction) to make current. Batteries store it; wires carry it; generators scale it up with turbines.' },
  { id:'combustion', name:'Internal Combustion', age:'Industrial', need:{iron:6, fuel:4}, requires:['steam'], explain:'Mix fuel (gasoline) with air, compress, spark-ignite. Expanding gas pushes a piston. Needs precise valves, cooling and lubrication.' },
  { id:'flight', name:'Powered Flight', age:'Modern', need:{wood:6, metal:4, fuel:2}, requires:['combustion','wheel'], explain:'A wing shape (airfoil) makes lower pressure above than below, giving lift. An engine provides thrust. Control surfaces (ailerons, rudder, elevator) steer. Needs light, strong materials.' },
  { id:'radio', name:'Radio', age:'Modern', need:{copper:4, metal:2}, requires:['electricity'], explain:'An oscillator makes high-frequency waves; an antenna radiates them. A receiver tunes to the frequency and detects the signal. Needs vacuum tubes or transistors to amplify.' },
  { id:'rocket', name:'Rocket', age:'Space Age', need:{metal:8, fuel:6}, requires:['flight','combustion'], explain:'Newton: action-reaction. Burn fuel + oxidizer in a combustion chamber; hot gas exits a nozzle at high speed, pushing the rocket up. Needs stages, guidance and heat shielding for reentry.' },
  { id:'computer', name:'Computer', age:'Digital', need:{metal:4, circuit:4}, requires:['electricity','radio'], explain:'Transistors switch on/off (binary). Logic gates (AND/OR/NOT) build processors. Memory stores bits; a clock synchronizes. Software is instructions the CPU runs.' },
];

export class TechTree {
  constructor(inventory) {
    this.inventory = inventory;
    this.unlocked = new Set();
    this.load();
  }
  canUnlock(t) {
    if ((t.requires||[]).some(r => !this.unlocked.has(r))) return false;
    return Object.entries(t.need).every(([k,v]) => this.inventory.count(k) >= v || v===0);
  }
  unlock(id) {
    const t = TECHS.find(x=>x.id===id);
    if (!t) return false;
    if (this.unlocked.has(id)) return true;
    if (!this.canUnlock(t)) return false;
    for (const [k,v] of Object.entries(t.need)) if (v>0) this.inventory.remove(k,v);
    this.unlocked.add(id);
    this.save();
    return true;
  }
  isUnlocked(id){ return this.unlocked.has(id); }
  save(){ try{ localStorage.setItem('wc.tech', JSON.stringify([...this.unlocked])); }catch(e){} }
  load(){ try{ const d=localStorage.getItem('wc.tech'); if(d) this.unlocked = new Set(JSON.parse(d)); }catch(e){} }
  unlockedList(){ return TECHS.filter(t=>this.unlocked.has(t.id)); }
}
