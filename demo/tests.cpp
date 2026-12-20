#include "Campaign.hpp"
#include <cassert>
#include <iostream>

using namespace hota;
int main(){
    Campaign g;
    assert(!g.buy(0));
    g.enter();
    for(int i=0;i<60*45 && g.mode==Fight;i++)g.tick(1.f/60,{});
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
    g.target=g.h.x;g.tick(.01f,{});assert(g.h.hp==45);
    Input dodge;dodge.dodge=true;g.meteor=.005f;g.h.inv=0;g.tick(.01f,dodge);
    assert(g.h.hp==45);
    for(int fps:{30,60,120}){
        Campaign a;a.enter();
        int shops=0;
        for(int i=0;i<fps*180 && a.mode!=Won;i++){
            if(a.mode==Market){
                ++shops;
                assert(a.buy(0));assert(a.buy(1));a.enter();
            }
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
                in.jump=nearest->timer>0 && nearest->timer<.25f;
                in.dodge=a.meteor>0 && a.meteor<.2f;
            }
            a.tick(1.f/fps,in);
        }
        std::cout<<fps<<" fps: "<<a.kills<<" kills, "<<shops<<" shops, "<<a.h.hp<<" HP left\n";
        assert(a.mode==Won && a.kills==18 && shops==2);
        a.enter();assert(a.mode==Ready && a.gold==0 && a.stage==0);
    }
}
