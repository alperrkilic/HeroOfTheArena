#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace hota {
using std::string;
constexpr float floorY=520;
constexpr int stages=3;
enum Mode { Ready, Fight, Market, Lost, Won, Paused };
enum Kind { Slime, Bat, Golem, King };
struct Species {
    const char* name;
    int hp, damage, gold;
    float speed, reach, windup, size;
};
constexpr Species species[]={
    {"Zehir jölesi",40,12,16,95,115,.72f,4},
    {"Gece kanadı",34,14,20,155,130,.60f,4},
    {"Taş dev",82,21,30,62,165,1.05f,5},
    {"Köz kralı",355,27,75,112,198,.80f,6}
};
constexpr const char* zones[]={"Ayışığı Ormanı","Kristal Geçidi","Kül Kalesi"};
inline const std::vector<std::vector<Kind>> waves[stages]={
    {{Slime},{Bat,Slime},{Bat,Slime,Bat}},
    {{Golem},{Slime,Golem},{Bat,Golem,Bat}},
    {{Golem,Slime},{Bat,Bat,Golem},{King}}
};
struct Monster {
    Kind kind;
    float x, timer=0, flash=0, wait=.4f;
    int hp, face=-1;
    float height() const {return kind==Bat ? 172.f : 0.f;}
};
struct Spark {float x,y,vx,vy,life; int type;};
struct Input { int move=0; bool jump=false,slash=false,burst=false,dodge=false,potion=false; };
struct Hero {
    float x=270,y=floorY,vy=0,cool=0,inv=0,dash=0,dashCD=0,attack=0,nova=0;
    int hp=100,energy=60,face=1;
};
struct Campaign {
    Hero h;
    int stage=0,wave=0,gold=0,sword=0,armor=0,potions=2,kills=0;
    int savedGold=0,savedPotions=2,savedKills=0;
    float time=0,next=0,notice=0,shake=0,meteor=0,target=0;
    string message;
    Mode mode=Ready;
    std::vector<Monster> mobs;
    std::vector<Spark> sparks;
    Campaign(){spawn();}
    int price(int i) const {return i==0?40+sword*25:i==1?35+armor*20:15;}
    int damage() const {return 18+6*sword;}
    void say(const string& s){message=s;notice=1.35f;}
    void spawn(){
        meteor=0;
        int i=0;
        for(auto kind:waves[stage][wave]){
            float side=h.x<640?1:-1;
            float x=i==1 ? (side>0?65:1215) : (side>0?985:295)+side*(i*95);
            if(std::abs(x-h.x)<185) x=side>0?800:480;
            if(kind==King){meteor=1.6f;target=h.x;}
            mobs.push_back({kind,x,0,0,.4f+i*.32f,species[kind].hp,x>h.x?-1:1});
            ++i;
        }
    }
    void enter(){
        if(mode==Lost){gold=savedGold;potions=savedPotions;kills=savedKills;}
        else if(mode==Market){
            ++stage;savedGold=gold;savedPotions=potions;savedKills=kills;
        }else if(mode==Won){*this=Campaign();return;}
        else if(mode==Paused){mode=Fight;return;}
        else if(mode!=Ready)return;
        h=Hero();wave=0;next=notice=shake=0;mobs.clear();sparks.clear();spawn();mode=Fight;
    }
    bool buy(int i){
        if(mode!=Market || i<0 || i>2)return false;
        int cost=price(i);
        int& item=i==0?sword:i==1?armor:potions;
        if(item>=(i==2?5:3)){say("Sınır doldu");return false;}
        if(gold<cost){say("Altın yetersiz");return false;}
        gold-=cost;++item;say("Satın alındı");return true;
    }
    void particles(float x,float y,int type){
        for(int i=0;i<14;i++) sparks.push_back({x,y,260*std::cos(i*2.4f),220*std::sin(i*2.4f)-100,.22f+i*.014f,type});
    }
    void tick(float dt,Input in){
        if(mode==Paused)return;
        time+=dt;notice-=dt;shake=std::max(0.f,shake-dt);
        if(mode!=Fight)return;
        for(auto& p:sparks){p.x+=p.vx*dt;p.y+=p.vy*dt;p.vy+=850*dt;p.life-=dt;}
        sparks.erase(std::remove_if(sparks.begin(),sparks.end(),[](auto p){return p.life<=0;}),sparks.end());
        h.cool-=dt;h.inv-=dt;h.dash-=dt;h.dashCD-=dt;h.attack-=dt;h.nova-=dt;
        if(in.move && h.dash<=0 && h.attack<=0)h.face=in.move;
        if(in.dodge && h.dashCD<=0){h.dash=.17f;h.inv=.32f;h.dashCD=1.15f;}
        if(in.jump && h.y>=floorY)h.vy=-790;
        h.vy+=1900*dt;
        h.y=std::min(floorY,h.y+h.vy*dt);
        if(h.y==floorY)h.vy=0;
        h.x=std::clamp(h.x+dt*(h.dash>0?1130*h.face:355*in.move),60.f,1220.f);
        if(in.potion && h.hp<100 && potions>0){
            int heal=std::min(100-h.hp,40);
            --potions;h.hp+=heal;particles(h.x,h.y-70,2);say("+"+std::to_string(heal)+" can");
        }
        bool nova=in.burst && h.energy>=60 && h.cool<=0;
        bool hit=(in.slash || nova) && h.cool<=0 && h.dash<=0;
        if(hit){
            h.cool=nova?.65f:.36f;h.attack=.31f;
            if(nova){h.nova=.4f;h.energy-=60;shake=.15f;}
        }
        for(auto& m:mobs){
            auto s=species[m.kind];
            float dx=h.x-m.x,d=std::abs(dx);
            m.flash-=dt;m.wait-=dt;
            if(hit && (nova? d<310 : (d<185 && dx*h.face<48 && h.y>floorY-135-m.height()))){
                m.hp-=nova?damage()*2:damage();m.flash=.12f;
                if(!nova)h.energy=std::min(100,h.energy+14);
                particles(m.x,floorY-50-m.height(),nova?1:0);
                if(m.hp<=0){gold+=s.gold;++kills;continue;}
                if(m.kind!=King)m.x=std::clamp(m.x+(dx<0?22:-22),55.f,1225.f);
            }
            if(m.kind==King){
                meteor-=dt;
                if(meteor>.85f)target=h.x;
                if(meteor<=0){
                    particles(target,floorY-30,0);shake=.18f;
                    if(std::abs(h.x-target)<92 && h.inv<=0){
                        h.hp=std::max(0,h.hp-24+armor*4);h.inv=.65f;
                        if(!h.hp){mode=Lost;return;}
                    }
                    meteor=m.hp<s.hp/2?1.65f:2.55f;
                }
            }
            if(m.timer>0){
                m.timer-=dt;
                if(m.timer<=0){
                    m.wait=m.kind==King?.44f:.85f;
                    particles(m.x+m.face*s.reach*.65f,floorY-20-m.height(),0);
                    if(h.inv<=0 && d<s.reach && dx*m.face>=-30 && (m.kind==Bat || h.y>floorY-95)){
                        h.hp=std::max(0,h.hp-std::max(2,s.damage-4*armor));h.inv=.68f;
                        shake=.23f;particles(h.x,h.y-60,0);
                        if(!h.hp){mode=Lost;return;}
                    }
                }
            }else{
                m.face=dx>0?1:-1;
                if(d>s.reach*.66f){
                    bool blocked=false;
                    for(auto& other:mobs)
                        if(other.hp>0 && other.height()==m.height() && (other.x-m.x)*m.face>0 &&
                           std::abs(other.x-m.x)<100 && std::abs(h.x-other.x)<d)blocked=true;
                    if(!blocked)m.x+=m.face*dt*s.speed;
                }
                else if(m.wait<=0)m.timer=s.windup;
            }
        }
        mobs.erase(std::remove_if(mobs.begin(),mobs.end(),[](auto m){return m.hp<=0;}),mobs.end());
        if(mobs.empty()){
            meteor=0;
            next+=dt;
            if(next>.95f){
                next=0;
                if(wave+1<int(waves[stage].size())){++wave;spawn();}
                else mode=(stage==stages-1?Won:Market);
            }
        }
    }
};
}
