#pragma once
#include <SFML/Graphics.hpp>
#include <random>
#include "Campaign.hpp"

namespace hota {
using C=sf::Color;
inline C rgb(unsigned n){return C(n>>16,n>>8,n);}
inline void box(sf::RenderTarget& t,float x,float y,float w,float h,C c){
    sf::RectangleShape r({w,h});r.setPosition(x,y);r.setFillColor(c);t.draw(r);
}
inline const char* knight[]={
"       rrrrrrrr          ",
"     rrRRRrr  rr         ",
"    rRrr ss    r         ",
"     r  sSSsss           ",
"       sSWWWSSs          ",
"      sSWSSSSSSs         ",
"      sSSsssssss       W ",
"      sSsggggggs      WS ",
"      ssSsssssS      WSS ",
"     rRRrrSSss      WSS  ",
"    rrRrrrrrrs     WSS   ",
"  rrRrssSSSSsss   WSS    ",
" rrRrsWSSssSSsSsgWSS     ",
" rRrrsSSsgggsssgggg      ",
"rrr r ssssss  gg g       ",
"r   rsSSs sSs            ",
"    ssSs   sSs           ",
"    ssss   ssss          ",nullptr};
inline const char* slime[]={
"      d       d      ",
"     dld     dld     ",
"    dllddddddlld     ",
"    dlLLLllllddd     ",
"   dlLWWLLLlllld     ",
"  dlLWWLLLLLlllld    ",
"  dlLLLLLLLLLllld    ",
" dlllddLLLLddlllld   ",
" dlldWgdLLdWgdlLld   ",
"dlLLdggddddggdlllld  ",
"dllllddddddddllllld  ",
"dllldWdWddWdWdlllld  ",
" ddllllddddllllldd   ",
"   ddddddddddddd     ",nullptr};
inline const char* bat[]={
" d                       d ",
" dpd    d         d    dpd ",
" dPpdd  dpd     dpd  ddpPd ",
" dPPppdddPpdddddPpdddppPPd ",
"  dPppppdppPPPPPppdppppPd  ",
"  dpppdpdpPPPPPpppdpdpppd  ",
"  dppd dpddpppppddpd dppd  ",
"   dpd dpWgddpddgWpd dpd   ",
"   dd  ddggddPddggdd  dd   ",
"   d   dpddpppppddpd   d   ",
"        dpdWdddWdpd        ",
"         ddpppppdd         ",
"           ddddd           ",nullptr};
inline const char* golem[]={
"     sss      sss     ",
"    sSSSssssssSSSs    ",
"    sSWWSSSSSSSSss    ",
"   sSSSssssssssSSss   ",
"   sSssdBBddBBdssSs   ",
"   sssddddddddddsss   ",
" ssssssSSSSSSSSsssss  ",
"sWSSsSSssssssssSSsSSs ",
"sSSsssssBBbbBBssssSSss",
"sss dsSSsBBBBsSSsd sss",
"ss  dsSSsbBBbsSSsd  ss",
"sSSs dsssbbbbsssd sSSs",
"sSSss dSSssssSSd ssSSs",
"ssBss  dssssssd  ssBss",
" sss  ssSSssSSss  sss ",
"     sSSssdssSSs      ",
"    sSSssd  dssSSs    ",
"   sSSsssd  dsssSSs   ",
"   dddddd    dddddd   ",nullptr};
inline const char* king[]={
"             g             ",
"      g     gWg     g      ",
"      gg   ggGgg   gg      ",
"  r   gGgggggggggggGg   r  ",
"  Rr  ggggGggWggGgggg  rR  ",
"  gRr drrrrrrrrrrrrrd rRg  ",
"  gGRrdRRRRRRRRRRRRRdrRGg  ",
"   gGrrRRrrrrrrrrrRRrrGg   ",
"    drrrdddddddddddrrrd    ",
"    drddgWgddddd gWgddrd   ",
"   drRrdgggdddddgggdrRrd   ",
"  drRRrrddddgggddddrrRRrd  ",
" drRRRrrrdWdddddWdrrrRRRrd ",
"drRrrdrrrrdWWWWWdrrrrdrrRrd",
"drRrd drRrrdddddrrRrd drRrd",
"drrd  drRRrrrgrrrRRrd  drrd",
"dggd   drrgggWgggrrd   dggd",
"drRrd  drrrgggggrrrd  drRrd",
"drrrd  drRrrr rrRrrd  drrrd",
" ddd   drRrd   drRrd   ddd ",
"      drrrd     drrrd      ",
"     drrrrd     drrrrd     ",
"     ddddd       ddddd     ",nullptr};

inline void pixelArt(sf::Texture& tex,const char** rows){
    unsigned w=0,h=0;
    while(rows[h]){w=std::max(w,unsigned(string(rows[h]).size()));++h;}
    sf::Image im;im.create(w,h,C::Transparent);
    const string keys="dsgGWrRSlLpPbB";
    const unsigned colors[]={0x150f29,0x44406a,0xffcb50,0xff873c,0xfffadb,0x992d54,0xff5746,
        0x929ec7,0x159489,0x79f68e,0x783cbc,0xdf7afd,0x2479b0,0x5ef7ff};
    for(unsigned y=0;y<h;y++)for(unsigned x=0;rows[y][x];x++){
        size_t k=keys.find(rows[y][x]);if(k!=string::npos)im.setPixel(x,y,rgb(colors[k]));
    }
    tex.loadFromImage(im);
}

// Draw the scenery once at a quarter of the logical resolution.
inline void landscape(sf::Texture& tex,int zone){
    const unsigned schemes[][9]={
        {0x151738,0x5169a1,0xff9e98,0xffedc4,0x454577,0x292f57,0x15233c,0x39716b,0x8dd690},
        {0x130f35,0x4e367e,0x71d2ed,0xcbfafa,0x473b7a,0x332767,0x191738,0x5352ae,0x75edff},
        {0x240e31,0x9a3451,0xffab5a,0xffde7a,0x762743,0x491e3c,0x23152e,0x9d3e42,0xff913c}
    };
    auto col=[&](int i){return rgb(schemes[zone][i]);};
    sf::Image im;im.create(320,180);
    std::mt19937 rng(89+zone);
    auto rnd=[&](int n){return int(rng()%n);};
    auto rect=[&](int x,int y,int w,int h,C c){
        for(int j=std::max(0,y);j<std::min(180,y+h);j++)
            for(int i=std::max(0,x);i<std::min(320,x+w);i++)im.setPixel(i,j,c);
    };
    for(int y=0;y<180;y++){
        float f=std::min(1.f,y/105.f)*2;
        C a=col(f<1?0:1),b=col(f<1?1:2);if(f>=1)f--;
        rect(0,y,320,1,C(a.r*(1-f)+b.r*f,a.g*(1-f)+b.g*f,a.b*(1-f)+b.b*f));
    }
    for(int i=0;i<110;i++)rect(rnd(320),rnd(75),1,1,col(3));
    for(int y=-18;y<=18;y++){
        int dx=int(std::sqrt(324-y*y));rect(199-dx,54+y,dx*2,1,col(3));
    }
    for(int i=0;i<32;i++){
        int x=rnd(320),y=45+rnd(47);
        rect(x,y,10+rnd(34),1,col(2));rect(x+5,y-1,rnd(12),1,col(2));
    }
    for(int k=0;k<3;k++){
        C c=col(k+4);
        for(int x=0;x<320;x++){
            int y=84+16*k+int(9*std::sin(.044*x+2*k)+5*std::cos(.116*x+k)+3*std::sin(x*.19))+rnd(3);
            rect(x,y,1,140-y,c);
            if(zone==0 && rnd(6)==0){
                int h=6+rnd(10+k*6);rect(x,y-h,1,h+3,c);
                for(int j=2;j<h;j++){int w=j/5-j%4/2;rect(x-w,y-h+j,w*2+1,1,c);}
            }
            if(zone==1 && rnd(14)==0){
                int h=10+rnd(30);
                for(int j=0;j<h;j++){
                    int w=std::min(j/3,4);rect(x+j/5-w,y-h+j,2*w+1,1,c);
                    rect(x+j/5-w,y-h+j,1,1,col(8));
                }
            }
        }
        if(k==0){
            for(int x:{99,110,123,136,146}){
                int y=(x==123?38:54+rnd(16));
                rect(x,y,10,53,c);
                for(int j=0;j<14;j++)rect(x+5-j/2,y-14+j,j+1,1,c);
                rect(x+5,y-22,1,10,c);rect(x+6,y-22,7,3,col(2));
                for(int j=0;j<3;j++)rect(x+4,y+4+j*9,2,4,col(3));
            }
        }
    }
    for(int x=0;x<320;x++){
        int y=130+rnd(2);rect(x,y,1,50,rgb(0x121224));rect(x,y,1,5+rnd(5),col(7));
        rect(x,y-1,1,2+rnd(2),col(8));if(rnd(4)==0)rect(x,y-rnd(5),1,4,col(8));
    }
    for(int i=0;i<260;i++)rect(rnd(320),139+rnd(41),2+rnd(6),1+rnd(3),col(6));
    tex.loadFromImage(im);
}
}
