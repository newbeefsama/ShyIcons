#include "../src/cutout.h"
#include "../src/physics.h"
#include <iostream>
using namespace shy;
int main(){
 gap={100,104};work={0,85,1290,566};
 for(int j=0;j<4;j++)for(int i=0;i<8;i++){
 int id=j*8+i+1;POINT p={258+i*100,138+j*104};
 icons.push_back({(PITEMID_CHILD)(uintptr_t)id,p,p,to_wstring(id),true,0});}
 int x,y,mode,k=0;while(std::cin>>x>>y>>mode){
 if(mode<0){motion.clear();for(auto&i:icons){i.pos=i.home;i.wait=0;}}
 else if(mode){rangeMode=mode;step({x,y},20000+k*1000/60,1./60);}
 for(auto&i:icons){auto&v=motion[i.path];std::cout<<i.pos.x+v.rx+32<<" "<<i.pos.y+v.ry+32<<" "<<clamp((i.pos.x-i.home.x)*.052+v.vx*.008,-13.,13.)<<" ";}
 std::cout<<"\n";k++;
 }}


