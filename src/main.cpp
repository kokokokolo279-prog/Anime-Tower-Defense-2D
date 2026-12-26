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
struct Enemy { Vector2 p; float hp,maxHp,speed; int reward; bool boss; };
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
static void Background(){
 ClearBackground(Color{17,22,37,255});
 for(int y=0;y<H;y+=48)for(int x=0;x<W;x+=48){
  DrawRectangle(x,y,46,46,((x/48+y/48)%2)?Color{32,48,53,255}:Color{35,53,56,255});
 }
 // winding lane
 Vector2 pts[]={{0,350},{180,350},{180,190},{420,190},{420,500},{680,500},{680,350},{1080,350}};
 for(int i=0;i<7;i++){DrawLineEx(pts[i],pts[i+1],62,Color{93,78,67,255});DrawLineEx(pts[i],pts[i+1],3,Color{145,119,90,255});}
 DrawCircleV(base,49,Color{72,80,110,255}); DrawCircleV(base,39,Color{105,145,220,255});
 DrawCircleV(base,25,Color{205,220,255,255}); Text("BASE",1052,343,18,WHITE);
}
static void DrawEnemy(const Enemy&e){
 DrawCircleV(e.p,e.boss?24:14,e.boss?Color{145,45,65,255}:Color{175,70,78,255});
 DrawCircleV({e.p.x-5,e.p.y-3},3,WHITE);DrawCircleV({e.p.x+5,e.p.y-3},3,WHITE);
 DrawRectangle((int)e.p.x-20,(int)e.p.y-(e.boss?38:27),40,5,DARKGRAY);
 DrawRectangle((int)e.p.x-20,(int)e.p.y-(e.boss?38:27),(int)(40*e.hp/e.maxHp),5,GREEN);
}
static void DrawTower(const Tower&t){
 const auto&u=units[t.unit]; DrawCircleV(t.p,22,Color{20,23,35,255});
 DrawCircleV(t.p,17,u.color); DrawCircleV({t.p.x-5,t.p.y-5},4,WHITE);
 DrawCircleLines((int)t.p.x,(int)t.p.y,23,Color{240,225,180,255});
 DrawText(TextFormat("%d",t.level),(int)t.p.x-5,(int)t.p.y+24,14,GOLD);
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
  Vector2 d=Vector2Subtract(base,e.p);float len=Vector2Length(d);
  if(len>0.01f)e.p=Vector2Add(e.p,Vector2Scale(d,(e.speed*dt)/len));
  if(dist(e.p,base)<48)e.hp=0; // reaching base is a leak, not a player death in this prototype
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
 for(int i=0;i<6;i++){DrawCircle(390+(i%3)*250,270+(i/3)*110,27,units[i].color);Text(units[i].rarity,350+(i%3)*250,310+(i/3)*110,18,WHITE);}
 Button({480,530,320,65},"SUMMON  (100 GOLD)",true);Button({20,20,150,48},"BACK");
}
static void DrawCollection(){
 ClearBackground(Color{17,19,37,255});Text("YOUR COLLECTION",420,55,38,WHITE);
 for(int i=0;i<(int)collection.size();i++){int id=collection[i];int x=170+(i%4)*245,y=150+(i/4)*180;
  DrawRectangleRounded({(float)x,(float)y,205,135},0.12f,8,Color{37,43,65,255});
  DrawCircle(x+40,y+48,25,units[id].color);Text(units[id].name,x+78,y+24,22,WHITE);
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