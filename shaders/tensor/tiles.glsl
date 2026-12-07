// Conservative normal-camera and split-view tile lists. Full-resolution pixels
// still run exact tensor/optics tests; this only reduces candidate counts.
const ivec2 TILE_GRID=ivec2(32,24);
const int TILE_WORDS=13312; // 32*24*4 uints, ending exactly at TEXT_ATLAS
int candidateTile(vec2 px){
 ivec2 tile=clamp(ivec2(px/pc.viewport.xy*vec2(TILE_GRID)),ivec2(0),TILE_GRID-1);
 return TILE_WORDS+(tile.x+tile.y*TILE_GRID.x)*4;
}
