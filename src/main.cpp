#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>
#include <random>

struct UnitDef { const char* name; const char* rarity; Color color; float damage, range, cooldown; int cost; };
static const UnitDef units[] = {
 {"Yuji","COMMON",{220,105,95,255},18,145,0.75f,80},
 {"Ichigo","RARE",{245,145,55,255},34,175,0.85f,130},
 {"Denji","EPIC",{220,65,65,255},58,155,0.65f,180},
 {"Tanjiro","EPIC",{70,165,220,255},48,205,1.0f,180},
 {"Gojo","LEGENDARY",{115,125,245,255},105,245,1.15f,260},
 {"Urahara","MYTHIC",{185,105,220,255},145,285,1.25f,340}
};
struct Enemy { Vector2 p; float hp,maxHp,speed; int reward; bool boss; int waypoint=1; };
struct Tower { Vector2 p; int unit,level; float timer; };
enum Screen { MENU, PLAY, SUMMON, COLLECTION };
static std::vector<Enemy> enemies;
static std::vector<Tower> towers;
static std::vector<int> collection;
static std::mt19937 rng{std::random_device{}()};
static int gold=500,wave=0,kills=0,selected=0;
static float spawnTimer=0, waveDelay=0, gameTime=0;
static Screen screen=MENU;
static bool waveActive=false;
static const int W=1280,H=720;
static const Vector2 base={1080,350};
static const Vector2 route[]={{-15,350},{180,350},{180,190},{420,190},{420,500},{680,500},{680,350},{1080,350}};
static float dist(Vector2 a,Vector2 b){return Vector2Distance(a,b);}
static void Save(){
 std::ofstream f("save.dat"); if(!f)return;
 f<<gold<<" "<<wave<<" "<<kills<<"\n";
 for(int n:collection)f<<n<<" "; f<<"\n";
}
static void Load(){
 std::ifstream f("save.dat"); if(!f)return;
 f>>gold>>wave>>kills; int n; while(f>>n)if(n>=0&&n<6)collection.push_back(n);
 if(collection.empty())collection.push_back(0);
}
static int Roll(){
 std::uniform_int_distribution<int>d(1,1000); int r=d(rng);
 if(r<=5)return 5; if(r<=45)return 4; if(r<=200)return 3;
 if(r<=420)return 2; if(r<=700)return 1; return 0;
}
static void Text(const char*s,int x,int y,int size,Color c){DrawText(s,x,y,size,c);}
static void Button(Rectangle r,const char*label,bool hot=false){
 DrawRectangleRounded(r,0.18f,8,hot?Color{90,65,145,255}:Color{38,43,65,255});
 DrawRectangleRoundedLines(r,0.18f,8,Color{125,135,180,255});
 int tw=MeasureText(label,22); Text(label,(int)(r.x+r.width/2-tw/2),(int)(r.y+r.height/2-11),22,RAYWHITE);
}
static bool Click(Rectangle r){return IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&CheckCollisionPointRec(GetMousePosition(),r);}
static void DrawTree(int x,int y,float scale){
 DrawEllipse(x,y+17*scale,17*scale,7*scale,Color{8,12,16,75});
 DrawRectangle((int)(x-3*scale),(int)(y-1*scale),(int)(6*scale),(int)(18*scale),Color{88,61,45,255});
 DrawCircle(x,y-8*scale,(int)(15*scale),Color{25,75,65,255});
 DrawCircle(x-8*scale,y-13*scale,(int)(9*scale),Color{35,102,76,255});
 DrawCircle(x+8*scale,y-12*scale,(int)(10*scale),Color{44,116,79,255});
 DrawCircle(x-4*scale,y-18*scale,(int)(5*scale),Color{83,145,91,255});
}
static void Background(){
 ClearBackground(Color{22,36,43,255});
 for(int y=0;y<H;y+=48)for(int x=0;x<W;x+=48){
  Color tile=((x/48+y/48)%2)?Color{34,59,54,255}:Color{39,66,57,255};
  DrawRectangle(x,y,47,47,tile);
  for(int k=0;k<3;k++){
   int sx=x+5+((x*13+y*7+k*17)%38),sy=y+5+((x*3+y*11+k*19)%38);
   DrawCircle(sx,sy,1,Color{67,94,68,130});
  }
 }
 // decorative shrubs and trees frame the battlefield
 DrawTree(80,90,1.0f);DrawTree(290,90,0.8f);DrawTree(550,85,0.9f);
 DrawTree(840,95,0.85f);DrawTree(1190,110,1.0f);
 DrawTree(90,610,0.9f);DrawTree(310,620,0.75f);DrawTree(560,625,0.9f);
 DrawTree(850,615,0.8f);DrawTree(1190,610,1.0f);
 // winding road with soft shadow, stone edges and center dashes
 Vector2 pts[]={{0,350},{180,350},{180,190},{420,190},{420,500},{680,500},{680,350},{1080,350}};
 for(int i=0;i<7;i++){
  DrawLineEx(pts[i],pts[i+1],76,Color{17,25,28,100});
  DrawLineEx(pts[i],pts[i+1],68,Color{75,67,62,255});
  DrawLineEx(pts[i],pts[i+1],60,Color{111,91,73,255});
  DrawLineEx(pts[i],pts[i+1],2,Color{157,133,103,180});
 }
 for(int i=0;i<7;i++){
  float len=Vector2Distance(pts[i],pts[i+1]);int marks=(int)(len/36);
  for(int j=1;j<marks;j++){
   Vector2 p=Vector2Lerp(pts[i],pts[i+1],(float)j/marks);
   DrawCircleV(p,2,Color{190,163,126,150});
  }
 }
 DrawCircleV(base,58,Color{35,43,66,255});DrawCircleLines((int)base.x,(int)base.y,58,Color{183,197,231,255});
 DrawCircleV(base,45,Color{71,93,145,255});DrawCircleV(base,34,Color{119,157,225,255});
 DrawCircleLines((int)base.x,(int)base.y,26,Color{220,231,255,255});
 DrawCircleV(base,17,Color{211,226,255,255});
 DrawText("BASE",1051,344,18,WHITE);
}
static void DrawEnemy(const Enemy&e){
 float bob=std::sin(gameTime*7.0f+e.p.x*0.03f)*2.5f;
 Vector2 p={e.p.x,e.p.y+bob};
 float s=e.boss?1.55f:1.0f;
 DrawEllipse((int)p.x,(int)(p.y+13*s),23*s,8*s,Color{8,12,18,95});
 if(e.boss){
  DrawCircleV({p.x,p.y-2},25,Color{62,25,48,255});
  DrawCircleV({p.x,p.y-5},19,Color{155,48,72,255});
  DrawTriangle({p.x-17,p.y-19},{p.x-27,p.y-39},{p.x-7,p.y-24},Color{205,115,75,255});
  DrawTriangle({p.x+17,p.y-19},{p.x+27,p.y-39},{p.x+7,p.y-24},Color{205,115,75,255});
  DrawRectangleRounded({p.x-13,p.y-11,26,17},0.25f,5,Color{72,30,46,255});
  DrawCircleV({p.x-7,p.y-3},4,Color{255,220,120,255});DrawCircleV({p.x+7,p.y-3},4,Color{255,220,120,255});
  DrawLineEx({p.x-10,p.y+9},{p.x+10,p.y+9},3,Color{35,15,28,255});
 }else{
  DrawCircleV({p.x,p.y+2},15,Color{65,35,48,255});
  DrawCircleV({p.x,p.y-2},12,Color{174,72,82,255});
  DrawTriangle({p.x-9,p.y-9},{p.x-13,p.y-22},{p.x-2,p.y-12},Color{190,115,85,255});
  DrawTriangle({p.x+9,p.y-9},{p.x+13,p.y-22},{p.x+2,p.y-12},Color{190,115,85,255});
  DrawCircleV({p.x-4,p.y-3},2.4f,Color{255,225,145,255});DrawCircleV({p.x+4,p.y-3},2.4f,Color{255,225,145,255});
  DrawLineEx({p.x-5,p.y+7},{p.x+5,p.y+7},2,Color{55,20,30,255});
 }
 float bw=e.boss?58:38, by=p.y-(e.boss?51:31);
 DrawRectangleRounded({p.x-bw/2-2,by-2,bw+4,8},0.5f,5,Color{12,14,22,220});
 DrawRectangleRounded({p.x-bw/2,by,bw,4},0.5f,5,Color{65,35,42,255});
 DrawRectangleRounded({p.x-bw/2,by,bw*std::clamp(e.hp/e.maxHp,0.0f,1.0f),4},0.5f,5,e.boss?Color{255,95,115,255}:Color{105,230,135,255});
}
static void DrawAnimeCharacter(Vector2 at,int id,int level){
 const UnitDef&u=units[id];
 float bob=std::sin(gameTime*3.4f+at.x*0.04f)*2.0f;
 Vector2 p={at.x,at.y+bob};
 Color skin={246,205,177,255}, dark={30,27,42,255};
 Color hair=dark, coat=u.color, trim={245,220,165,255};
 if(id==0){hair={65,42,38,255};coat={205,65,67,255};}
 if(id==1){hair={238,132,48,255};coat={48,49,65,255};}
 if(id==2){hair={242,215,190,255};coat={190,48,52,255};}
 if(id==3){hair={48,45,43,255};coat={40,105,166,255};}
 if(id==4){hair={38,42,72,255};coat={48,55,104,255};skin={250,218,195,255};}
 if(id==5){hair={220,190,135,255};coat={48,112,92,255};}
 DrawEllipse((int)p.x,(int)(p.y+17),22,8,Color{8,12,18,105});
 float aura=25.0f+(level-1)*2.0f;
 DrawCircleLines((int)p.x,(int)p.y,(int)aura,Fade(u.color,0.48f));
 DrawCircleLines((int)p.x,(int)p.y,(int)(aura+3),Fade(u.color,0.20f));
 // feet and legs
 DrawLineEx({p.x-6,p.y+9},{p.x-9,p.y+17},5,dark);
 DrawLineEx({p.x+6,p.y+9},{p.x+9,p.y+17},5,dark);
 DrawEllipse((int)(p.x-10),(int)(p.y+18),6,3,Color{28,27,39,255});
 DrawEllipse((int)(p.x+10),(int)(p.y+18),6,3,Color{28,27,39,255});
 // coat silhouette, shoulders and scarf
 DrawTriangle({p.x-14,p.y-7},{p.x+14,p.y-7},{p.x+12,p.y+13},coat);
 DrawTriangle({p.x-14,p.y-7},{p.x+12,p.y+13},{p.x-12,p.y+13},coat);
 DrawLineEx({p.x-12,p.y-6},{p.x-17,p.y+7},6,coat);
 DrawLineEx({p.x+12,p.y-6},{p.x+17,p.y+7},6,coat);
 DrawLineEx({p.x-8,p.y+2},{p.x+8,p.y+2},2,trim);
 DrawLineEx({p.x,p.y-5},{p.x,p.y+11},2,trim);
 // neck and face
 DrawRectangle((int)p.x-4,(int)p.y-13,8,8,skin);
 DrawEllipse((int)p.x,(int)p.y-19,10,12,skin);
 DrawCircleV({p.x-4,p.y-19},1.6f,dark);DrawCircleV({p.x+4,p.y-19},1.6f,dark);
 DrawLineEx({p.x-3,p.y-13},{p.x+3,p.y-13},1.2f,Color{130,65,65,255});
 // hair caps and signature locks
 DrawCircleV({p.x,p.y-26},10,hair);
 DrawTriangle({p.x-10,p.y-25},{p.x-8,p.y-36},{p.x-1,p.y-26},hair);
 DrawTriangle({p.x-3,p.y-27},{p.x+2,p.y-38},{p.x+5,p.y-25},hair);
 DrawTriangle({p.x+3,p.y-27},{p.x+11,p.y-34},{p.x+9,p.y-22},hair);
 if(id==1||id==2){DrawTriangle({p.x+5,p.y-31},{p.x+15,p.y-28},{p.x+8,p.y-19},hair);}
 if(id==4){DrawRectangle((int)p.x-10,(int)p.y-27,20,5,Color{22,25,45,255});}
 if(id==5){DrawLineEx({p.x-11,p.y-18},{p.x-17,p.y-6},3,hair);DrawLineEx({p.x+11,p.y-18},{p.x+17,p.y-6},3,hair);}
 // weapon silhouette varies by character
 if(id==0||id==1||id==3||id==5){
  DrawLineEx({p.x+13,p.y+3},{p.x+24,p.y-17},4,Color{75,53,43,255});
  DrawLineEx({p.x+19,p.y-13},{p.x+31,p.y-34},3,trim);
  DrawLineEx({p.x+21,p.y-12},{p.x+33,p.y-33},1,WHITE);
 }else{
  DrawLineEx({p.x+13,p.y+4},{p.x+25,p.y-16},5,Color{45,38,42,255});
  DrawLineEx({p.x+24,p.y-16},{p.x+32,p.y-30},3,Color{235,85,82,255});
 }
 if(level>1)DrawCircleLines((int)p.x,(int)p.y,29,Fade(GOLD,0.6f));
 DrawCircleV({p.x-15,p.y-5},3,trim);
}
static void DrawTower(const Tower&t){
 DrawAnimeCharacter(t.p,t.unit,t.level);
 DrawCircleLines((int)t.p.x,(int)t.p.y,31,Fade(units[t.unit].color,0.8f));
 DrawRectangleRounded({t.p.x-12,t.p.y+24,24,16},0.3f,4,Color{15,19,30,230});
 DrawText(TextFormat("Lv.%d",t.level),(int)t.p.x-11,(int)t.p.y+27,10,GOLD);
}
static void StartWave(){
 if(waveActive||!enemies.empty())return;
 wave++; waveActive=true; spawnTimer=0; waveDelay=0;
}
static void Update(float dt){
 gameTime+=dt;
 if(screen!=PLAY)return;
 if(IsKeyPressed(KEY_SPACE))StartWave();
 if(IsKeyPressed(KEY_ONE))selected=0;if(IsKeyPressed(KEY_TWO))selected=1;
 if(IsKeyPressed(KEY_THREE))selected=2;if(IsKeyPressed(KEY_FOUR))selected=3;
 if(IsKeyPressed(KEY_FIVE))selected=4;if(IsKeyPressed(KEY_SIX))selected=5;
 if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
  Vector2 m=GetMousePosition();
  for(auto&t:towers)if(dist(t.p,m)<25){t.level=std::min(5,t.level+1);break;}
  if(m.x<1000&&m.x>30&&m.y>30&&m.y<670){
   bool lane=false; Vector2 p[]={{0,350},{180,350},{180,190},{420,190},{420,500},{680,500},{680,350},{1080,350}};
   for(int i=0;i<7;i++)if(CheckCollisionPointLine(m,p[i],p[i+1],35))lane=true;
   bool occupied=false;for(auto&t:towers)if(dist(t.p,m)<48)occupied=true;
   if(!lane&&!occupied&&!collection.empty()){
    int id=collection[std::clamp(selected,0,(int)collection.size()-1)];
    if(gold>=units[id].cost){gold-=units[id].cost;towers.push_back({m,id,1,0});}
   }
  }
 }
 if(waveActive){
  spawnTimer-=dt;
  int total=std::min(8+wave*2,36);
  int spawned=0; // count alive + already spawned this wave
  static int made=0;
  if(spawnTimer<=0 && made<total){
   bool boss=(wave%5==0&&made==total-1);
   float hp=(boss?650:65)+wave*(boss?85:12);
   enemies.push_back({{-15,350},hp,hp,boss?38.0f:48.0f, boss?180:18,boss});
   made++;spawnTimer= boss?2.0f:0.72f;
  }
  if(made>=total&&enemies.empty()){waveActive=false;made=0;gold+=80+wave*12;Save();}
 }
 for(auto&e:enemies){
  Vector2 target=route[std::clamp(e.waypoint,1,7)];
  Vector2 d=Vector2Subtract(target,e.p);float len=Vector2Length(d);
  if(len<=e.speed*dt+1.5f){
   e.p=target;
   if(e.waypoint<7)e.waypoint++;
   else e.hp=0; // enemy reached the base
  }else if(len>0.01f)e.p=Vector2Add(e.p,Vector2Scale(d,(e.speed*dt)/len));
 }
 enemies.erase(std::remove_if(enemies.begin(),enemies.end(),[](Enemy&e){
  if(e.hp<=0){if(e.p.x>1030){return true;}gold+=e.reward;kills++;return true;}return false;
 }),enemies.end());
 for(auto&t:towers){
  t.timer-=dt;if(t.timer>0)continue;
  const auto&u=units[t.unit];float range=u.range+(t.level-1)*18;
  Enemy*target=nullptr;float best=range;
  for(auto&e:enemies){float d=dist(t.p,e.p);if(d<best){best=d;target=&e;}}
  if(target){target->hp-=u.damage*(1+(t.level-1)*0.45f);t.timer=u.cooldown*std::pow(0.92f,t.level-1);
   DrawCircleV(target->p,3,YELLOW);
  }
 }
}
static void DrawGame(){
 Background();
 for(auto&e:enemies)DrawEnemy(e);
 for(auto&t:towers)DrawTower(t);
 DrawRectangle(0,0,W,58,Color{10,13,24,235});
 Text(TextFormat("GOLD  %d",gold),22,18,24,GOLD);
 Text(TextFormat("WAVE  %d",wave),220,18,24,WHITE);
 Text(TextFormat("KILLS  %d",kills),390,18,24,WHITE);
 Text("SPACE: start wave  |  1-6: choose unit  |  click empty ground: place  |  click unit: upgrade",22,675,17,Color{220,225,235,255});
 DrawRectangle(1010,70,250,205,Color{12,16,30,225});
 Text("UNIT SELECT",1030,88,20,WHITE);
 for(int i=0;i<6;i++){DrawCircle(1045,127+i*24,8,units[i].color);Text(TextFormat("%d  %s  (%d)",i+1,units[i].name,units[i].cost),1062,117+i*24,17,i==selected?GOLD:LIGHTGRAY);}
 DrawRectangle(1010,300,250,58,Color{12,16,30,225});
 Text(waveActive?"WAVE IN PROGRESS":"PRESS SPACE FOR WAVE",1024,320,17,WHITE);
}
static void DrawMenu(){
 ClearBackground(Color{13,16,30,255});
 Text("ANIME",460,105,32,Color{125,155,255,255});Text("TOWER DEFENSE",460,145,48,WHITE);
 Text("2D TOP-DOWN BATTLE",490,205,22,Color{190,195,220,255});
 Button({490,300,300,58},"PLAY",true);Button({490,375,300,58},"SUMMON");Button({490,450,300,58},"COLLECTION");Button({490,525,300,58},"EXIT");
 Text("Prototype build 0.1  |  WASD not needed: tactical placement",385,650,18,GRAY);
}
static void DrawSummon(){
 ClearBackground(Color{17,19,37,255});Text("SUMMON PORTAL",440,90,42,WHITE);
 Text("One summon costs 100 gold. Rarities: Common -> Mythic",350,160,22,LIGHTGRAY);
 for(int i=0;i<6;i++){
  int cx=390+(i%3)*250,cy=270+(i/3)*110;
  DrawRectangleRounded({(float)(cx-80),(float)(cy-55),160,105},0.16f,8,Color{35,42,66,235});
  DrawAnimeCharacter({(float)cx,(float)(cy-8)},i,1);
  Text(units[i].name,cx-45,cy+35,17,WHITE);
  Text(units[i].rarity,cx-42,cy+55,14,units[i].color);
 }
 Button({480,530,320,65},"SUMMON  (100 GOLD)",true);Button({20,20,150,48},"BACK");
}
static void DrawCollection(){
 ClearBackground(Color{17,19,37,255});Text("YOUR COLLECTION",420,55,38,WHITE);
 for(int i=0;i<(int)collection.size();i++){int id=collection[i];int x=170+(i%4)*245,y=150+(i/4)*180;
  DrawRectangleRounded({(float)x,(float)y,205,135},0.12f,8,Color{37,43,65,255});
  DrawAnimeCharacter({(float)(x+43),(float)(y+63)},id,1);Text(units[id].name,x+78,y+24,22,WHITE);
  Text(units[id].rarity,x+78,y+55,16,GOLD);Text(TextFormat("DMG %.0f  RANGE %.0f",units[id].damage,units[id].range),x+18,y+100,16,LIGHTGRAY);
 }
 Button({20,20,150,48},"BACK");Text(TextFormat("Owned units: %d", (int)collection.size()),1020,30,20,GOLD);
}
int main(){
 SetConfigFlags(FLAG_VSYNC_HINT|FLAG_WINDOW_RESIZABLE);InitWindow(W,H,"Anime Tower Defense 2D");
 SetTargetFPS(60);Load();
 while(!WindowShouldClose()){
  float dt=std::min(GetFrameTime(),0.04f);
  if(screen==MENU){
   if(Click({490,300,300,58}))screen=PLAY;
   if(Click({490,375,300,58}))screen=SUMMON;
   if(Click({490,450,300,58}))screen=COLLECTION;
   if(Click({490,525,300,58}))CloseWindow();
  }else if(screen==SUMMON){
   if(Click({20,20,150,48}))screen=MENU;
   if(Click({480,530,320,65})&&gold>=100){gold-=100;collection.push_back(Roll());Save();}
  }else if(screen==COLLECTION){if(Click({20,20,150,48}))screen=MENU;}
  else if(screen==PLAY){if(IsKeyPressed(KEY_ESCAPE)){screen=MENU;Save();}Update(dt);}
  BeginDrawing();
  if(screen==MENU)DrawMenu();else if(screen==PLAY)DrawGame();else if(screen==SUMMON)DrawSummon();else DrawCollection();
  EndDrawing();
 }
 Save();CloseWindow();return 0;
}