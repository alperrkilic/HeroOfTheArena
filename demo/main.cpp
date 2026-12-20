#include "Art.hpp"
#include <SFML/Audio.hpp>
#include <filesystem>
#include <iostream>

using namespace hota;
using std::to_string;
namespace fs=std::filesystem;
const C gold=rgb(0xffd079),paper=rgb(0xfff4db),muted=rgb(0xb9bcd6),ink=rgb(0x121224),
        red=rgb(0xff6266),blue=rgb(0x5ce0ee),edge=rgb(0x49405e);
constexpr float W=1280,H=720;
struct Arena {
    Campaign game;
    sf::Font font;
    sf::Texture bg[3],creature[4],hero;
    std::vector<sf::Texture> idle,run,attack;
    sf::Music music;
    sf::SoundBuffer tones[4];
    sf::Sound sounds[4];
    bool audio=false,moving=false,silent=false;
    void play(int i){if(!silent)sounds[i].play();}
    void update(float dt,Input input){
        auto& h=game.h;
        int hp=h.hp,coins=game.gold;
        float swing=h.attack;
        game.tick(dt,input);
        if(h.hp<hp)play(1);
        if(h.attack>swing)play(h.nova>0?2:0);
        if(game.gold>coins)play(3);
    }
    sf::Vector2f mouse{-1,-1};
    sf::RenderTarget& t;
    Arena(sf::RenderTarget& target,bool quiet):t(target){
        if(!font.loadFromFile("../demo/PixelifySans.ttf"))throw std::runtime_error("Missing PixelifySans.ttf");
        for(int i=0;i<3;i++)landscape(bg[i],i);
        pixelArt(hero,knight);pixelArt(creature[0],slime);pixelArt(creature[1],bat);
        pixelArt(creature[2],golem);pixelArt(creature[3],king);
        auto frames=[](auto& v,string path,int count){
            for(int i=1;i<=count;i++){
                string file="image/Fire Knight/"+path+to_string(i)+".png";
                if(!fs::exists(file)){v.clear();return;}
                v.emplace_back();if(!v.back().loadFromFile(file)){v.clear();return;}
            }
        };
        frames(idle,"idle/idle_",8);frames(run,"run/run_",8);frames(attack,"1_atk/atk_",11);
        for(int i=0;i<4;i++){
            std::vector<sf::Int16> samples;
            float phase=0;
            int count=i==0?2300:5200;
            for(int j=0;j<count;j++){
                float u=float(j)/count;
                float hz[]={450-385*u,136-90*u,160+510*u,j<count/2?660.f:990.f};
                phase+=6.283185f*hz[i]/22050;
                samples.push_back(4200*(1-u)*(std::sin(phase)+.25f*std::sin(2*phase)));
            }
            tones[i].loadFromSamples(samples.data(),samples.size(),1,22050);
            sounds[i].setBuffer(tones[i]);
        }
        if(!quiet && fs::exists("music/Battle Encounter.ogg") && music.openFromFile("music/Battle Encounter.ogg")){
            audio=true;music.setLoop(true);music.setVolume(14);music.play();
        }
    }
    void label(string s,float x,float y,int size,C color=paper,float align=0){
        sf::Text txt(sf::String::fromUtf8(s.begin(),s.end()),font,size);
        auto b=txt.getLocalBounds();txt.setPosition(std::round(x-b.left-b.width*align),std::round(y-b.top));
        txt.setFillColor(color);t.draw(txt);
    }
    void center(string s,float y,int sz,C c=paper){label(s,640,y,sz,c,.5f);}
    void panel(float x,float y,float w,float h,C line=edge){
        box(t,x,y,w,h,line);box(t,x+2,y+2,w-4,h-4,ink);
    }
    void bar(float x,float y,float w,float h,float f,C c){
        box(t,x,y,w,h,rgb(0x39314e));box(t,x,y,w*std::clamp(f,0.f,1.f),h,c);
        box(t,x,y,w*std::clamp(f,0.f,1.f),2,C(255,255,255,70));
    }
    bool over(float x,float y,float w,float h){return sf::FloatRect(x,y,w,h).contains(mouse);}
    void button(float x,float y,float w,string s){
        C c=over(x,y,w,53)?paper:gold;box(t,x,y+4,w,53,rgb(0x8e473e));box(t,x,y,w,53,c);
        label(s,x+w/2,y+16,24,ink,.5f);
    }
    void person(){
        auto& h=game.h;
        float x=h.x,y=h.y;
        box(t,x-63,floorY-6,126,9,C(5,5,21,130));
        if(h.nova>0){
            sf::CircleShape ring(310*(1-h.nova/.4f),48);ring.setOrigin(ring.getRadius(),ring.getRadius());
            ring.setPosition(x,y-70);ring.setFillColor(C(60,196,255,30));ring.setOutlineColor(blue);
            ring.setOutlineThickness(7);t.draw(ring);
        }
        if(h.dash>0)for(int i=0;i<6;i++)box(t,x-i*27*h.face-18,y-25-i*11,45,5,blue);
        auto& v=h.attack>0?attack:(moving&&game.mode==Fight?run:idle);
        sf::Sprite sp;
        if(!v.empty()){
            int i=h.attack>0?std::clamp(int((.31f-h.attack)*35),0,10):int(game.time*(moving?14:9))%v.size();
            sp.setTexture(v[i]);sp.setOrigin(132,127);sp.setScale(h.face*3,3);
        }else{
            sp.setTexture(hero);sp.setOrigin(10,18);sp.setScale(6*h.face,6);
            sp.setRotation(h.attack>0?15*h.face:0);y+=std::sin(game.time*7)*3;
        }
        sp.setPosition(x,y);
        if(h.inv>0 && int(game.time*20)%2)sp.setColor(C(150,240,255,130));
        t.draw(sp);
        if(h.attack>.12f){
            for(int i=0;i<36;i++)box(t,x+h.face*(85+std::sin(.087f*i)*85)-6,y-218+i*6,12,6,i<18?paper:gold);
        }
    }
    void enemy(const Monster& m){
        auto s=species[m.kind];float x=m.x;
        float phase=game.time*(m.kind==Bat?10:5)+x*.01f;
        float y=floorY-m.height()-(m.kind==Bat?std::sin(phase)*12:0);
        box(t,x-48,floorY-6,96,10,C(10,3,24,130));
        if(m.timer>0){
            float left=m.face>0?x:x-s.reach;
            box(t,left,floorY-8-m.height(),s.reach,8,C(255,72,78,130));
            box(t,x,floorY-8-m.height(),s.reach*m.face*(1-m.timer/s.windup),8,red);
        }
        sf::Sprite sp(creature[m.kind]);auto sz=sp.getTexture()->getSize();
        sp.setOrigin(sz.x*.5f,sz.y);sp.setPosition(x,y);
        sp.setScale(-m.face*s.size,s.size*(1+std::sin(phase)*.045f-(m.timer>0?.11f:0)));
        if(m.timer>0)sp.setColor(C(255,150,155));
        if(m.flash>0)sp.setColor(C(255,255,255,120));
        t.draw(sp);
        float top=y-sz.y*s.size-24;
        float barX=std::clamp(x,68.f,1212.f);
        panel(barX-53,top-5,106,14);bar(barX-50,top-2,100,8,float(m.hp)/s.hp,red);
        if(m.timer>0){
            box(t,x-15,top-44,30,34,red);label("!",x,top-41,30,ink,.5f);
        }else{
            sf::Text name(sf::String::fromUtf8(s.name,s.name+std::char_traits<char>::length(s.name)),font,19);
            name.setOutlineThickness(2);name.setOutlineColor(ink);
            name.setPosition(barX-name.getLocalBounds().width/2,top-35);t.draw(name);
        }
    }
    void hud(){
        auto& g=game;auto h=g.h;
        panel(24,22,337,106);
        label("ATEŞ ŞÖVALYESİ",43,37,21,gold);label(to_string(h.hp)+" / 100",341,37,20,paper,1);
        bar(43,66,298,15,h.hp/100.f,red);bar(43,91,298,10,h.energy/100.f,blue);
        label("BÖLÜM  0"+to_string(g.stage+1)+"   /   03",640,28,19,gold,.5f);
        center(zones[g.stage],56,35);
        panel(950,22,306,81);
        label("DALGA  "+to_string(g.wave+1)+" / 3",969,38,21);
        label(to_string(g.gold)+" ALTIN",1236,38,21,gold,1);
        label("Kılıç +"+to_string(g.sword)+"     Zırh +"+to_string(g.armor)+"     İksir "+to_string(g.potions),969,71,18,muted);
        box(t,0,600,W,120,ink);box(t,0,600,W,2,edge);
        const string keys[]={"A / D","BOŞLUK","J","K","SHIFT","Q","ESC"};
        const string help[]={"Hareket","Zıpla","Kılıç","Alev halkası","Atıl","İksir","Duraklat"};
        for(int i=0;i<7;i++){
            int x=100+i*180;
            C c=(i==3&&h.energy<60)||(i==4&&h.dashCD>0)||(i==5&&!g.potions)?edge:gold;
            label(keys[i],x,623,23,c,.5f);label(help[i],x,661,20,muted,.5f);
            if(i==3||i==4)bar(x-46,692,92,4,i==3?h.energy/60.f:1-h.dashCD/1.15f,blue);
        }
        if(g.mode==Ready){
            panel(372,148,536,161,gold);
            center("HERO OF THE ARENA",170,40,gold);
            center("Canavar Avı",226,27);center("Üç bölge   /   Dokuz dalga",269,20,muted);
            button(476,533,328,"Başla   [ ENTER ]");
        }else if(g.mode==Fight){
            if(g.next>0)center("Dalga temizlendi!",550,25,gold);
            else if(g.notice>0)center(g.message,550,25,gold);
            else {
                box(t,0,544,W,42,C(15,13,35,225));
                center(g.meteor>0?"Göktaşı için kırmızı alandan çık veya SHIFT ile atıl!":"Kırmızı işarette saldırı alanından çık.   Kılıç darbeleri enerji doldurur.",555,20,paper);
            }
        }
    }
    void overlay(){
        auto& g=game;
        box(t,0,0,W,H,C(7,6,23,185));panel(166,92,948,536,gold);
        if(g.mode==Market){
            center("BÖLÜM TAMAMLANDI   /   "+to_string(g.gold)+" ALTIN",129,22,gold);
            center("Gezgin marketi",176,42);
            const string names[]={"Kılıç","Zırh","Can iksiri"};
            const string info[]={"+6 saldırı","-4 alınan hasar","+40 can"};
            for(int i=0;i<3;i++){
                int x=201+i*300;
                panel(x,246,278,215);label(names[i],x+139,272,30,paper,.5f);
                label(info[i],x+139,316,21,blue,.5f);
                int n=i==0?g.sword:i==1?g.armor:g.potions;
                label(to_string(n)+" / "+(i==2?"5":"3"),x+139,351,18,muted,.5f);
                button(x+17,386,244,"["+to_string(i+1)+"]  "+to_string(g.price(i))+" altın");
            }
            center(g.notice>0?g.message:"Sonraki bölümde canın tamamen yenilenir.",483,21,paper);
            button(394,532,492,string(zones[g.stage+1])+"   [ ENTER ]");
        }else{
            bool lost=g.mode==Lost,won=g.mode==Won;
            center(won?"Arena senin!":lost?"Yenildin":"Mola",181,57,gold);
            center(to_string(g.kills)+" canavar   /   "+to_string(g.gold)+" altın",282,28);
            center(lost?"Bölüm başındaki altın ve iksirlerin geri gelir.":won?"Köz kralı düştü. Üç bölge de güvende.":"J tuşunu basılı tutarak art arda saldırabilirsin.",351,24,muted);
            button(428,445,424,string(won?"Ana ekran":lost?"Tekrar dene":"Devam")+"   [ ENTER ]");
            center("Çıkış   [ X ]       Ses   [ M ]",550,19,muted);
        }
    }
    void draw(){
        auto& g=game;
        sf::View view(sf::FloatRect(0,0,W,H));
        if(g.shake>0)view.move(6*std::sin(g.time*131),4*std::cos(g.time*120));
        t.setView(view);
        sf::Sprite back(bg[g.stage]);back.setScale(4,4);t.draw(back);
        for(int i=0;i<44;i++)box(t,std::fmod(i*193+g.time*17,W),500-std::fmod(i*97+g.time*28,360.f),4,4,C(255,225,147,160));
        if(g.meteor>0 && g.meteor<=.85f){
            box(t,g.target-92,122,184,398,C(255,60,35,60));
            box(t,g.target-92,512,184,8,red);
            float y=477-390*g.meteor/.85f;
            for(int i=0;i<7;i++)box(t,g.target-4-i*5,y+i*9,8+i*10,10,i<4?gold:red);
            box(t,g.target-24,y+17,48,42,gold);
        }
        for(auto& m:g.mobs)enemy(m);
        person();
        for(auto& p:g.sparks)box(t,p.x,p.y,7,7,p.type==2?rgb(0x62ffa1):p.type==1?blue:gold);
        view.setCenter(640,360);t.setView(view);hud();
        if(g.mode!=Ready && g.mode!=Fight)overlay();
    }
    void click(){
        auto mode=game.mode;
        if(mode==Market){
            for(int i=0;i<3;i++)if(over(218+i*300,386,244,53) && game.buy(i))play(3);
            if(over(394,532,492,53))game.enter();
        }else if(mode==Ready?over(476,533,328,53):over(428,445,424,53))game.enter();
    }
};

int main(int argc,char** argv){
    fs::current_path(fs::absolute(argv[0]).parent_path());
    if(argc>1 && string(argv[1])=="--preview"){
        sf::RenderTexture rt;if(!rt.create(1280,720))return 1;
        Arena a(rt,true);
        for(int i=0;i<4;i++){
            if(i>0){a.game.enter();a.game.stage=i-1;a.game.wave=2;a.game.mobs.clear();a.game.spawn();}
            if(i==2){a.game.mode=Market;a.game.mobs.clear();a.game.gold=125;}
            if(i==3){a.game.meteor=.48f;a.game.target=480;}
            a.draw();rt.display();rt.getTexture().copyToImage().saveToFile("preview"+to_string(i)+".png");
        }
        return 0;
    }
    auto desktop=sf::VideoMode::getDesktopMode();
    int width=std::min({1280u,desktop.width-48,(desktop.height-100)*16/9});
    sf::RenderWindow window(sf::VideoMode(width,width*9/16),"HOTA | Canavar Avi",sf::Style::Titlebar|sf::Style::Close);
    window.setFramerateLimit(60);window.setKeyRepeatEnabled(false);
    Arena a(window,false);auto& g=a.game;sf::Clock clock;
    using K=sf::Keyboard;
    while(window.isOpen()){
        Input input;
        sf::Event ev;
        while(window.pollEvent(ev)){
            if(ev.type==sf::Event::Closed)window.close();
            if(ev.type==sf::Event::LostFocus && g.mode==Fight)g.mode=Paused;
            if(ev.type==sf::Event::MouseMoved || ev.type==sf::Event::MouseButtonPressed){
                a.mouse=window.mapPixelToCoords(sf::Mouse::getPosition(window));
                if(ev.type==sf::Event::MouseButtonPressed && ev.mouseButton.button==sf::Mouse::Left)a.click();
            }
            if(ev.type!=sf::Event::KeyPressed)continue;
            auto k=ev.key.code;
            if(k==K::Enter)g.enter();
            if(k==K::Escape){
                if(g.mode==Fight)g.mode=Paused;
                else if(g.mode==Paused)g.enter();
                else if(g.mode==Ready)window.close();
            }
            if(k==K::X && (g.mode==Paused||g.mode==Lost||g.mode==Won))window.close();
            if(k==K::M){
                a.silent=!a.silent;
                if(a.audio)a.music.setVolume(a.silent?0:14);
            }
            if(g.mode==Market && k>=K::Num1 && k<=K::Num3 && g.buy(k-K::Num1))a.play(3);
            if(k==K::Space||k==K::W)input.jump=true;
            if(k==K::K)input.burst=true;
            if(k==K::Q)input.potion=true;
            if(k==K::LShift||k==K::RShift)input.dodge=true;
        }
        if(!window.isOpen())break;
        input.move=int(K::isKeyPressed(K::D)||K::isKeyPressed(K::Right))-int(K::isKeyPressed(K::A)||K::isKeyPressed(K::Left));
        input.slash=K::isKeyPressed(K::J);
        a.moving=input.move!=0;
        float dt=std::min(.05f,clock.restart().asSeconds());
        do{
            float step=std::min(dt,1.f/120);a.update(step,input);dt-=step;
            input.jump=input.burst=input.potion=input.dodge=false;
        }while(dt>0);
        window.clear(ink);a.draw();window.display();
    }
}
