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
    std::vector<sf::Texture> clips[14];
    int lang=0;
    string tr(string a,string b,string c)const{return lang==0?a:lang==1?b:c;}
    string role()const{
        string names[]={tr("Ateş Şövalyesi","Fire Knight","Feuerritter"),tr("Yaprak Okçusu","Leaf Archer","Waldschütze"),tr("Toprak Keşişi","Earth Monk","Erdmönch"),tr("Silah Ustası","Blade Keeper","Klingenmeister"),tr("Su","Water","Wasser"),tr("Rüzgâr","Wind","Wind")};
        return names[game.role];
    }
    void select(int n){
        game.role=(n+6)%6;
        string folder[]={"Fire Knight","Leaf Archer","Ground Monk","BladeKeeper","Water","Wind"};
        string paths[]={"idle","run","1_atk","2_atk","sp_atk","defend","jump_up","jump_down","take_hit","death","arrow","arrow_hit","arrow_hit_entangle","arrow_shower_effect"};
        for(int i=0;i<14;i++){
            clips[i].clear();
            string stem="image/"+folder[game.role]+"/"+paths[i]+"/"+(i==2||i==3?"atk":paths[i])+"_";
            for(int j=1;j<=48;j++){
                auto file=stem+to_string(j)+".png";
                if(!fs::exists(file))break;
                clips[i].emplace_back();
                if(!clips[i].back().loadFromFile(file)){clips[i].pop_back();break;}
            }
        }
    }
    void menu(){lastCry=-1;nextSpecial=0;lineDelay=7.f;page=ArenaPage;resetRoute();aiming=false;int r=game.role,d=game.level;game=Campaign();game.role=r;game.level=d;}
    sf::Music music;
    sf::SoundBuffer tones[6];
    sf::Sound sounds[6];
    bool audio=false,moving=false,silent=false;
    sf::SoundBuffer stories[5], cries[6][5];
    sf::Sound narrator, shout;
    int storyIndex=-1, lastCry=-1, nextSpecial=0;
    std::mt19937 combatAudio{std::random_device{}()};
    float lineDelay=7.f;
    bool speaking=false;
    float cryDelay=0, musicLevel=0;
    bool loadAudio(){
        bool ok=music.openFromFile("../demo/audio/dawn.ogg");
        for(int i=0;i<5;i++)
            ok=stories[i].loadFromFile("../demo/audio/story"+to_string(i)+".ogg") && ok;
        for(int role=0;role<6;role++)for(int line=0;line<5;line++)
            ok=cries[role][line].loadFromFile("../demo/audio/hero"+to_string(role)+"_"+to_string(line)+".ogg") && ok;
        narrator.setVolume(88);shout.setVolume(80);
        if(ok){music.setLoop(true);music.setVolume(0);music.play();}
        return ok;
    }
    void mute(){
        silent=!silent;
        if(!silent)return;
        music.setVolume(0);musicLevel=0;
        narrator.stop();shout.stop();
        for(auto& sound:sounds)sound.stop();
        storyIndex=-1;
    }
    void syncAudio(float dt){
        if(!audio || silent)return;
        bool fighting=page==ArenaPage && game.mode==Fight;
        if(!fighting){
            if(shout.getStatus()==sf::Sound::Playing)shout.stop();
            cryDelay=0;
        }
        int cue=page==Prologue?0:page==Chapter?place+1:
            page==ArenaPage && game.mode==Won?4:-1;
        if(cue!=storyIndex){
            narrator.stop();storyIndex=cue;
            if(cue>=0){narrator.setBuffer(stories[cue]);narrator.play();}
        }
        float target=narrator.getStatus()==sf::Sound::Playing?5.f:
            speaking && shout.getStatus()==sf::Sound::Playing?15.f:fighting?29.f:game.mode==Paused?6.f:15.f;
        musicLevel+=std::clamp(target-musicLevel,-dt*180,dt*38);
        music.setVolume(musicLevel);
    }
    void battleCry(int style){
        if(silent || shout.getStatus()==sf::Sound::Playing)return;
        if(!audio || cryDelay>0)return;
        // Reserve dialogue for specials. Short efforts never repeat back to back.
        speaking=style==2 && lineDelay<=0;
        int index;
        if(speaking){
            index=3+nextSpecial;
            nextSpecial=1-nextSpecial;
            lineDelay=14.f;
        }else{
            index=lastCry<0?int(combatAudio()%3):(lastCry+1+int(combatAudio()%2))%3;
            lastCry=index;
        }
        shout.setBuffer(cries[game.role][index]);
        shout.setVolume(speaking?74.f:style==0?49.f:62.f);
        shout.play();
        cryDelay=speaking?2.3f:std::uniform_real_distribution<float>(1.05f,2.1f)(combatAudio);
    }
    void play(int i){if(!silent)sounds[i].play();}
    void update(float dt,Input input){
        auto& h=game.h;
        int hp=h.hp,coins=game.gold;
        float swing=h.attack,inv=h.inv;
        if(game.mode==Fight){
            cryDelay=std::max(0.f,cryDelay-dt);
            lineDelay=std::max(0.f,lineDelay-dt);
        }
        game.tick(dt,input);
        if(h.hp<hp)play(1);else if(h.inv>inv && h.block>0)play(4);
        if(game.shake==.15f && h.nova<=0)play(5);
        if(h.attack>swing){play(h.nova>0?2:0);battleCry(h.style);}
        if(game.gold>coins)play(3);
    }
    sf::Vector2f mouse{-1,-1};
    sf::RenderTarget& t;
    Arena(sf::RenderTarget& target,bool quiet):t(target){
        if(!font.loadFromFile("../demo/PixelifySans.ttf"))throw std::runtime_error("Missing PixelifySans.ttf");
        for(int i=0;i<3;i++)landscape(bg[i],i);
        pixelArt(hero,knight);pixelArt(creature[0],slime);pixelArt(creature[1],bat);
        pixelArt(creature[2],golem);pixelArt(creature[3],king);
        select(0);
        string paths[]={"idle/idle_","run/run_","1_atk/atk_","take_hit/take_hit_"};
        for(int i=0;i<2;i++)for(int j=0;j<4;j++)for(int n=1;n<24;n++){
            string file=string("../demo/guardians/")+(i?"FrostGuardian/":"DemonSlime/")+paths[j]+to_string(n)+".png";
            if(!fs::exists(file))break;
            bosses[i][j].emplace_back();bosses[i][j].back().loadFromFile(file);
        }
        std::mt19937 noise(11);
        for(int i=0;i<6;i++){
            std::vector<sf::Int16> samples;
            float low=0;
            int count=i==2?17000:8500;
            for(int j=0;j<count;j++){
                float u=float(j)/count,sec=j/22050.f;
                float white=float(noise()%2001)/1000-1;
                low+=.17f*(white-low);
                float body=std::sin(6.283f*sec*(120-64*u));
                float ring=std::sin(sec*6911)+.52f*std::sin(sec*10245);
                float sample[]={low*std::sin(u*3.14f)*2,body*.8f+low,
                    low*1.6f+.35f*std::sin(sec*1510)*std::sin(sec*27),
                    .32f*(std::sin(sec*4150)+std::sin(sec*(u>.28f?6219:4150))),
                    .45f*ring+low,body+white*.3f};
                samples.push_back(5500*sample[i]*std::min(1.f,j/75.f)*std::exp(-u*(i==0?2:4)));
            }
            tones[i].loadFromSamples(samples.data(),samples.size(),1,22050);
            sounds[i].setBuffer(tones[i]);
        }
        if(!quiet)audio=loadAudio();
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
        int clip=game.mode==Lost?9:h.hurt>0?8:h.block>0?5:h.attack>0?2+h.style:!h.grounded?(h.vy<0?6:7):moving&&game.mode==Fight?1:0;
        auto& v=clips[clip];
        sf::Sprite sp;
        if(!v.empty()){
            int hold[]={7,12,9,7,5,4};
            int i=int(game.time*(clip==1?14:9))%v.size();
            if(clip>=2&&clip<=4)i=int(v.size()*(1-h.attack/h.duration));
            if(clip==5)i=std::min(hold[game.role],int(h.block*33));
            if(clip==8)i=int(v.size()*(1-h.hurt/.23f));
            if(clip==9)i=int(game.death*19);
            sp.setTexture(v[std::clamp(i,0,int(v.size())-1)]);sp.setOrigin(132,127);sp.setScale(h.face*3,3);
        }else{
            C colors[]={paper,rgb(0x74ff90),gold,rgb(0xff91fd),blue,rgb(0xafffee)};
            sp.setColor(colors[game.role]);sp.setTexture(hero);sp.setOrigin(10,18);sp.setScale(6*h.face,6);
            sp.setRotation(h.attack>0?15*h.face:0);y+=std::sin(game.time*7)*3;
        }
        sp.setPosition(x,y);
        if(h.inv>0 && int(game.time*20)%2)sp.setColor(C(150,240,255,130));
        t.draw(sp);
        if(h.block>0)box(t,x+h.face*54,y-115,6,110,h.block<.22f?gold:blue);
        if(h.attack>.12f && game.role!=1 && v.empty()){
            for(int i=0;i<36;i++)box(t,x+h.face*(85+std::sin(.087f*i)*85)-6,y-218+i*6,12,6,i<18?paper:gold);
        }
    }
    void enemy(const Monster& m){
        auto s=species[m.kind];float x=m.x;
        float phase=game.time*(m.kind==Bat?10:5)+x*.01f;
        float y=floorY-m.height()-(m.kind==Bat?std::sin(phase)*12:0);
        box(t,x-48,floorY-6,96,10,C(10,3,24,130));
        float progress=m.timer>0?1-m.timer/s.windup:0;
        if(m.timer>0){
            if(m.kind==Slime||m.kind==Bat){
                box(t,m.aim-85,m.alt-95,170,95,C(255,60,35,65));
                box(t,m.aim-85,m.alt-8,170,8,red);
                box(t,m.aim-85,m.alt-8,170*progress,8,gold);
                float u=std::clamp((progress-.38f)/.62f,0.f,1.f);
                x+=(m.aim-x)*u;y+=(m.alt-y)*u-std::sin(3.14f*u)*(m.kind==Bat?35:100);
            }else{
                y-=std::sin(progress*3.14f)*58;
                for(int dir:{-1,1}){
                    box(t,x+dir*56-20,y-72-progress*72,40,44,rgb(0x6a506b));
                    box(t,x+dir*56-20,y-72-progress*72,40,8,gold);
                    box(t,x,floorY-6,dir*progress*340,6,red);
                }
            }
        }else if(m.kind==Bat && m.recover>0)y+=(m.alt-y)*m.recover/.26f;
        else if(m.kind==Slime)y-=std::abs(std::sin(phase))*18;
        sf::Sprite sp(creature[m.kind]);auto sz=sp.getTexture()->getSize();
        sp.setOrigin(sz.x*.5f,sz.y);sp.setPosition(x,y);
        sp.setScale(-m.face*s.size,s.size*(1+std::sin(phase)*.045f-(m.timer>0?.11f:0)));
        if(m.timer>0)sp.setColor(C(255,150,155));
        if(m.flash>0)sp.setColor(C(255,255,255,120));
        if(m.kind==Bat){
            for(int side:{-1,1}){
                sf::Sprite wing(creature[Bat],sf::IntRect(side<0?0:20,0,7,13));
                wing.setOrigin(side<0?7:0,6);wing.setPosition(x+side*25,y-28);
                wing.setScale(4,4);wing.setRotation(side*std::sin(phase*1.8f)*48);t.draw(wing);
            }
            sp.setTextureRect({7,0,13,13});sp.setOrigin(6.5f,13);
        }
        if(m.stun>0)sp.setColor(blue);
        sp.setRotation(m.face*(m.flash>0?-15:m.recover>0?12:progress*10));
        float top=y-sz.y*s.size-24;
        if(m.boss>=0 && !bosses[m.boss][0].empty()){
            int k=m.flash>0?3:m.timer>0?2:m.wait>0?0:1;
            auto& seq=bosses[m.boss][k];
            if(!seq.empty()){
                int f=k==2?int(progress*seq.size()):int(game.time*11)%seq.size();
                sp.setTexture(seq[std::clamp(f,0,int(seq.size())-1)],true);
                sp.setOrigin(m.boss?95:145,m.boss?110:158);
                sp.setScale(-m.face*1.65f,1.65f);top=y-198;
            }
        }
        t.draw(sp);
        float barX=std::clamp(x,68.f,1212.f);
        panel(barX-53,top-5,106,14);bar(barX-50,top-2,100,8,float(m.hp)/(game.maxHp(m.kind)+(m.boss>=0?guardianBonus:0)),red);
        if(m.timer>0){
            float warnY=std::max(134.f,top-46);
            bool ground=m.kind==Golem || m.kind==King;
            string action=ground?tr("ZIPLA","JUMP","SPRING"):tr("KAÇ","DODGE","WEG");
            box(t,barX-53,warnY,106,35,ink);
            label(action,barX,warnY+5,18,gold,.5f);
            bar(barX-50,warnY+26,100,5,progress,red);
        }else{
            const char* en[]={"Slime","Nightwing","Stone giant","Ember king"};
            const char* de[]={"Schleim","Nachtflügel","Steinriese","Glutkönig"};
            string n=tr(s.name,en[m.kind],de[m.kind]);
            if(m.boss>=0)n=m.boss?tr("Buz Muhafızı","Frost Guardian","Frostwächter"):tr("İblis","Demon Slime","Schleimdämon");
            sf::Text name(sf::String::fromUtf8(n.begin(),n.end()),font,19);
            name.setOutlineThickness(2);name.setOutlineColor(ink);
            name.setPosition(barX-name.getLocalBounds().width/2,top-35);t.draw(name);
        }
    }
    string zone(int i){
        const char* en[]={"Moonlit Forest","Crystal Pass","Ash Castle"};
        const char* de[]={"Mondwald","Kristallpass","Ascheburg"};
        return tr(zones[i],en[i],de[i]);
    }
    string notice(){
        auto s=game.message;
        if(s=="Sınır doldu")return tr(s,"Limit reached","Limit erreicht");
        if(s=="Altın yetersiz")return tr(s,"Not enough gold","Zu wenig Gold");
        if(s=="Satın alındı")return tr(s,"Purchased","Gekauft");
        return s.substr(0,s.find(' '))+tr(" can"," HP"," LP");
    }
    enum Page { ArenaPage, Prologue, World, Chapter };
    Page page=ArenaPage;
    // A single lane keeps movement, clicks and chapter entry on the same route.
    static constexpr int chestGold=12;
    static constexpr float stride=400, startX=92, roadY=470;
    float x=startX, goal=startX, rewardTime=0, blockedTime=0;
    int current=0, place=-1, facing=1;
    bool opened=false, walking=false;
    float gateX(int i)const{return 360+stride*i;}
    float stopX()const{return gateX(current)-54;}
    float chestX()const{return 200+stride*current;}
    bool arrived()const{return x==stopX();}
    void resetRoute(){
        current=0;place=-1;x=goal=startX;facing=1;
        rewardTime=blockedTime=0;walking=opened=false;
    }
    bool aiming=false;
    std::vector<sf::Texture> bosses[2][4];
    void advance(){
        aiming=false;
        if(page==Prologue){page=World;return;}
        if(page==World){
            if(arrived()){place=current;page=Chapter;rewardTime=blockedTime=0;}
            else goal=stopX();
            return;
        }
        if(page==Chapter){
            game.stage=place;game.savedGold=game.gold;game.savedPotions=game.potions;game.savedKills=game.kills;game.mode=Ready;game.enter();page=ArenaPage;return;
        }
        if(game.mode==Ready){page=Prologue;return;}
        if(game.mode==Won){menu();return;}
        if(game.mode==Market){
            current=game.stage+1;game.mode=Ready;page=World;place=-1;
            x=goal=startX+stride*current;opened=walking=false;facing=1;
            return;
        }
        game.enter();
    }
    void travel(float dt,int dx,int dy){
        game.time+=dt;
        rewardTime=std::max(0.f,rewardTime-dt);
        blockedTime=std::max(0.f,blockedTime-dt);
        int dir=dx?dx:-dy;
        if(dir)goal=x+dir*300.f;
        goal=std::clamp(goal,startX+stride*current,stopX());
        float step=std::clamp(goal-x,-245*dt,245*dt);
        walking=step!=0;
        if(walking)facing=step>0?1:-1;
        x+=step;
        if(dir)goal=x;
        if(!opened && x>=chestX()-12){
            opened=true;game.gold+=chestGold;rewardTime=2.2f;play(3);
        }
    }
    void routeClick(){
        if(over(866,601,366,53)){advance();return;}
        if(!over(40,100,1200,454))return;
        int i=int(mouse.x-40)/400;
        if(i!=current){
            goal=x;
            if(i>current)blockedTime=2;
            return;
        }
        blockedTime=0;
        if(mouse.y<245 || mouse.x>=stopX()-25)advance();
        else if(std::abs(mouse.x-chestX())<30)goal=chestX()+28;
        else goal=mouse.x;
    }
    void coin(float cx,float cy,float u){
        auto r=[&](int w,int h,C c){box(t,cx-w*u,cy-h*u,w*2*u,h*2*u,c);};
        r(4,6,ink);r(5,4,ink);r(3,5,gold);r(4,3,gold);r(2,4,rgb(0xd77a24));
        box(t,cx-u,cy-3*u,2*u,5*u,paper);
    }
    void treasure(){
        float q=chestX();
        box(t,q-29,roadY,58,6,C(0,0,0,120));
        box(t,q-24,roadY-25,48,29,ink);
        box(t,q-20,roadY-21,40,20,rgb(0xb75631));
        for(int d:{-1,1})box(t,q+d*15-2,roadY-19,4,18,gold);
        float lid=roadY-(opened?45:35);
        box(t,q-24,lid,48,18,ink);box(t,q-20,lid+3,40,10,opened?rgb(0x653241):rgb(0xe18238));
        box(t,q-20,lid+3,40,3,gold);
        if(!opened){
            box(t,q-6,roadY-23,12,12,gold);box(t,q-2,roadY-20,4,6,ink);
            coin(q,roadY-60+4*std::sin(game.time*4),1.6f);
        }else if(rewardTime>0){
            float age=2.2f-rewardTime;
            for(int j=-2;j<=2;j++){
                float u=(age-.06f*std::abs(j))/.85f;
                if(u>=0 && u<1)coin(q+j*u*38,roadY-34-340*u*(1-u),1.6f);
            }
            float y=roadY-176-std::min(age*45,22.f);
            panel(q-105,y,210,49,gold);coin(q-79,y+24,2);
            label("+"+to_string(chestGold)+tr(" altın"," gold"," Gold"),q+15,y+12,26,gold,.5f);
        }
    }
    void world(){
        box(t,0,0,W,H,ink);
        coin(66,51,rewardTime>1.8f?3:2.4f);
        label(to_string(game.gold)+tr(" altın"," gold"," Gold"),94,39,26,gold);
        center(tr("Şafak Vadisi","Vale of Dawn","Tal der Morgenröte"),31,38,paper);
        label(to_string(current)+" / 2 "+tr("mühür","seals","Siegel"),1236,39,24,blue,1);
        for(int i=0;i<stages;i++){
            float left=40+i*stride, mid=left+200, gx=gateX(i);
            bool active=i==current,locked=i>current;
            C c=active?gold:locked?muted:blue;
            sf::Sprite scene(bg[i],sf::IntRect(i==2?62:136,0,125,141));
            scene.setPosition(left,100);scene.setScale(3.2f,3.2f);t.draw(scene);
            if(!active)box(t,left,100,400,452,C(10,9,30,locked?155:100));
            box(t,left,100,400,110,C(14,14,35,216));
            box(t,left,100,400,4,active?gold:locked?edge:blue);
            if(i)box(t,left-2,100,4,452,ink);
            label("0"+to_string(i+1)+"   "+zone(i),mid,125,27,active?paper:c,.5f);
            string state=active?(current==0?tr("BAŞLANGIÇ","START","START"):tr("SIRADAKİ","NEXT","NÄCHSTES")):
                locked?tr("Kilitli   /   Önce bölüm ","Locked   /   Clear stage ","Gesperrt   /   Erst Gebiet ")+to_string(i):
                tr("Tamamlandı","Cleared","Geschafft");
            label(state,mid,170,20,c,.5f);
            box(t,left,470,400,41,rgb(0x28213e));
            box(t,left,470,400,6,active?rgb(0x8dd690):edge);
            for(int j=0;j<20;j++)box(t,left+j*20,476,10,3+j*7%8,edge);
            // Stone arch with a luminous portal or iron bars.
            box(t,gx-42,380,84,94,ink);box(t,gx-32,368,64,16,ink);
            box(t,gx-26,376,52,10,c);box(t,gx-23,388,46,81,active?rgb(0x9a4933):rgb(0x282445));
            if(active){
                box(t,gx-16,400,32,69,rgb(0xff983d));box(t,gx-9,410,18,59,paper);
            }else if(locked){
                for(int j=-1;j<=1;j++)box(t,gx+j*15-3,387,6,82,edge);
                box(t,gx-12,407,24,23,c);box(t,gx-7,412,14,14,ink);
                box(t,gx-18,422,36,26,c);box(t,gx-3,428,6,13,ink);
            }else{
                for(int j=0;j<4;j++)box(t,gx-16+j*4,427+j*4,6,6,blue);
                for(int j=0;j<6;j++)box(t,gx-4+j*4,439-j*4,6,6,blue);
            }
            for(int d:{-1,1})for(int j=0;j<5;j++){
                box(t,gx+d*32-7,387+j*17,14,14,edge);
                box(t,gx+d*32-7,387+j*17,14,3,c);
            }
            if(active){
                float y=330+5*std::sin(game.time*4);
                for(int j=0;j<5;j++)box(t,gx-18+4*j,y+4*j,36-8*j,4,gold);
                for(int j=0;j<12;j++)box(t,left+54+j*20,492,11,4,gold);
            }
            box(t,left,511,400,41,ink);
            label(to_string(waves[i].size())+tr(" dalga"," waves"," Wellen"),mid,520,20,c,.5f);
        }
        treasure();
        box(t,x-26,roadY,52,6,C(0,0,0,125));
        sf::Sprite marker(hero);marker.setScale(facing*3,3);marker.setOrigin(10,20);
        auto& seq=clips[walking?1:0];
        if(!seq.empty()){
            marker.setTexture(seq[int(game.time*(walking?14:8))%seq.size()],true);
            marker.setOrigin(game.role==0?132:144,game.role==2?121:127);marker.setScale(facing*1.65f,1.65f);
        }
        marker.setPosition(x,roadY);t.draw(marker);
        string target=tr("Bölüm ","Stage ","Gebiet ")+to_string(current+1)+" / 3    "+zone(current);
        label(target,48,582,30,gold);
        string objective=tr("3 dalgayı geç","Clear 3 waves","Besiege 3 Wellen")+
            (current<2?tr(" ve mührü al."," and claim the seal."," und hol das Siegel."):
                       tr(" ve Köz Kralı'nı yen."," and defeat the Ember King."," und besiege den Glutkönig."));
        if(blockedTime>0)objective=tr("Kilitli! Önce bu bölümü tamamla.","Locked! Finish this stage first.","Gesperrt! Schließe erst dieses Gebiet ab.");
        label(objective,48,629,23,blockedTime>0?gold:paper);
        label(tr("D / Sağ ile ilerle veya altın kapıya tıkla.","Move with D / Right or click the golden gate.","Mit D / Rechts gehen oder das goldene Tor anklicken."),48,671,19,muted);
        button(866,601,366,(arrived()?tr("Bölüme gir","Enter stage","Betreten"):tr("Kapıya git","Go to gate","Zum Tor"))+"   [ ENTER ]");
    }
    void story(){
        bool intro=page==Prologue;
        int n=intro?0:place+1;
        string lines[]={
            tr("Köz Kralı gün doğarken güneşi çaldı.","At dawn, the Ember King stole the sun.","Bei Tagesanbruch stahl der Glutkönig die Sonne."),
            tr("Ormanda bir çan çalıyor. İpi tutan el artık insan değil.","A bell tolls in the woods. No human hand pulls its rope.","Eine Glocke läutet im Wald. Kein Mensch zieht am Seil."),
            tr("Geçitteki buzun altında son güneş ışığı titriyor.","The last ray of sunlight flickers beneath the ice.","Unter dem Eis flackert der letzte Sonnenstrahl."),
            tr("İki mühür birleşti. Kalenin kapısı aralandı.","The seals join. The castle gate creaks open.","Die Siegel vereinen sich. Das Burgtor öffnet sich.")};
        string tasks[]={
            tr("Orman ve geçitteki mühürleri bul. Kaleye şafağı geri getir.","Find both seals in the forest and pass. Bring back dawn.","Finde die Siegel in Wald und Pass. Lass die Sonne aufgehen."),
            tr("İblisi yen ve çanın içindeki mührü al.","Slay the demon and take the seal inside the bell.","Besiege den Dämon und hole das Siegel aus der Glocke."),
            tr("Buz Muhafızı bir mührü göğsünde saklıyor.","The Frost Guardian carries a seal in its chest.","Der Frostwächter trägt ein Siegel in seiner Brust."),
            tr("Kralın tacını kır. Güneşi serbest bırak.","Break the crown. Free the sun.","Zerbrich die Krone. Befreie die Sonne.")};
        panel(116,102,1048,456,gold);
        center(intro?tr("Çalınan Şafak","The Stolen Dawn","Die gestohlene Morgenröte"):zone(place),152,40,gold);
        center(lines[n],239,24);center(tasks[n],293,23,blue);
        center(intro?tr("Ormandan başla. Her bölümde 3 dalgayı geç.","Start in the forest. Clear 3 waves per stage.","Beginne im Wald. Besiege 3 Wellen pro Gebiet."):role(),372,21,muted);
        if(audio)center(silent?tr("[M] Sesi aç","[M] Unmute","[M] Ton an"):
            tr("[N] Tekrar dinle     [M] Sesi kapat","[N] Replay     [M] Mute","[N] Wiederholen     [M] Ton aus"),415,17,muted);
        button(412,453,456,(intro?tr("Harita","Map","Karte"):tr("Savaş","Fight","Kampf"))+"   [ ENTER ]");
    }

    void hud(){
        auto& g=game;auto h=g.h;
        if(page!=Prologue){
        panel(24,22,337,106);
        label(role(),43,37,21,gold);label(to_string(h.hp)+" / 100",341,37,20,paper,1);
        bar(43,66,298,15,h.hp/100.f,red);bar(43,91,298,10,h.energy/100.f,blue);
        label(tr("BÖLÜM  0","STAGE  0","GEBIET  0")+to_string(g.stage+1)+"   /   03",640,28,19,gold,.5f);
        center(zone(g.stage),56,35);
        panel(950,22,306,81);
        label(tr("DALGA  ","WAVE  ","WELLE  ")+to_string(g.wave+1)+" / 3",969,38,21);
        label(to_string(g.gold)+tr(" ALTIN"," GOLD"," GOLD"),1236,38,21,gold,1);
        label(tr("Güç +","Power +","Kraft +")+to_string(g.sword)+tr("     Zırh +","   Armor +","   Schutz +")+to_string(g.armor)+tr("     İksir ","   Potions ","   Trank ")+to_string(g.potions),969,71,18,muted);
        }
        if(page==Prologue){
        box(t,0,600,W,120,ink);box(t,0,600,W,2,edge);
        const string keys[]={"A / D","SPACE","S","Q","W","E","R","SHIFT","H","ESC"};
        const string help[]={tr("Hareket","Move","Laufen"),tr("Zıpla","Jump","Springen"),tr("İn","Drop","Runter"),tr("Hızlı","Light","Leicht"),tr("Ağır","Heavy","Schwer"),tr("Savun","Guard","Block"),tr("Özel","Special","Spezial"),tr("Atıl","Dash","Sprint"),tr("İksir","Potion","Trank"),tr("Mola","Pause","Pause")};
        for(int i=0;i<10;i++){
            int x=64+i*128;
            C c=(i==6&&h.energy<60)||(i==7&&h.dashCD>0)||(i==8&&!g.potions)?edge:gold;
            label(keys[i],x,623,22,c,.5f);label(help[i],x,661,18,muted,.5f);
            if(i==6||i==7)bar(x-46,692,92,4,i==6?h.energy/60.f:1-h.dashCD/1.15f,blue);
        }
        return;
        }
        if(g.mode==Ready){
            panel(355,125,570,384,gold);
            center("HERO OF THE ARENA",147,35,gold);
            string diff[]={tr("Kolay","Easy","Leicht"),tr("Normal","Normal","Normal"),tr("Zor","Hard","Schwer"),tr("Kâbus","Nightmare","Albtraum")};
            string langs[]={"Türkçe","English","Deutsch"};
            string options[]={role(),diff[g.level],langs[lang]};
            string titles[]={tr("Kahraman","Hero","Held"),tr("Zorluk","Difficulty","Stufe"),tr("Dil","Language","Sprache")};
            for(int i=0;i<3;i++){
                int y=205+i*75;
                box(t,378,y,524,61,over(378,y,524,61)?edge:rgb(0x28243c));
                label(titles[i],396,y+21,21,muted);
                label("<",579,y+18,26,gold);
                label(options[i],735,y+18,25,paper,.5f);
                label(">",865,y+18,26,gold);
            }
            string skills[]={tr("Alev patlaması","Flame burst","Feuerstoß"),tr("Ok yağmuru ve bağlayan ok","Arrow rain and binding shot","Pfeilregen und Fesselschuss"),tr("Sersemletme","Stun","Betäubung"),tr("Seri vuruş","Rapid strikes","Schnelle Hiebe"),tr("İyileştirme","Healing","Heilung"),tr("Hız ve dokunulmazlık","Speed and immunity","Tempo und Immunität")};
            center(skills[g.role],430,19,blue);
            center(tr("A/D   ·   Zorluk [R]   ·   Dil [T]","A/D   ·   Difficulty [R]   ·   Language [T]","A/D   ·   Stufe [R]   ·   Sprache [T]"),460,17,muted);
            center(tr("Q Hızlı   W Ağır   E Savun   R Özel   H İksir","Q Light   W Heavy   E Guard   R Special   H Potion","Q Leicht   W Stark   E Block   R Spezial   H Trank"),484,16,gold);
            button(476,533,328,tr("Başla   [ ENTER ]","Start   [ ENTER ]","Start   [ ENTER ]"));
        }else if(g.mode==Fight){
            if(g.next>0)center(tr("Dalga temizlendi!","Wave cleared!","Welle geschafft!"),550,25,gold);
            else if(g.notice>0)center(notice(),550,25,gold);
            else if(g.role==1){
                auto p=mouse;
                if(aiming){
                    sf::Vector2f start(h.x,h.y-66);
                    for(int i=1;i<22;i++){
                        auto v=start+(p-start)*(i/22.f);box(t,v.x-2,v.y-2,5,5,gold);
                    }
                }
                box(t,p.x-14,p.y-1,29,3,gold);box(t,p.x-1,p.y-14,3,29,gold);
            }
        }
    }
    void overlay(){
        auto& g=game;
        box(t,0,0,W,H,C(7,6,23,185));panel(166,92,948,536,gold);
        if(g.mode==Market){
            center(tr("BÖLÜM TAMAMLANDI   /   ","STAGE CLEAR   /   ","GESCHAFFT   /   ")+to_string(g.gold)+tr(" ALTIN"," GOLD"," GOLD"),129,22,gold);
            center(tr("Gezgin marketi","Traveling merchant","Wanderhändler"),176,42);
            const string names[]={tr("Silah","Weapon","Waffe"),tr("Zırh","Armor","Rüstung"),tr("Can iksiri","Potion","Heiltrank")};
            const string info[]={tr("+6 saldırı","+6 attack","+6 Angriff"),tr("-4 alınan hasar","-4 damage taken","-4 Schaden"),tr("+40 can","+40 HP","+40 LP")};
            for(int i=0;i<3;i++){
                int x=201+i*300;
                panel(x,246,278,215);label(names[i],x+139,272,30,paper,.5f);
                label(info[i],x+139,316,21,blue,.5f);
                int n=i==0?g.sword:i==1?g.armor:g.potions;
                label(to_string(n)+" / "+(i==2?"5":"3"),x+139,351,18,muted,.5f);
                button(x+17,386,244,"["+to_string(i+1)+"]  "+to_string(g.price(i))+tr(" altın"," gold"," Gold"));
            }
            center(g.notice>0?notice():tr("Sonraki bölümde canın tamamen yenilenir.","Full health at the next stage.","Volles Leben im nächsten Gebiet."),483,21,paper);
            button(394,532,492,tr("Harita","Map","Karte")+"   [ ENTER ]");
        }else{
            bool lost=g.mode==Lost,won=g.mode==Won;
            center(won?tr("Arena senin!","Victory!","Sieg!"):lost?tr("Yenildin","Defeat","Niederlage"):tr("Mola","Pause","Pause"),181,57,gold);
            center(to_string(g.kills)+tr(" canavar   /   "," monsters   /   "," Monster   /   ")+to_string(g.gold)+tr(" altın"," gold"," Gold"),282,28);
            center(lost?tr("Bölüm başındaki altın ve iksirlerin geri gelir.","Stage gold and potions restored on retry.","Beim Neustart erhältst du Gold und Tränke zurück."):won?tr("Taç kırıldı. Vadide ilk kez gün doğdu.","The crown shatters. Dawn returns to the valley.","Die Krone zerbricht. Die Sonne geht wieder auf."):tr("Seri vuruş için hızlı saldırıyı basılı tut.","Hold light attack to chain hits.","Halte die Taste für leichte Angriffe gedrückt."),351,24,muted);
            button(428,445,424,string(won?tr("Ana ekran","Main menu","Hauptmenü"):lost?tr("Tekrar dene","Retry","Noch einmal"):tr("Devam","Resume","Weiter"))+"   [ ENTER ]");
            center(tr("Menü [B]     Çıkış [X]     Ses [M]     Dil [T]","Menu [B]     Exit [X]     Sound [M]     Language [T]","Menü [B]     Ende [X]     Ton [M]     Sprache [T]"),550,19,muted);
        }
    }
    void draw(){
        if(page!=ArenaPage){
            t.setView(sf::View(sf::FloatRect(0,0,W,H)));
            if(page==World)world();
            else {sf::Sprite back(bg[page==Chapter?place:0]);back.setScale(4,4);t.draw(back);if(page==Prologue)hud();story();}
            return;
        }
        auto& g=game;
        sf::View view(sf::FloatRect(0,0,W,H));
        if(g.shake>0)view.move(6*std::sin(g.time*131),4*std::cos(g.time*120));
        t.setView(view);
        sf::Sprite back(bg[g.stage]);back.setScale(4,4);t.draw(back);
        for(int i=0;i<44;i++)box(t,std::fmod(i*193+g.time*17,W),500-std::fmod(i*97+g.time*28,360.f),4,4,C(255,225,147,160));
        if(g.mode!=Ready)for(auto p:ledges[g.stage]){
            box(t,p.x,p.y,p.w,19,ink);box(t,p.x,p.y,p.w,5,g.stage==2?red:g.stage?blue:gold);
            for(int i=8;i<p.w-18;i+=23)box(t,p.x+i,p.y+7,17,7,edge);
        }
        for(auto b:g.shots){
            C c=b.type==0?gold:b.type==1?red:b.type==3?blue:paper;
            float len=std::max(1.f,std::hypot(b.vx,b.vy));
            for(int i=0;i<8;i++)box(t,b.x-b.vx/len*i*6,b.y-b.vy/len*i*6,10-i,10-i,c);
            if(b.type<2)box(t,b.x-10,b.y-10,23,23,red);
            else if(!clips[10].empty()){
                sf::Sprite arrow(clips[10][0]);auto size=arrow.getTexture()->getSize();
                arrow.setOrigin(size.x/2,size.y/2);arrow.setPosition(b.x,b.y);
                arrow.setRotation(std::atan2(b.vy,b.vx)*57.296f);t.draw(arrow);
            }
        }
        for(auto fx:g.impacts){
            auto& seq=clips[fx.clip];
            int frame=int(fx.age*24);
            if(frame>=int(seq.size()))continue;
            sf::Sprite effect(seq[frame]);
            auto size=seq[frame].getSize();
            effect.setOrigin(size.x*.5f,size.y-1);effect.setScale(2,2);
            effect.setPosition(fx.x,fx.y);t.draw(effect);
        }
        if(g.meteor>0 && g.meteor<=meteorWarning){
            box(t,g.target-92,122,184,398,C(255,60,35,60));
            box(t,g.target-92,512,184,8,red);
            bar(g.target-92,512,184,8,1-g.meteor/meteorWarning,gold);
            float y=477-390*g.meteor/meteorWarning;
            for(int i=0;i<7;i++)box(t,g.target-4-i*5,y+i*9,8+i*10,10,i<4?gold:red);
            box(t,g.target-24,y+17,48,42,gold);
        }
        for(auto& m:g.mobs)enemy(m);
        person();
        for(auto& p:g.sparks)box(t,p.x,p.y,7,7,p.type==2?rgb(0x62ffa1):p.type==1?blue:gold);
        view.setCenter(640,360);t.setView(view);hud();
        if(g.mode!=Ready && g.mode!=Fight && (g.mode!=Lost||g.death>1.1f))overlay();
    }
    void click(){
        if(page==World){
            routeClick();
            return;
        }
        if(page!=ArenaPage){if(over(412,453,456,53))advance();return;}
        if(game.mode==Fight){aiming=game.role==1;return;}
        auto mode=game.mode;
        if(mode==Ready){
            for(int i=0;i<3;i++)if(over(378,205+i*75,524,61)){
                int step=mouse.x<650?-1:1;
                if(i==0)select(game.role+step);
                if(i==1)game.level=(game.level+step+4)%4;
                if(i==2)lang=(lang+step+3)%3;
                return;
            }
        }
        if(mode==Market){
            for(int i=0;i<3;i++)if(over(218+i*300,386,244,53) && game.buy(i))play(3);
            if(over(394,532,492,53))advance();
        }else if(mode==Won && over(428,445,424,53))menu();
        else if(mode==Ready?over(476,533,328,53):over(428,445,424,53))advance();
    }
};

#ifdef _WIN32
#include <windows.h>
static void setGameIcon(HWND window){
    for(int size : {ICON_SMALL, ICON_BIG}){
        int pixels=GetSystemMetrics(size==ICON_SMALL?SM_CXSMICON:SM_CXICON);
        HANDLE icon=LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1),
                               IMAGE_ICON,pixels,pixels,LR_SHARED);
        if(icon)SendMessageW(window,WM_SETICON,size,reinterpret_cast<LPARAM>(icon));
    }
}
#endif

int main(int argc,char** argv){
    fs::current_path(fs::absolute(argv[0]).parent_path());
    if(argc>1 && string(argv[1])=="--preview"){
        sf::RenderTexture rt;if(!rt.create(1280,720))return 1;
        Arena a(rt,true);
        for(int i=0;i<4;i++){
            a.lang=i%3;a.select(i);a.game.level=i;
            if(i>0){a.game.enter();a.game.stage=i-1;a.game.wave=2;a.game.mobs.clear();a.game.spawn();}
            if(i==2){a.game.mode=Market;a.game.mobs.clear();a.game.gold=125;}
            if(i==3){a.game.meteor=.48f;a.game.target=480;}
            if(i==1){a.mouse={72,408};a.aiming=true;}
            if(i==2){a.page=Arena::World;a.lang=0;a.game.gold=0;}
            if(i==3){a.page=Arena::Prologue;a.game.mode=Ready;}
            a.draw();rt.display();rt.getTexture().copyToImage().saveToFile("preview"+to_string(i)+".png");
        }
        a.menu();a.advance();
        // Exercise the real audio resources without playing sound during automated previews.
        sf::Listener::setGlobalVolume(0);
        if(!a.loadAudio())return 9;
        a.audio=true;a.lang=0;a.syncAudio(.05f);
        if(a.storyIndex!=0 || a.narrator.getStatus()!=sf::Sound::Playing)return 10;
        a.advance();a.syncAudio(.05f);
        if(a.narrator.getStatus()!=sf::Sound::Stopped)return 11;
        for(int r=0;r<6;r++){
            a.game.role=r;a.lastCry=-1;a.nextSpecial=0;a.lineDelay=0;
            for(int j=0;j<12;j++){
                int previous=a.lastCry;
                a.shout.stop();a.cryDelay=0;a.battleCry(j%2);
                if(a.speaking || a.lastCry==previous || a.cryDelay<1 ||
                   a.shout.getBuffer()!=&a.cries[r][a.lastCry])return 12;
            }
            for(int j=3;j<5;j++){
                a.shout.stop();a.cryDelay=a.lineDelay=0;a.battleCry(2);
                if(!a.speaking || a.lineDelay<14 || a.shout.getBuffer()!=&a.cries[r][j])return 17;
                a.shout.stop();a.cryDelay=0;a.battleCry(2);
                if(a.speaking)return 18;
            }
        }
        a.mute();
        if(a.shout.getStatus()!=sf::Sound::Stopped || a.music.getVolume()!=0)return 13;
        a.mute();
        for(int z=0;z<stages;z++){
            if(a.current!=z || a.opened || a.page!=Arena::World)return 2;
            float start=a.x;
            int balance=a.game.gold;
            if(z<2){
                a.mouse={a.gateX(z+1),430};a.click();a.travel(.05f,0,0);
                if(a.x!=start || a.blockedTime<=0)return 3;
            }
            if(z==1){a.mouse={a.gateX(z),430};a.click();}
            else a.advance();
            for(int j=0;j<30;j++)a.travel(.05f,0,0);
            if(!a.arrived() || !a.opened || a.rewardTime<=0 || a.game.gold!=balance+Arena::chestGold)return 4;
            for(int dir:{-1,1})for(int j=0;j<30;j++)a.travel(.05f,dir,0);
            if(!a.arrived() || a.game.gold!=balance+Arena::chestGold)return 5;
            a.advance();
            if(a.page!=Arena::Chapter || a.place!=z)return 6;
            a.syncAudio(.05f);
            if(a.storyIndex!=z+1 || a.narrator.getBuffer()!=&a.stories[z+1])return 14;
            a.advance();
            if(a.game.mode!=Fight || a.game.stage!=z || a.game.savedGold!=a.game.gold)return 7;
            a.syncAudio(.05f);
            if(a.narrator.getStatus()!=sf::Sound::Stopped)return 15;
            if(z!=2){a.game.mode=Market;a.advance();}
            else{
                a.game.mode=Won;a.syncAudio(.05f);
                if(a.storyIndex!=4 || a.narrator.getBuffer()!=&a.stories[4])return 16;
            }
        }
        a.menu();
        if(a.opened || a.current || a.game.gold || a.rewardTime>0)return 8;
        return 0;
    }
    auto desktop=sf::VideoMode::getDesktopMode();
    int width=std::min({1280u,desktop.width-48,(desktop.height-100)*16/9});
    sf::RenderWindow window(sf::VideoMode(width,width*9/16),"Hero of the Arena",sf::Style::Titlebar|sf::Style::Close);
#ifdef _WIN32
    setGameIcon(window.getSystemHandle());
#endif
    window.setFramerateLimit(60);window.setKeyRepeatEnabled(false);
    Arena a(window,false);auto& g=a.game;sf::Clock clock;
    using K=sf::Keyboard;
    while(window.isOpen()){
        Input input;
        sf::Event ev;
        while(window.pollEvent(ev)){
            if(ev.type==sf::Event::Closed)window.close();
            if(ev.type==sf::Event::LostFocus && g.mode==Fight){g.mode=Paused;a.aiming=false;}
            if(ev.type==sf::Event::MouseButtonReleased && ev.mouseButton.button==sf::Mouse::Left && a.aiming){
                input.slash=true;a.aiming=false;
            }
            if(ev.type==sf::Event::MouseMoved || ev.type==sf::Event::MouseButtonPressed){
                a.mouse=window.mapPixelToCoords(sf::Mouse::getPosition(window));
                if(ev.type==sf::Event::MouseButtonPressed && ev.mouseButton.button==sf::Mouse::Left)a.click();
            }
            if(ev.type!=sf::Event::KeyPressed)continue;
            auto k=ev.key.code;
            if(k==K::M){a.mute();continue;}
            if(k==K::N)a.storyIndex=-1;
            if(k==K::T){a.lang=(a.lang+1)%3;}
            if(a.page!=Arena::ArenaPage){
                if(k==K::Enter)a.advance();
                if(k==K::Escape){if(a.page==Arena::Chapter)a.page=Arena::World;else if(a.page==Arena::Prologue)a.menu();}
                continue;
            }
            if(g.mode==Ready){
                if(k==K::A||k==K::Left)a.select(g.role-1);
                if(k==K::D||k==K::Right)a.select(g.role+1);
                if(k==K::R)g.level=(g.level+1)%4;
            }
            if(k==K::B && (g.mode==Paused||g.mode==Lost||g.mode==Won))a.menu();
            if(k==K::Enter)a.advance();
            if(k==K::Escape){
                if(g.mode==Fight)g.mode=Paused;
                else if(g.mode==Paused)g.enter();
                else if(g.mode==Ready)window.close();
            }
            if(k==K::X && (g.mode==Paused||g.mode==Lost||g.mode==Won))window.close();

            if(g.mode==Market && k>=K::Num1 && k<=K::Num3 && g.buy(k-K::Num1))a.play(3);
            if(k==K::Space)input.jump=true;
            if(g.mode==Fight && k==K::R)input.burst=true;
            if(k==K::H)input.potion=true;
            if(k==K::LShift||k==K::RShift)input.dodge=true;
        }
        if(!window.isOpen())break;
        input.move=int(K::isKeyPressed(K::D)||K::isKeyPressed(K::Right))-int(K::isKeyPressed(K::A)||K::isKeyPressed(K::Left));
        input.guard=K::isKeyPressed(K::E);
        input.heavy=K::isKeyPressed(K::W);
        input.drop=K::isKeyPressed(K::S);
        input.slash|=K::isKeyPressed(K::Q);
        a.moving=input.move!=0;
        float dt=std::min(.05f,clock.restart().asSeconds());
        a.mouse=window.mapPixelToCoords(sf::Mouse::getPosition(window));
        input.aimX=a.mouse.x;input.aimY=a.mouse.y;
        if(a.page==Arena::World && window.hasFocus())a.travel(dt,input.move,int(K::isKeyPressed(K::S)||K::isKeyPressed(K::Down))-int(K::isKeyPressed(K::W)||K::isKeyPressed(K::Up)));
        float frameDt=dt;
        if(a.page==Arena::ArenaPage)do{
            float step=std::min(dt,1.f/120);a.update(step,input);dt-=step;
            input.jump=input.burst=input.potion=input.dodge=false;
        }while(dt>0);
        a.syncAudio(frameDt);
        window.clear(ink);a.draw();window.display();
    }
}


