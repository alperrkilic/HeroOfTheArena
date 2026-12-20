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
constexpr float meteorWarning=1.35f;
constexpr int guardianBonus=40;
enum Mode { Ready, Fight, Market, Lost, Won, Paused };
enum Kind { Slime, Bat, Golem, King };
struct Species {
    const char* name;
    int hp, damage, gold;
    float speed, reach, windup, size;
};
constexpr Species species[]={
    {"Zehir jölesi",32,8,16,82,115,1.15f,4},
    {"Gece kanadı",27,9,20,120,130,1.05f,4},
    {"Taş dev",66,14,30,54,165,1.4f,5},
    {"Köz kralı",280,18,75,84,198,1.3f,6}
};
constexpr const char* zones[]={"Ayışığı Ormanı","Kristal Geçidi","Kül Kalesi"};
inline const std::vector<std::vector<Kind>> waves[stages]={
    {{Slime},{Bat,Slime},{Bat,Slime,Bat}},
    {{Golem},{Slime,Golem},{Bat,Golem,Bat}},
    {{Golem,Slime},{Bat,Bat,Golem},{King}}
};
struct Ledge {float x,y,w;};
constexpr Ledge ledges[][3]={
    {{105,395,240},{525,286,225},{920,395,240}},
    {{185,385,230},{495,265,280},{840,360,240}},
    {{65,380,270},{515,330,250},{950,380,265}}
};
struct Impact {float x,y,age;int clip;};
struct Shot {float x,y,vx,vy,life; int power,type;};
struct Monster {
    Kind kind;
    float x, timer=0, flash=0, wait=.4f;
    int hp, face=-1;
    float aim=0,alt=0,stun=0,recover=0;
    int boss=-1;
    float height() const {return kind==Bat ? 172.f : 0.f;}
};
struct Spark {float x,y,vx,vy,life; int type;};
struct Input { int move=0; bool jump=false,slash=false,burst=false,dodge=false,potion=false,heavy=false,guard=false,drop=false; float aimX=640,aimY=455; };
struct Hero {
    float x=270,y=floorY,vy=0,cool=0,inv=0,dash=0,dashCD=0,attack=0,nova=0;
    float duration=.3f,block=0,hurt=0,fall=0;
    int style=0;
    bool grounded=true;
    int hp=100,energy=60,face=1;
};
struct Campaign {
    Hero h;
    int role=0,level=1;
    float death=0;
    std::vector<Shot> shots;
    std::vector<Impact> impacts;
    int maxHp(Kind k)const{return int(species[k].hp*(1+.24f*level));}
    float pace()const{return 1+.11f*level;}
    void hurt(int amount){
        if(h.inv>0)return;
        int n=std::max(3,int(amount*(1+.20f*level))-armor*4);
        if(h.block>0){
            if(h.block<.22f){if(role==4)h.hp=std::min(100,h.hp+5);h.energy=std::min(100,h.energy+25);n=0;}
            else if(h.energy>=8){h.energy-=8;n/=role==2?8:4;}
            particles(h.x,h.y-65,1);
        }
        h.inv=.72f;shake=.12f;
        if(n){h.hurt=.23f;h.hp=std::max(0,h.hp-n);particles(h.x,h.y-60,0);}
        if(!h.hp){mode=Lost;death=0;}
    }
    void shoot(float x,float y,float tx,float ty,int type,int power,float speed){
        float len=std::max(1.f,std::hypot(tx-x,ty-y));
        shots.push_back({x,y,(tx-x)*speed/len,(ty-y)*speed/len,3,power,type});
    }
    int stage=0,wave=0,gold=0,sword=0,armor=0,potions=2,kills=0;
    int savedGold=0,savedPotions=2,savedKills=0;
    float time=0,next=0,notice=0,shake=0,meteor=0,target=0,attackGap=0;
    string message;
    Mode mode=Ready;
    std::vector<Monster> mobs;
    std::vector<Spark> sparks;
    Campaign(){spawn();}
    int price(int i) const {return i==0?40+sword*25:i==1?35+armor*20:15;}
    int damage() const {return 18+6*sword;}
    void say(const string& s){message=s;notice=1.35f;}
    void spawn(){
        meteor=attackGap=0;
        int i=0;
        for(auto kind:waves[stage][wave]){
            float side=h.x<640?1:-1;
            float x=i==1 ? (side>0?65:1215) : (side>0?985:295)+side*(i*95);
            if(std::abs(x-h.x)<185) x=side>0?800:480;
            if(kind==King){meteor=2.7f;target=h.x;}
            mobs.push_back({kind,x,0,0,.65f+i*.55f,maxHp(kind),x>h.x?-1:1});
            if(wave==2 && stage<2 && i==1){
                auto& b=mobs.back();b.boss=stage;b.hp+=guardianBonus;
            }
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
        impacts.clear();shots.clear();h=Hero();wave=0;next=notice=shake=0;mobs.clear();sparks.clear();spawn();mode=Fight;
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
        if(mode==Lost)death+=dt;
        if(mode!=Fight)return;
        for(auto& p:sparks){p.x+=p.vx*dt;p.y+=p.vy*dt;p.vy+=850*dt;p.life-=dt;}
        sparks.erase(std::remove_if(sparks.begin(),sparks.end(),[](auto p){return p.life<=0;}),sparks.end());
        h.hurt-=dt;h.fall-=dt;
        h.block=in.guard && h.attack<=0 && h.dash<=0?h.block+dt:0;
        h.cool-=dt;h.inv-=dt;h.dash-=dt;h.dashCD-=dt;h.attack-=dt;h.nova-=dt;
        if(in.move && h.dash<=0 && h.attack<=0)h.face=in.move;
        if(in.dodge && h.dashCD<=0){h.dash=.17f;h.inv=.32f;h.dashCD=1.15f;}
        if(in.drop)h.fall=.22f;
        if(in.jump && h.grounded)h.vy=-790;
        float old=h.y;
        h.x=std::clamp(h.x+dt*(h.dash>0?1130*h.face:(h.block>0?125:role==5?440:355)*in.move),60.f,1220.f);
        h.vy+=1900*dt;
        h.y=std::min(floorY,h.y+h.vy*dt);
        h.grounded=h.y>=floorY;
        for(auto p:ledges[stage])
            if(h.fall<=0 && old<=p.y && h.y>=p.y && h.x>=p.x && h.x<=p.x+p.w){
                h.y=p.y;h.grounded=true;
            }
        if(h.grounded)h.vy=0;
        if(in.potion && h.hp<100 && potions>0){
            int heal=std::min(100-h.hp,40);
            --potions;h.hp+=heal;particles(h.x,h.y-70,2);say("+"+std::to_string(heal)+" can");
        }
        bool nova=in.burst && h.energy>=60 && h.cool<=0;
        bool hit=(in.slash || in.heavy || nova) && h.cool<=0 && h.dash<=0 && !in.guard;
        if(hit){
            h.style=nova?2:in.heavy?1:0;
            h.duration=nova?.87f:in.heavy?.69f:role==3?.26f:.34f;
            h.cool=h.duration+.045f;h.attack=h.duration;
            if(nova){
                h.nova=.4f;h.energy-=60;shake=.15f;
                if(role==4)h.hp=std::min(100,h.hp+22);
                if(role==5)h.inv=.85f;
            }
            if(role==1){
                hit=false;
                h.face=in.aimX<h.x?-1:1;
                if(in.heavy && !nova){
                    for(int i=-1;i<=1;i++)shoot(in.aimX+i*88,90,in.aimX+i*88,floorY,4,damage()*2,810);
                }else shoot(h.x,h.y-66,in.aimX,in.aimY,nova?3:2,damage()*(nova?3:1),960);
            }
        }
        for(auto& fx:impacts)fx.age+=dt;
        impacts.erase(std::remove_if(impacts.begin(),impacts.end(),[](auto fx){return fx.age>.8f;}),impacts.end());
        for(auto& b:shots){
            b.x+=b.vx*dt;b.y+=b.vy*dt;b.life-=dt;
            if(b.type<2 && std::abs(b.x-h.x)<39 && std::abs(b.y-h.y+57)<68){
                hurt(b.power);b.life=0;
                if(mode==Lost)return;
            }
        }
        attackGap-=dt;
        for(auto& m:mobs){
            auto s=species[m.kind];
            float dx=h.x-m.x,d=std::abs(dx);
            m.flash-=dt;m.wait-=dt;
            m.stun-=dt;m.recover-=dt;
            int dealt=0;
            for(auto& b:shots)if(b.life>0 && b.type>=2 && std::abs(b.x-m.x)<55 && b.y<floorY-m.height()+10 && b.y>floorY-m.height()-(m.boss>=0?175:m.kind==King?145:95)){
                impacts.push_back({m.x,floorY-m.height(),0,b.type+9});
                b.life=0;dealt+=b.power;if(b.type==3)m.stun=1.6f;
            }
            if(hit && (nova? d<(role==5?470:330) : (d<(in.heavy?232:185) && dx*h.face<48 && h.y>floorY-150-m.height()))){
                dealt=damage()*(nova?(role==0?4:3):in.heavy?2:1);
                if(role==2 && (nova||in.heavy))m.stun=nova?1.6f:.38f;
            }
            if(dealt){
                m.hp-=dealt;m.flash=.12f;
                if(h.style!=2)h.energy=std::min(100,h.energy+14);
                particles(m.x,floorY-50-m.height(),nova?1:0);
                if(m.hp<=0){gold+=s.gold;++kills;continue;}
                if(m.kind!=King && m.timer<=0)m.x=std::clamp(m.x+(dx<0?22:-22),55.f,1225.f);
            }
            if(m.stun>0)continue;
            if(m.kind==King){
                meteor-=dt;
                if(meteor>meteorWarning)target=h.x;
                if(meteor<=0){
                    particles(target,floorY-30,0);shake=.18f;
                    if(std::abs(h.x-target)<92 && h.inv<=0){
                        hurt(16);if(mode==Lost)return;
                    }
                    meteor=3.9f;
                }
            }
            if(m.timer>0){
                m.timer-=dt*pace();
                if(m.timer<=0){
                    m.recover=.26f;
                    m.wait=(m.kind==King?1.55f:1.75f)/pace();
                    if(m.kind==Slime || m.kind==Bat){
                        m.x=std::clamp(m.aim,55.f,1225.f);
                        if(std::abs(m.x-h.x)<85 && std::abs(m.alt-h.y)<95)hurt(s.damage);
                    }else{
                        shake=.15f;
                        // Ground shockwaves always follow the floor. Jump or guard.
                        for(int dir:{-1,1})shoot(m.x,floorY-24,m.x+dir*800,floorY-24,0,s.damage,285*pace());
                    }
                    particles(m.x,m.alt-35,0);
                    if(mode==Lost)return;
                }
            }else{
                m.face=dx>0?1:-1;
                float range=m.kind==Slime?325:m.kind==Bat?425:505;
                if(d>range || (m.wait>0 && d>100)){
                    bool blocked=false;
                    for(auto& other:mobs)
                        if(other.hp>0 && other.height()==m.height() && (other.x-m.x)*m.face>0 &&
                           std::abs(other.x-m.x)<100 && std::abs(h.x-other.x)<d)blocked=true;
                    if(!blocked)m.x+=m.face*dt*s.speed*pace();
                }
                else if(m.wait<=0 && attackGap<=0 &&
                        (m.kind!=King || meteor>meteorWarning+s.windup/pace())){
                    // Leave a clear reaction window before the next monster winds up.
                    attackGap=(s.windup+.20f)/pace();
                    m.timer=s.windup;m.aim=h.x;m.alt=h.y;
                }
            }
        }
        shots.erase(std::remove_if(shots.begin(),shots.end(),[](auto b){return b.life<=0 || b.x<0 || b.x>1280 || b.y>535;}),shots.end());
        mobs.erase(std::remove_if(mobs.begin(),mobs.end(),[](auto m){return m.hp<=0;}),mobs.end());
        if(mobs.empty()){
            shots.clear();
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


