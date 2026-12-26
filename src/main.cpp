#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>
#include <random>

struct UnitDef { const char* name; const char* rarity; Color color; float damage,range,cooldown; int cost; Color hair,skin,outfit,accent; };
static const UnitDef units[] = {
 {"Yuji","COMMON",{220,105,95,255},18,145,.75f,80,{83,48,42,255},{244,195,163,255},{190,48,59,255},{245,208,142,255}},
 {"Ichigo","RARE",{245,145,55,255},34,175,.85f,130,{238,126,43,255},{247,205,177,255},{48,47,63,255},{225,225,236,255}},
 {"Denji","EPIC",{220,65,65,255},58,155,.65f,180,{235,218,190,255},{247,207,178,255},{171,42,52,255},{235,75,65,255}},
 {"Tanjiro","EPIC",{70,165,220,255},48,205,1.0f,180,{42,39,38,255},{244,202,172,255},{38,91,139,255},{42,157,157,255}},
 {"Gojo","LEGENDARY",{115,125,245,255},105,245,1.15f,260,{232,232,245,255},{248,218,198,255},{40,48,91,255},{130,157,255,255}},
 {"Urahara","MYTHIC",{185,105,220,255},145,285,1.25f,340,{218,185,133,255},{239,194,158,255},{48,112,89,255},{221,196,129,255}}
};
struct Enemy { Vector2 p; float hp,maxHp,speed; int reward; bool boss; int waypoint=1; int id=0; };
struct Tower { Vector2 p; int unit,level; float timer; };
struct Shot { Vector2 p,target; float damage,speed; Color color; int targetId=0; };
enum Screen { MENU, PLAY, SUMMON, BACKPACK };
static std::vector<Enemy> enemies;
static std::vector<Tower> towers;
static std::vector<Shot> shots;
static std::vector<int> collection;
static std::mt19937 rng{std::random_device{}()};
static int gold=500,wave=0,kills=0,selected=0,selectedTower=-1,lastSummon=-1,baseHp=20;
static int waveMade=0,waveTotal=0,pity=0,nextEnemyId=1;
static constexpr size_t MAX_TOWERS=100;
static float spawnTimer=0,gameTime=0,revealTimer=0,autosaveTimer=0;
static Screen screen=MENU;
static bool waveActive=false;
static const int W=1280,H=720;
static const Vector2 base={1080,350};
static const Vector2 route[]={{-15,350},{180,350},{180,190},{420,190},{420,500},{680,500},{680,350},{1080,350}};
static float dist(Vector2 a,Vector2 b){return Vector2Distance(a,b);}
static int OwnedCount(int id){return (int)std::count(collection.begin(),collection.end(),id);}
static int DeployedCount(int id){return (int)std::count_if(towers.begin(),towers.end(),[&](const Tower&t){return t.unit==id;});}
static int AvailableCount(int id){return std::max(0,OwnedCount(id)-DeployedCount(id));}
static bool Owns(int id){return OwnedCount(id)>0;}
static void Save(){
 std::ofstream f("save.dat");if(!f)return;
 f<<"ATD2 5\n"<<gold<<" "<<wave<<" "<<kills<<" "<<baseHp<<" "<<pity<<"\n";
 f<<collection.size()<<"\n";
 for(int n:collection)f<<n<<" ";f<<"\n";
 f<<towers.size()<<"\n";
 for(const Tower&t:towers)f<<t.p.x<<" "<<t.p.y<<" "<<t.unit<<" "<<t.level<<"\n";
 f<<waveActive<<" "<<waveMade<<" "<<waveTotal<<" "<<spawnTimer<<"\n";
 f<<enemies.size()<<"\n";
 for(const Enemy&e:enemies)f<<e.p.x<<" "<<e.p.y<<" "<<e.hp<<" "<<e.maxHp<<" "<<e.speed<<" "<<e.reward<<" "<<e.boss<<" "<<e.waypoint<<" "<<e.id<<"\n";
}
static void Load(){
 std::ifstream f("save.dat");if(!f){collection={0};return;}
 std::string magic;int version=0;f>>magic>>version;
 if(magic=="ATD2"&&version>=4){
  f>>gold>>wave>>kills>>baseHp>>pity;
  size_t count=0;f>>count;count=std::min<size_t>(count,500);
  for(size_t i=0;i<count;i++){int n;f>>n;if(n>=0&&n<6)collection.push_back(n);}
  size_t towerCount=0;f>>towerCount;towerCount=std::min<size_t>(towerCount,100);
  for(size_t i=0;i<towerCount;i++){float x,y;int id,level;f>>x>>y>>id>>level;
   if(f&&std::isfinite(x)&&std::isfinite(y)&&id>=0&&id<6&&level>=1&&level<=5&&x>30&&x<990&&y>60&&y<650)towers.push_back({{x,y},id,level,0});
  }
  if(version>=5&&f){
   int active=0;f>>active>>waveMade>>waveTotal>>spawnTimer;
   size_t enemyCount=0;f>>enemyCount;enemyCount=std::min<size_t>(enemyCount,500);
   for(size_t i=0;i<enemyCount&&f;i++){
    Enemy e{};int boss=0;
    f>>e.p.x>>e.p.y>>e.hp>>e.maxHp>>e.speed>>e.reward>>boss>>e.waypoint>>e.id;
    if(f&&std::isfinite(e.p.x)&&std::isfinite(e.p.y)&&std::isfinite(e.hp)&&std::isfinite(e.maxHp)&&std::isfinite(e.speed)&&e.hp>0&&e.maxHp>0&&e.hp<=e.maxHp&&e.speed>0&&e.speed<500&&e.p.x>=-100&&e.p.x<=1200&&e.p.y>=0&&e.p.y<=720&&e.waypoint>=1&&e.waypoint<=7&&e.id>0){e.boss=(boss!=0);enemies.push_back(e);nextEnemyId=std::max(nextEnemyId,e.id+1);}
   }
   waveMade=std::clamp(waveMade,0,500);waveTotal=std::clamp(waveTotal,0,500);spawnTimer=std::clamp(spawnTimer,0.f,10.f);
   waveActive=(active!=0)&&waveMade<=waveTotal&&(waveTotal>0);
   if(waveActive&&waveMade>=waveTotal&&enemies.empty())waveActive=false;
  }
 }else if(magic=="ATD2"){
  f>>gold>>wave>>kills>>baseHp;int n;while(f>>n)if(n>=0&&n<6&&collection.size()<500)collection.push_back(n);
 }else{
  f.clear();f.seekg(0);f>>gold>>wave>>kills;int n;while(f>>n)if(n>=0&&n<6&&collection.size()<500)collection.push_back(n);
 }
 gold=std::max(0,gold);wave=std::max(0,wave);kills=std::max(0,kills);
 baseHp=std::clamp(baseHp,0,20);pity=std::clamp(pity,0,9);
 if(collection.empty())collection.push_back(0);
}
static int Roll(){
 std::uniform_int_distribution<int>d(1,1000);int r=d(rng);
 if(pity>=9){pity=0;return r<=120?5:(r<=360?4:3);}
 if(r<=5)return 5;if(r<=45)return 4;if(r<=200)return 3;if(r<=420)return 2;if(r<=700)return 1;return 0;
}
static void Text(const char*s,int x,int y,int size,Color c){DrawText(s,x,y,size,c);}
static void Panel(Rectangle r,Color c){DrawRectangleRounded(r,.12f,8,c);DrawRectangleRoundedLines(r,.12f,8,Color{103,119,164,255});}
static void Button(Rectangle r,const char*label,bool hot=false,bool disabled=false){
 Color c=disabled?Color{42,43,55,255}:(hot?Color{91,64,151,255}:Color{38,45,68,255});
 DrawRectangleRounded(r,.16f,8,c);DrawRectangleRoundedLines(r,.16f,8,Color{133,147,193,255});
 int size=20,tw=MeasureText(label,size);Text(label,(int)(r.x+r.width/2-tw/2),(int)(r.y+r.height/2-size/2),size,disabled?GRAY:RAYWHITE);
}
static bool Click(Rectangle r){return IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&CheckCollisionPointRec(GetMousePosition(),r);}
static void DrawTree(int x,int y,float s){
 DrawEllipse(x,y+15*s,18*s,7*s,Color{8,12,16,85});DrawRectangle((int)(x-3*s),(int)(y-1*s),(int)(6*s),(int)(17*s),Color{88,61,45,255});
 DrawCircle(x,y-8*s,(int)(15*s),Color{25,75,65,255});DrawCircle(x-8*s,y-13*s,(int)(9*s),Color{35,102,76,255});
 DrawCircle(x+8*s,y-12*s,(int)(10*s),Color{44,116,79,255});DrawCircle(x-4*s,y-18*s,(int)(5*s),Color{83,145,91,255});
}
static void Background(){
 ClearBackground(Color{22,36,43,255});
 for(int y=0;y<H;y+=48)for(int x=0;x<W;x+=48){
  DrawRectangle(x,y,47,47,((x/48+y/48)%2)?Color{34,59,54,255}:Color{39,66,57,255});
  for(int k=0;k<3;k++)DrawCircle(x+5+((x*13+y*7+k*17)%38),y+5+((x*3+y*11+k*19)%38),1,Color{67,94,68,130});
 }
 DrawTree(80,90,1);DrawTree(290,90,.8f);DrawTree(550,85,.9f);DrawTree(840,95,.85f);DrawTree(1190,110,1);
 DrawTree(90,610,.9f);DrawTree(310,620,.75f);DrawTree(560,625,.9f);DrawTree(850,615,.8f);DrawTree(1190,610,1);
 for(int i=0;i<7;i++){DrawLineEx(route[i],route[i+1],76,Color{17,25,28,110});DrawLineEx(route[i],route[i+1],68,Color{75,67,62,255});DrawLineEx(route[i],route[i+1],60,Color{111,91,73,255});DrawLineEx(route[i],route[i+1],2,Color{157,133,103,180});}
 DrawCircleV(base,58,Color{35,43,66,255});DrawCircleLines((int)base.x,(int)base.y,58,Color{183,197,231,255});
 DrawCircleV(base,45,Color{71,93,145,255});DrawCircleV(base,34,Color{119,157,225,255});DrawCircleLines((int)base.x,(int)base.y,26,Color{220,231,255,255});
 DrawCircleV(base,17,Color{211,226,255,255});Text("BASE",1051,344,18,WHITE);
}
static void DrawAnimeCharacter(Vector2 at,int id,int level,bool attacking=false){
 const UnitDef&u=units[id];float t=gameTime*3.2f+at.x*.02f;
 float bob=std::sin(t)*2.f;Vector2 p={at.x,at.y+bob};
 Color ink={25,23,34,255},shade={8,12,18,120};
 auto L=[&](Vector2 a,Vector2 b,float w,Color c){DrawLineEx(a,b,w,c);};
 DrawEllipse((int)p.x,(int)(p.y+23),24,8,shade);
 DrawCircleLines((int)p.x,(int)p.y,(int)(27+std::sin(gameTime*2)*2),Fade(u.color,.42f));
 // Boots, legs and layered uniform
 L({p.x-7,p.y+8},{p.x-10,p.y+20},7,ink);L({p.x+7,p.y+8},{p.x+10,p.y+20},7,ink);
 DrawEllipse((int)(p.x-11),(int)(p.y+21),8,4,Color{18,19,29,255});
 DrawEllipse((int)(p.x+11),(int)(p.y+21),8,4,Color{18,19,29,255});
 DrawTriangle({p.x-15,p.y-11},{p.x+15,p.y-11},{p.x+19,p.y+15},u.outfit);
 DrawTriangle({p.x-15,p.y-11},{p.x+19,p.y+15},{p.x-19,p.y+15},u.outfit);
 L({p.x-13,p.y-7},{p.x-19,p.y+9},8,u.outfit);L({p.x+13,p.y-7},{p.x+19,p.y+9},8,u.outfit);
 // Six unmistakably different costume designs
 if(id==0){DrawTriangle({p.x-12,p.y-12},{p.x,p.y-2},{p.x+12,p.y-12},Color{224,72,76,255});DrawRectangle((int)p.x-8,(int)p.y-5,16,8,Color{38,35,48,255});L({p.x-15,p.y-1},{p.x-20,p.y+9},3,Color{235,85,87,255});}
 if(id==1){DrawTriangle({p.x-17,p.y-10},{p.x+17,p.y-10},{p.x+21,p.y+18},Color{27,26,38,255});L({p.x-10,p.y+2},{p.x+12,p.y+2},3,Color{230,226,218,255});}
 if(id==2){DrawRectangle((int)p.x-8,(int)p.y-10,16,20,Color{228,219,196,255});DrawTriangle({p.x-3,p.y-8},{p.x+4,p.y-8},{p.x+1,p.y+8},Color{180,38,48,255});}
 if(id==3){for(int y=0;y<3;y++)for(int x=0;x<3;x++)DrawRectangle((int)(p.x-14+x*9),(int)(p.y-9+y*8),8,7,((x+y)%2)?Color{31,105,87,255}:Color{22,35,43,255});DrawTriangle({p.x-4,p.y-10},{p.x+4,p.y-10},{p.x,p.y+5},Color{194,54,51,255});}
 if(id==4){DrawTriangle({p.x-12,p.y-11},{p.x,p.y-1},{p.x+12,p.y-11},Color{32,38,76,255});DrawRectangle((int)p.x-10,(int)p.y-27,20,6,Color{22,25,48,255});for(int i=0;i<3;i++){float q=gameTime*1.3f+i*2.094f;DrawCircleV({p.x+std::cos(q)*25,p.y-5+std::sin(q)*20},2,Color{145,190,255,220});}}
 if(id==5){for(int i=0;i<4;i++)L({p.x-13,p.y-7+i*6},{p.x+13,p.y-7+i*6},1.5f,Color{178,204,153,255});DrawRectangle((int)p.x-13,(int)p.y-39,26,4,Color{224,199,151,255});DrawEllipse((int)p.x,(int)p.y-39,15,5,Color{193,165,116,255});}
 // Face, ears, expressive eyes
 DrawRectangle((int)p.x-4,(int)p.y-19,8,9,u.skin);
 DrawCircleV({p.x-10,p.y-24},3,u.skin);DrawCircleV({p.x+10,p.y-24},3,u.skin);
 DrawEllipse((int)p.x,(int)p.y-25,10,12,u.skin);
 L({p.x-6,p.y-27},{p.x-2,p.y-28},1.5f,ink);L({p.x+2,p.y-28},{p.x+6,p.y-27},1.5f,ink);
 DrawCircleV({p.x-4,p.y-24},1.8f,ink);DrawCircleV({p.x+4,p.y-24},1.8f,ink);
 DrawCircleV({p.x-3.5f,p.y-24.5f},.6f,WHITE);DrawCircleV({p.x+4.5f,p.y-24.5f},.6f,WHITE);
 L({p.x-2,p.y-17},{p.x+2,p.y-17},1,Color{151,77,76,255});
 // Hair silhouettes vary by hero, not just by tint
 DrawEllipse((int)p.x,(int)p.y-32,12,10,u.hair);
 if(id==0){for(int i=0;i<7;i++){float x=p.x-11+i*3.6f;DrawTriangle({x-3,p.y-34},{x+1,p.y-49+(i%2)*3},{x+5,p.y-32},u.hair);}}
 if(id==1){for(int i=0;i<6;i++){float x=p.x-12+i*4.8f;DrawTriangle({x-3,p.y-34},{x+1,p.y-48+(i%2)*4},{x+5,p.y-31},u.hair);}L({p.x-10,p.y-27},{p.x-16,p.y-12},3,u.hair);L({p.x+10,p.y-27},{p.x+16,p.y-12},3,u.hair);}
 if(id==2){DrawTriangle({p.x-10,p.y-32},{p.x-16,p.y-44},{p.x-4,p.y-30},u.hair);DrawTriangle({p.x-3,p.y-33},{p.x+1,p.y-49},{p.x+5,p.y-29},u.hair);DrawTriangle({p.x+5,p.y-32},{p.x+16,p.y-43},{p.x+9,p.y-25},u.hair);}
 if(id==3){DrawTriangle({p.x-10,p.y-32},{p.x-15,p.y-43},{p.x-4,p.y-29},u.hair);DrawTriangle({p.x-3,p.y-34},{p.x+4,p.y-48},{p.x+6,p.y-29},u.hair);DrawTriangle({p.x+6,p.y-32},{p.x+15,p.y-41},{p.x+9,p.y-24},u.hair);}
 if(id==4){for(int i=0;i<8;i++){float x=p.x-13+i*3.7f;DrawTriangle({x-3,p.y-34},{x+1,p.y-51+(i%3)*2},{x+5,p.y-30},u.hair);}}
 if(id==5){DrawTriangle({p.x-10,p.y-33},{p.x-15,p.y-43},{p.x-4,p.y-29},u.hair);DrawTriangle({p.x-3,p.y-34},{p.x+2,p.y-46},{p.x+6,p.y-29},u.hair);DrawTriangle({p.x+7,p.y-32},{p.x+14,p.y-39},{p.x+10,p.y-24},u.hair);L({p.x-11,p.y-22},{p.x-15,p.y-9},2.5f,u.hair);L({p.x+11,p.y-22},{p.x+15,p.y-9},2.5f,u.hair);}
 // Signature weapon / power for each unit
 if(id==2){L({p.x+14,p.y+5},{p.x+23,p.y-10},6,Color{66,48,48,255});DrawRectangleRounded({p.x+18,p.y-37,10,29},.25f,4,Color{190,51,54,255});DrawRectangle((int)p.x+20,(int)p.y-39,6,5,Color{198,205,209,255});for(int k=0;k<4;k++)DrawTriangle({p.x+18,p.y-33+k*6},{p.x+14,p.y-30+k*6},{p.x+18,p.y-27+k*6},WHITE);}
 else if(id==4){DrawCircleV({p.x+22,p.y-8},8,Fade(Color{93,157,255,255},.35f));DrawCircleV({p.x+22,p.y-8},4,Color{177,215,255,255});DrawCircleLines((int)(p.x+22),(int)(p.y-8),11,Color{124,183,255,255});}
 else if(id==5){L({p.x+14,p.y+8},{p.x+28,p.y-31},5,Color{93,65,43,255});L({p.x+25,p.y-25},{p.x+31,p.y-42},2.5f,Color{222,212,185,255});}
 else{L({p.x+14,p.y+8},{p.x+25,p.y-14},4,Color{87,57,43,255});L({p.x+23,p.y-13},{p.x+34,p.y-39},3,id==1?Color{228,228,237,255}:u.accent);L({p.x+24,p.y-14},{p.x+35,p.y-39},1,WHITE);}
 if(level>1)for(int i=0;i<std::min(level-1,4);i++)DrawCircleV({p.x-13+i*7,p.y+30},1.8f,GOLD);
 if(attacking){DrawCircleLines((int)p.x,(int)p.y,35,Fade(WHITE,.85f));DrawCircleV({p.x+28,p.y-20},4,Fade(u.accent,.8f));}
}
static void DrawEnemy(const Enemy&e){
 float bob=std::sin(gameTime*7+e.p.x*.03f)*2.5f;Vector2 p={e.p.x,e.p.y+bob};float s=e.boss?1.5f:1;
 DrawEllipse((int)p.x,(int)(p.y+13*s),23*s,8*s,Color{8,12,18,95});
 DrawCircleV({p.x,p.y},15*s,Color{67,29,47,255});DrawCircleV({p.x,p.y-3*s},12*s,e.boss?Color{165,42,77,255}:Color{174,72,82,255});
 DrawTriangle({p.x-9*s,p.y-9*s},{p.x-14*s,p.y-24*s},{p.x-2*s,p.y-12*s},Color{205,115,85,255});
 DrawTriangle({p.x+9*s,p.y-9*s},{p.x+14*s,p.y-24*s},{p.x+2*s,p.y-12*s},Color{205,115,85,255});
 DrawCircleV({p.x-4*s,p.y-4*s},2.4f,Color{255,225,145,255});DrawCircleV({p.x+4*s,p.y-4*s},2.4f,Color{255,225,145,255});
 float bw=e.boss?58:38,by=p.y-(e.boss?48:31);DrawRectangleRounded({p.x-bw/2-2,by-2,bw+4,8},.5f,5,Color{12,14,22,220});
 DrawRectangleRounded({p.x-bw/2,by,bw,4},.5f,5,Color{65,35,42,255});
 DrawRectangleRounded({p.x-bw/2,by,bw*std::clamp(e.hp/e.maxHp,0.f,1.f),4},.5f,5,e.boss?Color{255,95,115,255}:Color{105,230,135,255});
}
static void DrawTower(const Tower&t,bool selectedTowerFlag=false){
 DrawAnimeCharacter(t.p,t.unit,t.level);
 if(selectedTowerFlag)DrawCircleLines((int)t.p.x,(int)t.p.y,39,WHITE);
 DrawRectangleRounded({t.p.x-14,t.p.y+27,28,16},.3f,4,Color{15,19,30,235});
 DrawText(TextFormat("Lv.%d",t.level),(int)t.p.x-12,(int)t.p.y+30,11,GOLD);
}
static void StartWave(){
 if(waveActive||!enemies.empty()||baseHp<=0)return;
 wave++;waveActive=true;waveMade=0;waveTotal=std::min(8+wave*2,36);spawnTimer=0;Save();
}
static void Update(float dt){
 gameTime+=dt;if(revealTimer>0)revealTimer-=dt;if(screen!=PLAY)return;
 autosaveTimer+=dt;if(autosaveTimer>=2.f){autosaveTimer=0;Save();}
 if(baseHp<=0){if(IsKeyPressed(KEY_R)||Click({515,385,250,52})){baseHp=20;waveActive=false;waveMade=waveTotal=0;enemies.clear();shots.clear();Save();}return;}
 if(IsKeyPressed(KEY_SPACE))StartWave();
 if(IsKeyPressed(KEY_ONE))selected=0;if(IsKeyPressed(KEY_TWO))selected=1;if(IsKeyPressed(KEY_THREE))selected=2;
 if(IsKeyPressed(KEY_FOUR))selected=3;if(IsKeyPressed(KEY_FIVE))selected=4;if(IsKeyPressed(KEY_SIX))selected=5;
 if(IsKeyPressed(KEY_B))screen=BACKPACK;
 if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
  Vector2 m=GetMousePosition();
  if(Click({1018,570,235,42})){screen=BACKPACK;return;}
  for(int i=0;i<6;i++)if(Click({1020.0f,113.0f+i*24.0f,230,25})&&Owns(i)){selected=i;selectedTower=-1;return;}
  if(selectedTower>=0&&selectedTower<(int)towers.size()){
   if(Click({1018,475,235,32})){Tower&t=towers[selectedTower];int cost=90*t.level;if(t.level<5&&gold>=cost){gold-=cost;t.level++;Save();}return;}
   if(Click({1018,512,235,32})){gold+=units[towers[selectedTower].unit].cost/2;towers.erase(towers.begin()+selectedTower);selectedTower=-1;Save();return;}
  }
  bool hitTower=false;
  for(int i=0;i<(int)towers.size();i++)if(dist(towers[i].p,m)<31){selectedTower=i;hitTower=true;break;}
  if(!hitTower)selectedTower=-1;
  if(!hitTower&&m.x<990&&m.x>30&&m.y>60&&m.y<650){
   bool lane=false;for(int i=0;i<7;i++)if(CheckCollisionPointLine(m,route[i],route[i+1],37))lane=true;
   bool occupied=false;for(auto&t:towers)if(dist(t.p,m)<52)occupied=true;
   if(!lane&&!occupied&&AvailableCount(selected)>0&&towers.size()<MAX_TOWERS&&gold>=units[selected].cost){
    gold-=units[selected].cost;towers.push_back({m,selected,1,0});selectedTower=(int)towers.size()-1;Save();
   }
  }
 }
 if(selectedTower>=0&&selectedTower<(int)towers.size()){
  if(IsKeyPressed(KEY_U)){
   Tower&t=towers[selectedTower];int cost=90*t.level;
   if(t.level<5&&gold>=cost){gold-=cost;t.level++;Save();}
  }
  if(IsKeyPressed(KEY_DELETE)){
   gold+=units[towers[selectedTower].unit].cost/2;towers.erase(towers.begin()+selectedTower);selectedTower=-1;Save();
  }
 }
 if(waveActive){
  spawnTimer-=dt;
  if(spawnTimer<=0&&waveMade<waveTotal){
   bool boss=(wave%5==0&&waveMade==waveTotal-1);
   float hp=(boss?650:65)+wave*(boss?85:12);
   enemies.push_back({route[0],hp,hp,boss?38.f:48.f,boss?180:18,boss,1,nextEnemyId++});
   waveMade++;spawnTimer=boss?2.f:.72f;Save();
  }
 }
 for(auto&e:enemies){
  Vector2 target=route[std::clamp(e.waypoint,1,7)],d=Vector2Subtract(target,e.p);float len=Vector2Length(d);
  if(len<=e.speed*dt+1.5f){e.p=target;if(e.waypoint<7)e.waypoint++;else{e.hp=0;baseHp=std::max(0,baseHp-1);}}
  else if(len>.01f)e.p=Vector2Add(e.p,Vector2Scale(d,e.speed*dt/len));
 }
 enemies.erase(std::remove_if(enemies.begin(),enemies.end(),[](Enemy&e){if(e.hp<=0){if(e.p.x<1030){gold+=e.reward;kills++;}return true;}return false;}),enemies.end());
 for(auto&t:towers){
  t.timer-=dt;if(t.timer>0)continue;const auto&u=units[t.unit];float range=u.range+(t.level-1)*18;
  Enemy*target=nullptr;float best=range;for(auto&e:enemies){float d=dist(t.p,e.p);if(d<best){best=d;target=&e;}}
  if(target){shots.push_back({t.p,target->p,u.damage*(1+(t.level-1)*.45f),430.f,u.color,target->id});t.timer=u.cooldown*std::pow(.92f,t.level-1);}
 }
 for(auto&s:shots){
  auto target=std::find_if(enemies.begin(),enemies.end(),[&](const Enemy&e){return e.id==s.targetId;});
  if(target==enemies.end()){s.speed=0;continue;}
  s.target=target->p;
  Vector2 d=Vector2Subtract(s.target,s.p);float len=Vector2Length(d);
  if(len<12){target->hp-=s.damage;s.speed=0;}
  else s.p=Vector2Add(s.p,Vector2Scale(d,std::min(1.f,s.speed*dt/len)));
 }
 shots.erase(std::remove_if(shots.begin(),shots.end(),[](Shot&s){return s.speed<=0;}),shots.end());
 if(waveActive&&waveMade>=waveTotal&&enemies.empty()&&spawnTimer<=0){waveActive=false;gold+=80+wave*12;Save();}
}
static void DrawGame(){
 Background();for(auto&e:enemies)DrawEnemy(e);for(int i=0;i<(int)towers.size();i++)DrawTower(towers[i],i==selectedTower);
 for(auto&s:shots){DrawLineEx(s.p,s.target,2,Fade(s.color,.25f));DrawCircleV(s.p,4,s.color);}
 DrawRectangle(0,0,W,58,Color{10,13,24,240});
 Text(TextFormat("GOLD  %d",gold),22,17,24,GOLD);Text(TextFormat("WAVE  %d",wave),220,17,24,WHITE);
 Text(TextFormat("KILLS  %d",kills),390,17,24,WHITE);Text(TextFormat("BASE  %d/20",baseHp),555,17,24,Color{120,205,255,255});
 Panel({1010,70,250,205},Color{12,16,30,235});Text("UNIT SELECT",1030,88,20,WHITE);
 for(int i=0;i<6;i++){bool own=Owns(i);int available=AvailableCount(i);DrawCircle(1045,127+i*24,8,own?units[i].color:Color{70,72,84,255});
  Text(TextFormat("%d  %s  x%d",i+1,units[i].name,available),1062,117+i*24,16,!own?GRAY:(i==selected?GOLD:LIGHTGRAY));}
 Panel({1010,290,250,115},Color{12,16,30,235});
 Text(waveActive?"WAVE IN PROGRESS":"PRESS SPACE FOR WAVE",1024,307,16,WHITE);
 Text("CLICK A UNIT TO SELECT IT",1024,334,14,Color{175,190,230,255});
 Button({1018,570,235,42},"OPEN BACKPACK");
 if(selectedTower>=0&&selectedTower<(int)towers.size()){
  Tower&t=towers[selectedTower];Panel({1010,420,250,137},Color{18,22,39,245});
  Text(units[t.unit].name,1025,432,18,WHITE);Text(TextFormat("LEVEL %d / 5",t.level),1025,456,16,GOLD);
  Button({1018,475,235,32},TextFormat("UPGRADE  %d G",90*t.level),true,t.level>=5||gold<90*t.level);
  Button({1018,512,235,32},"SELL  /  HALF REFUND");
 }
 Text("SPACE: WAVE  |  1-6: SELECT  |  CLICK: PLACE / SELECT  |  U: UPGRADE  |  DEL: SELL  |  B: BACKPACK",18,675,14,Color{220,225,235,255});
 if(baseHp<=0){DrawRectangle(0,0,W,H,Fade(BLACK,.72f));Panel({360,245,560,220},Color{20,22,39,250});Text("BASE DESTROYED",490,275,42,RED);Text(TextFormat("You reached wave %d  |  Kills %d",wave,kills),490,335,20,WHITE);Button({515,385,250,52},"REPAIR BASE / RETRY",true);}
}
static void DrawMenu(){
 ClearBackground(Color{13,16,30,255});
 DrawCircle(1010,250,175,Color{24,29,56,255});DrawCircleLines(1010,250,175,Fade(units[4].color,.55f));
 DrawAnimeCharacter({1010,250},4,3);DrawAnimeCharacter({900,360},1,2);DrawAnimeCharacter({1120,360},2,2);
 Text("ANIME",220,92,34,Color{135,164,255,255});Text("TOWER DEFENSE",220,132,52,WHITE);
 Text("TACTICAL ANIME BATTLES",224,194,21,Color{185,196,226,255});
 Button({220,270,330,58},"PLAY",true);Button({220,342,330,58},"SUMMON PORTAL");Button({220,414,330,58},"BACKPACK");
 Button({220,486,330,58},"EXIT");
 Text(TextFormat("GOLD  %d     UNITS  %d",gold,(int)collection.size()),222,574,20,GOLD);
 Text("Build your squad. Defend the gate. Survive the waves.",222,620,18,GRAY);
}
static void DrawSummon(){
 ClearBackground(Color{17,19,37,255});DrawCircle(640,270,220,Color{27,30,60,255});DrawCircleLines(640,270,220,Fade(units[5].color,.6f));
 Text("SUMMON PORTAL",440,65,42,WHITE);Text("One summon costs 100 gold  |  Common to Mythic",350,125,20,LIGHTGRAY);Text(TextFormat("EPIC+ GUARANTEE IN %d SUMMON(S)",10-pity),480,153,16,GOLD);
 for(int i=0;i<6;i++){int cx=330+(i%3)*310,cy=245+(i/3)*130;
  Panel({(float)(cx-105),(float)(cy-55),210,116},Color{35,42,66,245});
  DrawAnimeCharacter({(float)cx,(float)(cy-5)},i,1);
  Text(units[i].name,cx-45,cy+35,17,WHITE);Text(units[i].rarity,cx-45,cy+56,14,units[i].color);
 }
 Button({470,530,340,65},"SUMMON  (100 GOLD)",true,gold<100);Button({20,20,150,48},"BACK");
 Text(TextFormat("YOUR GOLD: %d",gold),510,615,20,GOLD);
 if(lastSummon>=0&&revealTimer>0){
  DrawRectangle(0,0,W,H,Fade(BLACK,.58f));Panel({440,185,400,360},Color{27,31,53,255});
  Text("NEW UNIT!",555,210,28,GOLD);DrawAnimeCharacter({640,355},lastSummon,2);
  Text(units[lastSummon].name,570,420,25,WHITE);Text(units[lastSummon].rarity,590,455,19,units[lastSummon].color);
  Text("Added to your backpack",540,495,17,LIGHTGRAY);Button({550,510,180,42},"CONTINUE",true);
 }
}
static void DrawBackpack(){
 ClearBackground(Color{15,19,35,255});Text("BACKPACK  /  YOUR UNITS",380,38,36,WHITE);
 Text("Select a fighter here, then place them on the battlefield.",340,82,18,LIGHTGRAY);
 int cols=4;
 for(int id=0;id<6;id++)if(OwnedCount(id)>0){
  int x=95+(id%cols)*275,y=135+(id/cols)*155;
  bool active=(id==selected);
  Panel({(float)x,(float)y,245,132},active?Color{58,49,94,255}:Color{35,42,64,255});
  DrawAnimeCharacter({(float)(x+58),(float)(y+66)},id,1);
  Text(units[id].name,x+112,y+22,19,WHITE);Text(units[id].rarity,x+112,y+46,15,units[id].color);
  Text(TextFormat("OWNED %d  |  ON FIELD %d",OwnedCount(id),DeployedCount(id)),x+112,y+70,13,LIGHTGRAY);
  Text(TextFormat("DMG %.0f  RANGE %.0f",units[id].damage,units[id].range),x+112,y+91,13,LIGHTGRAY);
  if(Click({(float)x,(float)y,245,132}))selected=id;
 }
 if(collection.empty())Text("No units yet. Visit the summon portal.",390,300,22,GRAY);
 Button({20,20,150,48},"BACK");Text(TextFormat("Owned: %d", (int)collection.size()),1050,38,18,GOLD);
 Text(TextFormat("SELECTED: %s",units[selected].name),480,650,20,GOLD);
}
int main(){
 SetConfigFlags(FLAG_VSYNC_HINT);InitWindow(W,H,"Anime Tower Defense 2D");SetTargetFPS(60);Load();
 while(!WindowShouldClose()){
  float dt=std::min(GetFrameTime(),.04f);
  if(screen==MENU){
   if(Click({220,270,330,58}))screen=PLAY;
   if(Click({220,342,330,58})){screen=SUMMON;lastSummon=-1;}
   if(Click({220,414,330,58}))screen=BACKPACK;
   if(Click({220,486,330,58}))break;
  }else if(screen==SUMMON){
   if(Click({20,20,150,48})&&revealTimer<=0)screen=MENU;
   if(revealTimer>0&&Click({550,510,180,42}))revealTimer=0;
   else if(revealTimer<=0&&Click({470,530,340,65})&&gold>=100){
    gold-=100;lastSummon=Roll();if(lastSummon>=3)pity=0;else pity++;collection.push_back(lastSummon);revealTimer=2.8f;Save();
   }
  }else if(screen==BACKPACK){if(Click({20,20,150,48}))screen=MENU;}
  else if(screen==PLAY){if(IsKeyPressed(KEY_ESCAPE)){screen=MENU;Save();}Update(dt);}
  BeginDrawing();
  if(screen==MENU)DrawMenu();else if(screen==PLAY)DrawGame();else if(screen==SUMMON)DrawSummon();else DrawBackpack();
  EndDrawing();
 }
 Save();CloseWindow();return 0;
}
