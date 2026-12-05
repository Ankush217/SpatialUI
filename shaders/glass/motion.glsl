float glassDelta(){return clamp(pc.viewport.w,0.,.10);}
void glassWrite(int slot,float v){s[slot]=floatBitsToUint(v);}
float glassEase(float current,float target,float dt,float speed){
 return mix(current,target,1.-exp(-dt*speed));
}
void glassAnimate(int slot,float target,float dt,float speed){
 glassWrite(slot,glassEase(glassRead(slot),target,dt,speed));
}
void glassPaletteTick(int theme,int reduced,int motion,int weights,float dt){
 glassAnimate(motion,1.-float(s[reduced]),dt,6.);
 for(int k=0;k<4;k++)glassAnimate(weights+k,s[theme]==uint(k)?1.:0.,dt,5.);
}
// 0 is no hit; positive IDs identify a specific selectable node.
uint glassClick(int pressedSlot,uint hovered) {
 if(pc.event.y!=0)s[pressedSlot]=hovered;
 if(pc.event.z!=0){
  uint pressed=s[pressedSlot];s[pressedSlot]=0;
  if(hovered==pressed)return hovered;
 }
 return 0;
}
void glassAdvanceClock(int clockSlot,int motionSlot,float dt){
 glassWrite(clockSlot,glassRead(clockSlot)+dt*glassRead(motionSlot));
}
