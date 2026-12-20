#include "Campaign.hpp"
#include <cassert>
#include <iostream>

using namespace hota;
int main(){
    Campaign timing;timing.enter();
    timing.mobs[0].x=400;timing.mobs[0].wait=0;
    timing.mobs.push_back({Bat,480,0,0,0,timing.maxHp(Bat)});
    timing.tick(.01f,{});
    assert(timing.mobs[0].timer>0 && timing.mobs[1].timer==0);
    float aim=timing.mobs[0].aim;
    Input retreat;retreat.move=-1;
    for(int i=0;i<110;i++)timing.tick(.01f,retreat);
    assert(timing.mobs[0].aim==aim && timing.h.hp==100 && timing.mobs[1].timer==0);
    Campaign slam;slam.enter();slam.mobs={{Golem,495,0,0,0,100}};
    for(int i=0;i<135;i++)slam.tick(.01f,{});
    assert(slam.shots.size()==2 && slam.shots[0].vy==0 && slam.shots[1].vy==0);
    Campaign ptest;ptest.enter();
    Input jump;jump.jump=true;ptest.tick(.01f,jump);
    for(int i=0;i<80;i++)ptest.tick(.01f,{});
    assert(ptest.h.grounded && ptest.h.y==395);
    Input down;down.drop=true;ptest.tick(.01f,down);
    for(int i=0;i<45;i++)ptest.tick(.01f,{});
    assert(ptest.h.y==floorY);
    for(int r=0;r<6;r++){
        Campaign t;t.role=r;t.enter();t.mobs[0].x=405;
        Input strong;strong.aimX=405;strong.heavy=true;t.tick(.01f,strong);
        for(int i=0;i<50;i++)t.tick(.01f,{});
        assert(t.kills==1 || t.mobs.front().hp<t.maxHp(Slime));
        t.h.block=.1f;t.hurt(20);assert(t.h.hp==100);
    }
    Campaign bow;bow.role=1;bow.enter();Input fire;fire.slash=true;fire.aimX=50;fire.aimY=220;
    bow.tick(.01f,fire);assert(bow.shots.size()==1 && bow.shots[0].vx<0 && bow.shots[0].vy<0);
    Campaign nightmare;nightmare.level=3;
    assert(nightmare.maxHp(King)>ptest.maxHp(King));
    Campaign g;g.level=0;
    assert(!g.buy(0));
    g.enter();
    for(int i=0;i<60*90 && g.mode==Fight;i++)g.tick(1.f/60,{});
    assert(g.mode==Lost);
    g.enter();assert(g.h.hp==100 && g.gold==0);
    g.mode=Market;g.gold=39;
    assert(!g.buy(0) && g.gold==39);
    assert(g.buy(1) && g.armor==1 && g.gold==4);
    g.gold=500;assert(g.buy(0) && g.damage()==24 && g.price(0)==65);
    for(int i=0;i<3;i++)assert(g.buy(2));
    assert(!g.buy(2) && g.potions==5);
    g.enter();g.gold+=20;g.kills++;g.potions--;g.mode=Lost;g.enter();
    assert(g.gold==415 && g.kills==0 && g.potions==5 && g.stage==1);
    g.h.hp=25;Input p;p.potion=true;g.tick(.01f,p);
    assert(g.h.hp==65 && g.potions==4);
    g.mode=Paused;float time=g.time;g.tick(.1f,p);assert(time==g.time);
    g.enter();assert(g.mode==Fight);
    g.stage=2;g.wave=2;g.mobs.clear();g.spawn();g.meteor=.005f;
    g.target=g.h.x;g.tick(.01f,{});assert(g.h.hp==53);
    Input dodge;dodge.dodge=true;g.meteor=.005f;g.h.inv=0;g.tick(.01f,dodge);
    assert(g.h.hp==53);
    for(int fps:{30,60,120}){
        Campaign a;a.enter();
        int shops=0;
        for(int i=0;i<fps*180 && a.mode!=Won;i++){
            if(a.mode==Market){
                ++shops;
                assert(a.buy(0));assert(a.buy(1));while(a.potions<5 && a.gold>=15)a.buy(2);a.enter();
            }
            if(a.mode!=Fight)std::cerr<<fps<<" "<<a.stage<<" "<<a.wave<<" "<<a.kills<<std::endl;
            assert(a.mode==Fight);
            Input in;
            auto& h=a.h;
            if(!a.mobs.empty()){
                auto nearest=std::min_element(a.mobs.begin(),a.mobs.end(),[&](auto x,auto y){
                    return std::abs(x.x-h.x)<std::abs(y.x-h.x);
                });
                float dx=nearest->x-h.x;
                if(std::abs(dx)>125 || h.face*dx<0)in.move=dx>0?1:-1;
                in.burst=h.energy>=60 && std::abs(dx)<245;
                in.slash=std::abs(dx)<175;
                in.potion=h.hp<64;
                in.drop=a.h.y<=395;in.jump=nearest->timer>0 && nearest->timer<.25f;
                in.dodge=(a.meteor>0 && a.meteor<.2f) || (nearest->timer>0 && nearest->timer<.12f && std::abs(nearest->aim-h.x)<85);
                for(auto b:a.shots)if(b.type<2 && std::abs(b.x-h.x)<100)in.guard=true;
            }
            a.tick(1.f/fps,in);
        }
        std::cout<<fps<<" fps: "<<a.kills<<" kills, "<<shops<<" shops, "<<a.h.hp<<" HP left\n";
        assert(a.mode==Won && a.kills==18 && shops==2);
        a.enter();assert(a.mode==Ready && a.gold==0 && a.stage==0);
    }
}




