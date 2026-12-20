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
    bool classic=false;
    string tr(string a,string b,string c)const{return lang==0?a:lang==1?b:c;}
    string role()const{
        string names[]={tr("Ateş Şövalyesi","Fire Knight","Feuerritter"),tr("Yaprak Okçusu","Leaf Archer","Waldschütze"),tr("Toprak Keşişi","Earth Monk","Erdmönch"),tr("Silah Ustası","Blade Keeper","Klingenmeister"),tr("Su","Water","Wasser"),tr("Rüzgâr","Wind","Wind")};
        return names[game.role];
    }
    void select(int n){
        game.role=(n+6)%6;makeVoices();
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
    void menu(){page=ArenaPage;pos=goal={640,490};seals=loot=0;place=-1;aiming=false;int r=game.role,d=game.level;game=Campaign();game.role=r;game.level=d;}
    sf::Music music;
    sf::SoundBuffer tones[6];
    sf::Sound sounds[6];
    bool audio=false,moving=false,silent=false;
    void play(int i){if(!silent)sounds[i].play();}
    void update(float dt,Input input){
        auto& h=game.h;
        int hp=h.hp,coins=game.gold;
        float swing=h.attack,inv=h.inv;
        game.tick(dt,input);
        if(h.hp<hp){play(1);grunt(1);}else if(h.inv>inv && h.block>0)play(4);
        if(game.shake==.15f && h.nova<=0)play(5);
        if(h.attack>swing){play(h.nova>0?2:0);if(h.style||voice.getStatus()!=sf::Sound::Playing)grunt(h.style==2?2:0);}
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
        if(!quiet && fs::exists("music/moonlight.ogg") && music.openFromFile("music/moonlight.ogg")){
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
        panel(barX-53,top-5,106,14);bar(barX-50,top-2,100,8,float(m.hp)/(game.maxHp(m.kind)+(m.boss>=0?55:0)),red);
        if(m.timer>0){
            box(t,x-15,top-44,30,34,red);label("!",x,top-41,30,ink,.5f);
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
    sf::Vector2f pos{640,490},goal=pos;
    const sf::Vector2f gates[3]={{258,370},{999,370},{640,193}};
    const sf::Vector2f caches[3]={{405,178},{1112,524},{153,513}};
    int seals=0,loot=0,place=-1;
    bool aiming=false;
    sf::SoundBuffer voices[3];
    sf::Sound voice;
    std::vector<sf::Texture> bosses[2][4];
    void makeVoices(){
        voice.stop();voice.resetBuffer();
        float base[]={117,197,97,128,222,158};
        for(int i=0;i<3;i++){
            int length=i==2?11200:5600;
            std::vector<sf::Int16> data(length);
            float phase=0;
            std::mt19937 rand(77);
            for(int j=0;j<length;j++){
                float u=float(j)/length;
                float f=base[game.role]*(i==0?1.5f-u:i==1?1.2f-.6f*u:1+.45f*std::sin(u*4));
                phase+=6.283185f*f/22050;
                float amp=std::min(1.f,u*14)*std::pow(1-u,1.3f);
                float v=.23f*std::sin(phase)+.12f*(int(rand()%200)-100)/100;
                for(int k=2;k<24;k++){
                    float a=(k*f-(i==1?510:810))/180,b=(k*f-(i==2?1630:1250))/230;
                    v+=std::sin(k*phase)*(.29f*std::exp(-a*a)+.14f*std::exp(-b*b));
                }
                data[j]=std::clamp(v*amp,-1.f,1.f)*10500;
            }
            voices[i].loadFromSamples(data.data(),data.size(),1,22050);
        }
    }
    void grunt(int i){
        if(!silent){voice.setBuffer(voices[i]);voice.play();}
    }
    void advance(){
        aiming=false;
        if(page==Prologue){page=World;return;}
        if(page==World){
            if(place>=0 && !(seals&(1<<place)) && (place!=2||seals==3))page=Chapter;
            return;
        }
        if(page==Chapter){
            game.stage=place;game.savedGold=game.gold;game.savedPotions=game.potions;game.savedKills=game.kills;game.mode=Ready;game.enter();page=ArenaPage;return;
        }
        if(game.mode==Ready){page=Prologue;return;}
        if(game.mode==Won){menu();return;}
        if(game.mode==Market){
            seals|=1<<game.stage;game.mode=Ready;page=World;place=-1;goal=pos;
            return;
        }
        game.enter();
    }
    void travel(float dt,int dx,int dy){
        if(dx||dy)goal=pos+sf::Vector2f(dx*300.f,dy*300.f);
        auto d=goal-pos;float len=std::hypot(d.x,d.y);
        if(len>0)pos+=d*std::min(1.f,dt*305/len);
        pos.x=std::clamp(pos.x,75.f,1205.f);pos.y=std::clamp(pos.y,130.f,558.f);
        if(dx||dy)goal=pos;
        place=-1;
        for(int i=0;i<3;i++){
            auto a=pos-gates[i],b=pos-caches[i];
            if(std::hypot(a.x,a.y)<80)place=i;
            if(!(loot&(1<<i)) && std::hypot(b.x,b.y)<36){
                loot|=1<<i;game.gold+=12;play(3);
            }
        }
        game.time+=dt;
    }
    void world(){
        box(t,0,0,W,H,ink);
        center(tr("Şafak Vadisi","Vale of Dawn","Tal der Morgenröte"),20,37,gold);
        label(to_string(game.gold)+tr(" altın"," gold"," Gold"),61,36,22,gold);
        label(to_string((seals&1)+(seals>>1))+" / 2 "+tr("mühür","seals","Siegel"),1215,36,22,blue,1);
        for(int y=0;y<42;y++)for(int x=0;x<100;x++){
            int px=40+x*12,py=85+y*12;
            float w=std::sin(x*.38f)+std::cos(y*.54f)+std::sin(x*.13f+y*.31f);
            unsigned c=py<217+w*17?(w>0?0x703643:0x633448):px<655+w*26?(w>0?0x21534e:0x204846):(w>0?0x384f77:0x354369);
            if(std::abs(px-640-100*std::sin(py*.021f))<31)c=0x2181a1;
            box(t,px,py,12,12,rgb(c));
        }
        for(int i=0;i<155;i++){
            int x=65+i*173%1145,y=124+i*79%439;
            if(y<225 || (x>455&&x<825))continue;
            for(int j=0;j<4;j++)box(t,x-3*j,y-16+5*j,6+j*6,6,rgb(x<640?0x143933:0x798bb9));
        }
        for(int i=0;i<3;i++){
            auto p=gates[i];
            for(int j=1;j<26;j++){
                auto a=sf::Vector2f(640,490)+(p-sf::Vector2f(640,490))*(j/26.f);
                box(t,a.x,a.y,6,6,gold);
            }
            if(!(loot&(1<<i))){
                auto q=caches[i];box(t,q.x-15,q.y-10,30,22,ink);box(t,q.x-12,q.y-8,24,16,rgb(0xb86737));
                box(t,q.x-12,q.y-3,24,4,gold);box(t,q.x-3,q.y-3,6,9,gold);
            }
            C color=seals&(1<<i)?blue:i==2&&seals!=3?muted:gold;
            panel(p.x-128,p.y-91,256,38,color);
            label(zone(i),p.x,p.y-81,21,color,.5f);
            for(int dir:{-1,1})box(t,p.x+dir*27-9,p.y-37,18,53,color);
            box(t,p.x-36,p.y-35,72,16,color);box(t,p.x-17,p.y-19,34,35,ink);
        }
        sf::Sprite marker(hero);marker.setScale(3,3);marker.setOrigin(10,16);
        if(!clips[0].empty()){
            auto& seq=clips[0];marker.setTexture(seq[int(game.time*8)%seq.size()],true);
            marker.setOrigin(132,127);marker.setScale(1.45f,1.45f);
        }
        marker.setPosition(pos.x,pos.y+10);t.draw(marker);
        string hint=tr("Bir kapıya yürü veya haritaya tıkla","Walk to a gate or click the map","Gehe zu einem Tor oder klicke auf die Karte");
        if(place>=0)hint=(seals&(1<<place))?tr("Mühür alındı","Seal recovered","Siegel geborgen"):
            place==2&&seals!=3?tr("İki mühür gerekli","Two seals required","Zwei Siegel nötig"):zone(place)+"   [ ENTER ]";
        center(hint,610,25,gold);
        center(tr("Sandıklar  +12 altın","Chests  +12 gold","Truhen  +12 Gold"),661,19,muted);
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
        center(intro?tr("Harita: WASD veya fare   /   Okçu: fareyle nişan al, sol tuşu bırak","Map: WASD or mouse   /   Archer: aim and release left click","Karte: WASD oder Maus   /   Schütze: zielen und links loslassen"):role(),372,21,muted);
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
        const string keys[]={"A / D","SPACE","S",classic?"Q":"J",classic?"W":"L",classic?"R":"K",classic?"E":"F","SHIFT",classic?"H":"Q","ESC"};
        const string help[]={tr("Hareket","Move","Laufen"),tr("Zıpla","Jump","Springen"),tr("İn","Drop","Runter"),tr("Hızlı","Light","Leicht"),tr("Ağır","Heavy","Schwer"),tr("Özel","Special","Spezial"),tr("Savun","Guard","Block"),tr("Atıl","Dash","Sprint"),tr("İksir","Potion","Trank"),tr("Mola","Pause","Pause")};
        for(int i=0;i<10;i++){
            int x=64+i*128;
            C c=(i==5&&h.energy<60)||(i==7&&h.dashCD>0)||(i==8&&!g.potions)?edge:gold;
            label(keys[i],x,623,22,c,.5f);label(help[i],x,661,18,muted,.5f);
            if(i==5||i==7)bar(x-46,692,92,4,i==5?h.energy/60.f:1-h.dashCD/1.15f,blue);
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
            center(string("[C]  ")+(classic?tr("Klasik","Classic","Klassisch")+"  Q W E R":tr("Modern","Modern","Modern")+"  J L F K"),484,16,gold);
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
        if(g.mode!=Ready && g.mode!=Fight && (g.mode!=Lost||g.death>1.1f))overlay();
    }
    void click(){
        if(page==World){
            if(place>=0 && std::hypot(mouse.x-gates[place].x,mouse.y-gates[place].y)<90)advance();
            else goal=mouse;
            return;
        }
        if(page!=ArenaPage){if(over(412,453,456,53))advance();return;}
        if(game.mode==Fight){aiming=game.role==1;return;}
        auto mode=game.mode;
        if(mode==Ready){
            if(over(380,479,520,28)){classic=!classic;return;}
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
            if(i==2){a.page=Arena::World;a.lang=0;}
            if(i==3){a.page=Arena::Prologue;a.game.mode=Ready;}
            a.draw();rt.display();rt.getTexture().copyToImage().saveToFile("preview"+to_string(i)+".png");
        }
        a.menu();a.advance();a.advance();
        for(int z:{2,1,0,2}){
            a.pos=a.goal=a.gates[z];a.travel(.01f,0,0);a.advance();
            if(z==2 && !a.seals){if(a.page!=Arena::World)return 2;continue;}
            if(a.page!=Arena::Chapter)return 3;
            a.advance();
            if(a.game.mode!=Fight || a.game.stage!=z)return 4;
            if(z!=2){a.game.mode=Market;a.advance();}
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
            if(k==K::T)a.lang=(a.lang+1)%3;
            if(a.page!=Arena::ArenaPage){
                if(k==K::Enter)a.advance();
                if(k==K::Escape){if(a.page==Arena::Chapter)a.page=Arena::World;else if(a.page==Arena::Prologue)a.menu();}
                continue;
            }
            if(g.mode==Ready){
                if(k==K::A||k==K::Left)a.select(g.role-1);
                if(k==K::D||k==K::Right)a.select(g.role+1);
                if(k==K::C)a.classic=!a.classic;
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
            if(k==K::M){
                a.silent=!a.silent;if(a.silent)a.voice.stop();
                if(a.audio)a.music.setVolume(a.silent?0:14);
            }
            if(g.mode==Market && k>=K::Num1 && k<=K::Num3 && g.buy(k-K::Num1))a.play(3);
            if(k==K::Space||(!a.classic && k==K::W))input.jump=true;
            if(g.mode==Fight && k==(a.classic?K::R:K::K))input.burst=true;
            if(k==(a.classic?K::H:K::Q))input.potion=true;
            if(k==K::LShift||k==K::RShift)input.dodge=true;
        }
        if(!window.isOpen())break;
        input.move=int(K::isKeyPressed(K::D)||K::isKeyPressed(K::Right))-int(K::isKeyPressed(K::A)||K::isKeyPressed(K::Left));
        input.guard=K::isKeyPressed(a.classic?K::E:K::F);
        input.heavy=K::isKeyPressed(a.classic?K::W:K::L);
        input.drop=K::isKeyPressed(K::S);
        input.slash|=K::isKeyPressed(a.classic?K::Q:K::J);
        a.moving=input.move!=0;
        float dt=std::min(.05f,clock.restart().asSeconds());
        a.mouse=window.mapPixelToCoords(sf::Mouse::getPosition(window));
        input.aimX=a.mouse.x;input.aimY=a.mouse.y;
        if(a.page==Arena::World && window.hasFocus())a.travel(dt,input.move,int(K::isKeyPressed(K::S)||K::isKeyPressed(K::Down))-int(K::isKeyPressed(K::W)||K::isKeyPressed(K::Up)));
        if(a.page==Arena::ArenaPage)do{
            float step=std::min(dt,1.f/120);a.update(step,input);dt-=step;
            input.jump=input.burst=input.potion=input.dodge=false;
        }while(dt>0);
        window.clear(ink);a.draw();window.display();
    }
}


