#include "GameScene.hpp"
#include "SoundFX.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace koko {
namespace {
constexpr Color Ink{13, 17, 31, 255};
constexpr Color Panel{24, 31, 52, 248};
constexpr Color Panel2{34, 44, 70, 255};
constexpr Color White{246, 248, 255, 255};
constexpr Color Muted{157, 170, 197, 255};
constexpr Color Gold{255, 207, 102, 255};
constexpr Color Cyan{92, 224, 231, 255};
constexpr Color Pink{255, 116, 171, 255};
constexpr Color Purple{151, 117, 255, 255};

float Distance(Vec2 a, Vec2 b) {
    const float dx = a.x - b.x, dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}
Color HeroColor(int style) {
    static const Color colors[] = {
        {106, 128, 255, 255}, {255, 112, 160, 255}, {83, 213, 188, 255},
        {255, 185, 87, 255}, {177, 125, 255, 255}
    };
    return colors[style % 5];
}
}

bool GameScene::Hit(float x, float y, float w, float h, Vec2 p) const {
    return p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + h;
}

void GameScene::OnEnter(Engine&) { BuildMap(); }

void GameScene::BuildMap() {
    towers_.clear();
    if (mapIndex_ == 0) {
        path_ = {{90,300},{250,300},{250,490},{480,490},{480,245},{730,245},{730,440},{1000,440}};
    } else if (mapIndex_ == 1) {
        path_ = {{90,470},{250,470},{250,235},{500,235},{500,520},{770,520},{770,300},{1000,300}};
    } else {
        path_ = {{90,220},{310,220},{310,430},{520,430},{520,180},{790,180},{790,480},{1000,480}};
    }
    const Vec2 pads[3][8] = {
        {{155,190},{350,370},{390,570},{580,365},{635,150},{850,335},{910,540},{980,235}},
        {{160,555},{355,350},{390,130},{610,360},{650,590},{865,420},{900,180},{980,390}},
        {{180,330},{390,150},{420,520},{620,310},{680,560},{860,100},{900,390},{1060,550}}
    };
    for (int i=0;i<8;++i) {
        Tower t; t.position=pads[mapIndex_][i]; t.pad=i; towers_.push_back(t);
    }
}

Vec2 GameScene::PathPosition(float progress) const {
    if (path_.empty()) return {};
    const float total = static_cast<float>(path_.size() - 1);
    const float scaled = std::clamp(progress, 0.0f, 0.9999f) * total;
    const int segment = std::clamp(static_cast<int>(scaled), 0, static_cast<int>(path_.size()) - 2);
    const float t = scaled - segment;
    const Vec2 a = path_[segment], b = path_[segment + 1];
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

void GameScene::StartWave() {
    if (waveActive_ || screen_ != Screen::Battle) return;
    ++wave_;
    toSpawn_ = 7 + wave_ * 3;
    spawned_ = 0;
    spawnTimer_ = 0.0f;
    waveActive_ = true;
    waveBanner_ = 2.0f;
    PlayEffect(3);
}

void GameScene::SpawnEnemy() {
    Enemy enemy;
    enemy.maxHp = 42.0f + wave_ * 19.0f;
    enemy.hp = enemy.maxHp;
    enemy.speed = 0.075f + std::min(wave_, 12) * 0.003f;
    enemy.reward = 18 + wave_ * 2;
    enemy.radius = 14.0f;
    if (wave_ % 5 == 0 && spawned_ == toSpawn_ - 1) {
        enemy.boss = true;
        enemy.maxHp *= 7.0f;
        enemy.hp = enemy.maxHp;
        enemy.speed *= 0.55f;
        enemy.reward *= 8;
        enemy.radius = 27.0f;
    }
    enemies_.push_back(enemy);
    ++spawned_;
}

int GameScene::FindEnemyAt(Vec2 point) const {
    for (int i = static_cast<int>(enemies_.size()) - 1; i >= 0; --i) {
        if (enemies_[i].alive && Distance(PathPosition(enemies_[i].progress), point) < enemies_[i].radius + 12)
            return i;
    }
    return -1;
}

void GameScene::UpdateProjectiles(float dt) {
    for (auto& p : projectiles_) {
        p.life += dt;
        p.to.x += 0.0f;
    }
    projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(),
        [](const Projectile& p) { return p.life >= p.maxLife; }), projectiles_.end());
}

void GameScene::UpdateBattle(float dt) {
    if (waveActive_) {
        spawnTimer_ -= dt;
        if (spawnTimer_ <= 0.0f && spawned_ < toSpawn_) {
            SpawnEnemy();
            spawnTimer_ = std::max(0.42f, 1.05f - wave_ * 0.025f);
        }
    }

    for (auto& enemy : enemies_) {
        if (!enemy.alive) continue;
        enemy.progress += enemy.speed * dt;
        if (enemy.progress >= 1.0f) {
            enemy.alive = false;
            baseHp_ -= enemy.boss ? 5 : 1;
            PlayEffect(4);
            if (baseHp_ <= 0) {
                baseHp_ = 0;
                waveActive_ = false;
                victory_ = false;
                screen_ = Screen::Result;
                return;
            }
        }
    }

    for (auto& tower : towers_) {
        if (!tower.placed) continue;
        tower.cooldown -= dt;
        if (tower.cooldown > 0.0f) continue;
        int target = -1;
        float bestProgress = -1.0f;
        for (int i = 0; i < static_cast<int>(enemies_.size()); ++i) {
            const auto& enemy = enemies_[i];
            if (!enemy.alive) continue;
            const Vec2 pos = PathPosition(enemy.progress);
            if (Distance(tower.position, pos) <= tower.range && enemy.progress > bestProgress) {
                bestProgress = enemy.progress;
                target = i;
            }
        }
        if (target >= 0) {
            auto& enemy = enemies_[target];
            const float damage = 23.0f + tower.level * 17.0f;
            enemy.hp -= damage;
            tower.cooldown = std::max(0.24f, 0.82f - tower.level * 0.08f);
            projectiles_.push_back({tower.position, PathPosition(enemy.progress), 0.0f, 0.14f, damage});
            if (enemy.hp <= 0.0f) {
                enemy.alive = false;
                gold_ += enemy.reward;
                ++totalKills_;
                PlayEffect(1);
            }
        }
    }

    enemies_.erase(std::remove_if(enemies_.begin(), enemies_.end(),
        [](const Enemy& e) { return !e.alive; }), enemies_.end());
    UpdateProjectiles(dt);

    if (waveActive_ && spawned_ >= toSpawn_ && enemies_.empty()) {
        waveActive_ = false;
        gold_ += 75 + wave_ * 10;
        if (wave_ >= 10) {
            victory_ = true;
            screen_ = Screen::Result;
        }
    }
}

void GameScene::Update(Engine& e, float dt) {
    clock_ += dt;
    if (waveBanner_ > 0.0f) waveBanner_ -= dt;
    const Vec2 m = e.MousePosition();

    if (e.WasKeyPressed(VK_ESCAPE)) {
        if (screen_ == Screen::Battle) screen_ = Screen::Lobby;
        else screen_ = Screen::Lobby;
    }
    if (screen_ == Screen::Battle) UpdateBattle(dt);

    if (!e.WasMouseClicked()) return;
    PlayEffect(0);
    if (Hit(24, 18, 1232, 70, m)) {
        if (Hit(1070, 27, 170, 48, m)) screen_ = Screen::Lobby;
    }

    if (screen_ == Screen::Lobby) {
        if (Hit(80, 345, 210, 62, m)) { mapIndex_=0; BuildMap(); return; }
        if (Hit(310, 345, 210, 62, m)) { mapIndex_=1; BuildMap(); return; }
        if (Hit(540, 345, 210, 62, m)) { mapIndex_=2; BuildMap(); return; }
        if (Hit(80, 460, 260, 74, m)) { screen_ = Screen::Battle; }
        else if (Hit(370, 460, 260, 74, m)) screen_ = Screen::Summon;
        else if (Hit(660, 460, 260, 74, m)) screen_ = Screen::Collection;
    } else if (screen_ == Screen::Battle) {
        if (Hit(1040, 600, 190, 62, m)) { StartWave(); return; }
        if (Hit(1050, 515, 175, 58, m) && selectedPad_ >= 0) {
            auto& tower = towers_[selectedPad_];
            if (!tower.placed && gold_ >= 120) {
                gold_ -= 120;
                tower.placed = true;
                tower.level = 1;
            } else if (tower.placed && tower.level < 4 && gold_ >= 100 * tower.level) {
                gold_ -= 100 * tower.level;
                ++tower.level;
                tower.range += 18.0f;
            }
            return;
        }
        selectedPad_ = -1;
        for (int i = 0; i < static_cast<int>(towers_.size()); ++i) {
            if (Distance(towers_[i].position, m) < 32.0f) { selectedPad_ = i; break; }
        }
        if (selectedPad_ < 0) {
            const int enemy = FindEnemyAt(m);
            if (enemy >= 0) selectedPad_ = -1;
        }
    } else if (screen_ == Screen::Summon) {
        if (Hit(850, 445, 270, 72, m) && gems_ >= 10) {
            gems_ -= 10;
            PlayEffect(2);
            const int hero = static_cast<int>((ownedHeroes_.size() * 3 + wave_ + totalKills_) % 5);
            ownedHeroes_.push_back(hero);
            selectedHero_ = hero;
        }
    } else if (screen_ == Screen::Collection) {
        for (int i = 0; i < static_cast<int>(ownedHeroes_.size()); ++i) {
            const float x = 70.0f + (i % 5) * 230.0f;
            const float y = 205.0f + (i / 5) * 210.0f;
            if (Hit(x, y, 190, 175, m)) selectedHero_ = ownedHeroes_[i];
        }
    } else if (screen_ == Screen::Result) {
        if (Hit(500, 500, 280, 70, m)) {
            enemies_.clear();
            projectiles_.clear();
            wave_ = 0;
            baseHp_ = 20;
            waveActive_ = false;
            for (auto& tower : towers_) { tower.placed = false; tower.level = 1; }
            screen_ = Screen::Lobby;
        }
    }
}

void GameScene::DrawHero(Engine& e, Vec2 c, float s, int style, bool animated) {
    const Color hair = HeroColor(style);
    const float bob = animated ? std::sin(clock_ * 6.0f + style) * 4.0f : 0.0f;
    const float step = animated ? std::sin(clock_ * 9.0f + style) * 7.0f : 0.0f;
    e.FillCircle(c.x, c.y + 38.0f * s + bob, 34.0f * s, Color{0, 0, 0, 65});
    const Color outfits[] = {{48,57,91,255},{104,48,82,255},{34,93,91,255},{116,75,43,255},{72,53,113,255}};
    e.FillRect(c.x - 30*s, c.y + 2*s + bob, 60*s, 58*s, outfits[style%5], 12);
    e.FillCircle(c.x, c.y + 23*s + bob, 28*s, outfits[style%5]);
    e.FillRect(c.x - 8*s, c.y + 6*s + bob, 16*s, 42*s, Color{225,222,244,220}, 4);
    e.FillCircle(c.x, c.y + 12*s + bob, 5*s, Gold);
    e.FillRect(c.x - 35*s, c.y + 7*s + bob, 70*s, 12*s, hair, 5);
    e.DrawLine(c.x - 25*s, c.y + 20*s + bob, c.x - 46*s, c.y + 48*s + bob, hair, 7*s);
    e.DrawLine(c.x + 25*s, c.y + 20*s + bob, c.x + 46*s, c.y + 48*s + bob, hair, 7*s);
    e.FillRect(c.x - 34*s, c.y + 13*s + bob, 68*s, 18*s, hair, 8);
    e.FillCircle(c.x, c.y - 20*s + bob, 29*s, Color{255, 213, 190, 255});
    e.FillCircle(c.x - 19*s, c.y - 36*s + bob, 17*s, hair);
    e.FillCircle(c.x + 14*s, c.y - 39*s + bob, 20*s, hair);
    e.FillCircle(c.x - 27*s, c.y - 17*s + bob, 9*s, hair);
    e.FillCircle(c.x + 27*s, c.y - 18*s + bob, 9*s, hair);
    if(style%5==0){
        e.DrawLine(c.x-19*s,c.y-48*s+bob,c.x-30*s,c.y-67*s+bob,hair,8*s);
        e.DrawLine(c.x+3*s,c.y-48*s+bob,c.x+8*s,c.y-70*s+bob,hair,8*s);
    } else if(style%5==1){
        e.FillCircle(c.x-38*s,c.y-4*s+bob,12*s,hair);
        e.FillCircle(c.x+38*s,c.y-4*s+bob,12*s,hair);
        e.DrawLine(c.x-38*s,c.y+3*s+bob,c.x-47*s,c.y+37*s+bob,hair,7*s);
        e.DrawLine(c.x+38*s,c.y+3*s+bob,c.x+47*s,c.y+37*s+bob,hair,7*s);
    } else if(style%5==2){
        e.FillRect(c.x-29*s,c.y-39*s+bob,58*s,6*s,Cyan,3);
        e.FillCircle(c.x+22*s,c.y-36*s+bob,5*s,Gold);
    } else if(style%5==3){
        e.DrawLine(c.x-18*s,c.y-44*s+bob,c.x-29*s,c.y-68*s+bob,hair,9*s);
        e.DrawLine(c.x+18*s,c.y-44*s+bob,c.x+29*s,c.y-68*s+bob,hair,9*s);
        e.FillCircle(c.x-29*s,c.y-68*s+bob,5*s,Gold);
        e.FillCircle(c.x+29*s,c.y-68*s+bob,5*s,Gold);
    } else {
        e.FillRect(c.x-22*s,c.y-48*s+bob,44*s,5*s,Gold,2);
        e.FillCircle(c.x,c.y-58*s+bob,8*s,Gold);
        e.FillCircle(c.x,c.y-58*s+bob,3*s,White);
    }
    e.FillRect(c.x - 25*s, c.y - 30*s + bob, 50*s, 13*s, hair, 6);
    e.FillCircle(c.x - 9*s, c.y - 17*s + bob, 3*s, Ink);
    e.FillCircle(c.x + 9*s, c.y - 17*s + bob, 3*s, Ink);
    e.FillCircle(c.x - 10*s, c.y - 19*s + bob, 1.2f*s, White);
    e.FillCircle(c.x + 8*s, c.y - 19*s + bob, 1.2f*s, White);
    e.FillCircle(c.x - 31*s, c.y - 5*s + bob, 5*s, Color{255,145,151,190});
    e.FillCircle(c.x + 31*s, c.y - 5*s + bob, 5*s, Color{255,145,151,190});
    e.DrawLine(c.x - 6*s, c.y - 3*s + bob, c.x + 6*s, c.y - 3*s + bob, Color{190, 91, 111, 255}, 2*s);
    e.DrawLine(c.x - 15*s, c.y + 52*s + bob, c.x - 17*s + step*s, c.y + 80*s + bob, Color{27,32,54,255}, 10*s);
    e.DrawLine(c.x + 15*s, c.y + 52*s + bob, c.x + 17*s - step*s, c.y + 80*s + bob, Color{27,32,54,255}, 10*s);
    e.DrawLine(c.x + 31*s, c.y + 18*s + bob, c.x + 52*s, c.y - 2*s + bob, Color{226,225,244,255}, 5*s);
    e.DrawLine(c.x + 52*s, c.y - 2*s + bob, c.x + 65*s, c.y - 18*s + bob, style%2==0?Gold:Cyan, 4*s);
    e.FillCircle(c.x + 65*s, c.y - 18*s + bob, 5*s, style%2==0?Cyan:Pink);
    if(style%5==2 || style%5==4){
        e.FillCircle(c.x-35*s,c.y+30*s+bob,7*s,Gold);
        e.DrawLine(c.x-35*s,c.y+30*s+bob,c.x-51*s,c.y+46*s+bob,Cyan,3*s);
    }
    e.FillCircle(c.x, c.y + 12*s + bob, 5*s, Gold);
}

void GameScene::DrawTopBar(Engine& e) {
    e.FillRect(24, 18, 1232, 70, Panel, 16);
    e.DrawText(L"KOKO", 48, 34, 22, Cyan, true);
    e.DrawText(L"ANIME DEFENSE", 118, 37, 19, White, true);
    e.DrawText(L"2D TACTICAL RPG", 120, 61, 10, Muted, true);
    e.FillRect(805, 31, 112, 42, Panel2, 10);
    e.DrawText(L"GOLD  " + std::to_wstring(gold_), 818, 44, 14, Gold, true);
    e.FillRect(928, 31, 112, 42, Panel2, 10);
    e.DrawText(L"GEMS  " + std::to_wstring(gems_), 941, 44, 14, Cyan, true);
    e.FillRect(1070, 27, 170, 48, Color{56, 49, 91, 255}, 10);
    e.DrawText(L"MAIN MENU", 1105, 43, 14, White, true);
}

void GameScene::DrawNavigation(Engine& e) {
    e.FillRect(24, 640, 1232, 56, Panel, 14);
    e.DrawText(L"LOBBY", 115, 660, 15, White, true);
    e.DrawText(L"SUMMON", 410, 660, 15, Muted, true);
    e.DrawText(L"COLLECTION", 700, 660, 15, Muted, true);
    e.DrawText(L"BATTLE", 1015, 660, 15, Muted, true);
}

void GameScene::DrawLobby(Engine& e) {
    e.FillRect(24, 108, 1232, 510, Panel, 18);
    e.FillCircle(1000, 315, 215, Color{64, 54, 128, 80});
    e.DrawText(L"THE GATE OF", 75, 160, 17, Cyan, true);
    e.DrawText(L"THE LAST REALM", 75, 190, 43, White, true);
    e.DrawText(L"Build your squad. Hold the line. Save the realm.", 78, 250, 17, Muted);
    e.DrawText(L"10 waves  /  5th wave boss  /  defend the crystal core", 78, 285, 13, Muted);
    e.DrawText(L"CHOOSE YOUR BATTLEFIELD", 82, 320, 13, Cyan, true);
    const wchar_t* mapNames[] = {L"EMERALD FOREST",L"FROST SHRINE",L"SUNSET RUINS"};
    const Color mapColors[] = {{48,105,82,255},{82,130,165,255},{166,104,64,255}};
    for(int i=0;i<3;++i){
        const float x=80.0f+i*230.0f;
        e.FillRect(x,345,210,62,mapIndex_==i?Purple:Panel2,10);
        e.FillCircle(x+27,376,12,mapColors[i]);
        e.DrawText(mapNames[i],x+48,367,12,White,true);
        if(mapIndex_==i)e.DrawText(L"SELECTED",x+48,385,9,Gold,true);
    }
    DrawHero(e, {930, 330}, 2.2f, 0, true);
    DrawHero(e, {1080, 365}, 1.45f, 1, true);
    DrawHero(e, {790, 390}, 1.25f, 2, true);
    e.FillRect(80, 460, 260, 74, Purple, 13);
    e.DrawText(L"START BATTLE", 125, 485, 20, White, true);
    e.FillRect(370, 460, 260, 74, Panel2, 13);
    e.DrawText(L"SUMMON HERO", 420, 485, 20, White, true);
    e.FillRect(660, 460, 260, 74, Panel2, 13);
    e.DrawText(L"COLLECTION", 715, 485, 20, White, true);
    e.DrawText(L"DEMO BUILD 0.3  |  Choose a map and build your squad", 82, 570, 12, Muted);
}

void GameScene::DrawBattle(Engine& e) {
    const Color ground = mapIndex_==0 ? Color{19,34,43,255} : (mapIndex_==1 ? Color{35,51,70,255} : Color{64,42,32,255});
    const Color grass = mapIndex_==0 ? Color{45,80,67,110} : (mapIndex_==1 ? Color{133,184,211,95} : Color{180,126,69,100});
    const Color roadEdge = mapIndex_==0 ? Color{76,67,61,255} : (mapIndex_==1 ? Color{110,132,151,255} : Color{103,68,48,255});
    const Color roadFill = mapIndex_==0 ? Color{137,119,96,255} : (mapIndex_==1 ? Color{185,202,214,255} : Color{193,145,91,255});
    e.FillRect(24, 108, 1232, 510, ground, 18);
    // Decorative grass tiles.
    for (int y = 125; y < 610; y += 42)
        for (int x = 40; x < 1240; x += 48)
            e.FillRect(static_cast<float>(x), static_cast<float>(y), 2, 2, grass);
    // Winding enemy road.
    for (size_t i = 1; i < path_.size(); ++i) {
        e.DrawLine(path_[i-1].x, path_[i-1].y, path_[i].x, path_[i].y, roadEdge, 54);
        e.DrawLine(path_[i-1].x, path_[i-1].y, path_[i].x, path_[i].y, roadFill, 43);
        e.DrawLine(path_[i-1].x, path_[i-1].y, path_[i].x, path_[i].y, Color{167, 146, 117, 255}, 2);
    }
    if(mapIndex_==0){
        for(int i=0;i<13;++i){float x=65.0f+(i*83)%1110;float y=145.0f+(i*137)%420;e.FillCircle(x,y,11+(i%3)*3,Color{28,75,56,255});e.FillCircle(x-3,y-4,5,Color{76,133,81,255});}
    } else if(mapIndex_==1){
        for(int i=0;i<11;++i){float x=70.0f+(i*97)%1090;float y=150.0f+(i*113)%410;e.FillCircle(x,y,13+(i%3)*3,Color{112,155,183,255});e.FillCircle(x-4,y-5,6,Color{188,219,234,255});}
    } else {
        for(int i=0;i<10;++i){float x=70.0f+(i*101)%1090;float y=150.0f+(i*127)%410;e.FillRect(x-9,y-20,18,40,Color{117,73,45,255},4);e.FillCircle(x,y-20,17,Color{201,128,63,255});}
    }
    e.FillCircle(path_.front().x, path_.front().y, 27, Color{207, 92, 93, 255});
    e.DrawText(L"SPAWN", path_.front().x - 26, path_.front().y - 48, 11, White, true);
    e.FillCircle(path_.back().x, path_.back().y, 30, Color{78, 199, 222, 255});
    e.DrawText(L"CORE", path_.back().x - 18, path_.back().y - 52, 11, White, true);

    for (int i = 0; i < static_cast<int>(towers_.size()); ++i) {
        const auto& t = towers_[i];
        const Color ring = selectedPad_ == i ? Gold : Color{105, 166, 173, 180};
        e.FillCircle(t.position.x, t.position.y, 26, Color{20, 28, 40, 210});
        e.FillCircle(t.position.x, t.position.y, 22, ring);
        e.FillCircle(t.position.x, t.position.y, 17, t.placed ? Purple : Color{55, 75, 83, 255});
        if (t.placed) {
            e.FillCircle(t.position.x, t.position.y - 3, 10, HeroColor(i));
            e.DrawText(std::to_wstring(t.level), t.position.x - 4, t.position.y + 8, 10, White, true);
            if (selectedPad_ == i) {
                e.FillCircle(t.position.x, t.position.y, t.range, Color{105, 166, 255, 18});
                e.DrawText(L"LV " + std::to_wstring(t.level), t.position.x - 19, t.position.y + 31, 10, White, true);
            }
        } else {
            e.DrawText(L"+", t.position.x - 7, t.position.y - 12, 24, White, true);
        }
    }
    for (const auto& enemy : enemies_) {
        const Vec2 p = PathPosition(enemy.progress);
        e.FillCircle(p.x, p.y, enemy.radius + 3, Color{10, 12, 20, 170});
        if(enemy.boss){e.FillCircle(p.x,p.y,enemy.radius+10,Color{151,117,255,65});e.FillCircle(p.x,p.y,enemy.radius+5,Color{255,207,102,90});}
        e.FillCircle(p.x, p.y, enemy.radius, enemy.boss ? Purple : Color{220, 91, 111, 255});
        e.FillCircle(p.x - 5, p.y - 4, 3, White);
        e.FillCircle(p.x + 5, p.y - 4, 3, White);
        const float barW = enemy.boss ? 64.0f : 38.0f;
        e.FillRect(p.x - barW/2, p.y - enemy.radius - 11, barW, 5, Color{60, 25, 38, 255});
        e.FillRect(p.x - barW/2, p.y - enemy.radius - 11, barW * std::clamp(enemy.hp / enemy.maxHp, 0.0f, 1.0f), 5, Color{104, 225, 133, 255});
    }
    for (const auto& p : projectiles_) {
        e.DrawLine(p.from.x, p.from.y, p.to.x, p.to.y, Cyan, 4);
        e.FillCircle(p.to.x, p.to.y, 5, White);
    }

    e.FillRect(40, 120, 235, 54, Panel, 10);
    e.DrawText(L"WAVE " + std::to_wstring(wave_), 56, 132, 18, White, true);
    e.DrawText(L"CORE " + std::to_wstring(baseHp_) + L" / 20", 56, 153, 12, Cyan, true);
    e.FillRect(1040, 120, 190, 465, Panel, 14);
    e.DrawText(L"COMMAND", 1062, 143, 17, White, true);
    e.DrawText(L"Select a pad", 1062, 181, 12, Muted);
    if (selectedPad_ >= 0) {
        const auto& t = towers_[selectedPad_];
        e.DrawText(t.placed ? L"Hero tower" : L"Empty pad", 1062, 215, 15, Cyan, true);
        if (t.placed) {
            e.DrawText(L"Level " + std::to_wstring(t.level), 1062, 244, 13, White);
            e.DrawText(L"Range " + std::to_wstring(static_cast<int>(t.range)), 1062, 266, 12, Muted);
            e.DrawText(L"Upgrade cost", 1062, 315, 12, Muted);
            e.DrawText(L" " + std::to_wstring(100 * t.level) + L" gold", 1062, 337, 15, Gold, true);
        } else {
            e.DrawText(L"Deploy a hero", 1062, 244, 13, White);
            e.DrawText(L"Cost: 120 gold", 1062, 270, 13, Gold, true);
        }
        e.FillRect(1058, 515, 154, 58, Purple, 10);
        e.DrawText(t.placed ? L"UPGRADE" : L"DEPLOY", 1093, 535, 15, White, true);
    } else {
        e.DrawText(L"Tap a circle", 1062, 215, 13, Muted);
        e.DrawText(L"to deploy or", 1062, 237, 13, Muted);
        e.DrawText(L"upgrade heroes.", 1062, 259, 13, Muted);
    }
    e.FillRect(1040, 600, 190, 62, waveActive_ ? Panel2 : Color{58, 143, 120, 255}, 12);
    e.DrawText(waveActive_ ? L"WAVE RUNNING" : L"START WAVE", 1064, 621, 15, White, true);
    if (waveBanner_ > 0.0f) {
        e.FillRect(410, 112, 400, 48, Color{33, 38, 72, 235}, 12);
        e.DrawText(L"WAVE " + std::to_wstring(wave_) + L" INCOMING", 510, 127, 19, Gold, true);
    }
    e.DrawText(L"KILLS " + std::to_wstring(totalKills_), 55, 590, 12, White, true);
}

void GameScene::DrawSummon(Engine& e) {
    e.FillRect(24, 108, 1232, 510, Panel, 18);
    e.DrawText(L"SUMMONING ALTAR", 65, 145, 30, White, true);
    e.DrawText(L"Spend gems to recruit a new ally.", 68, 188, 16, Muted);
    e.FillRect(110, 235, 620, 315, Panel2, 16);
    e.FillCircle(420, 420, 116, Color{85, 67, 150, 100});
    e.FillCircle(420, 420, 78, Color{119, 91, 201, 140});
    DrawHero(e, {420, 345}, 1.9f, selectedHero_, true);
    e.DrawText(L"ANCIENT PORTAL", 345, 515, 14, Cyan, true);
    e.FillRect(790, 265, 360, 250, Panel2, 16);
    e.DrawText(L"STANDARD RECRUIT", 830, 300, 20, White, true);
    e.DrawText(L"Random hero  /  10 gems", 832, 342, 15, Muted);
    e.DrawText(L"Owned heroes: " + std::to_wstring(ownedHeroes_.size()), 832, 380, 14, Cyan);
    e.FillRect(850, 445, 270, 72, Purple, 13);
    e.DrawText(L"SUMMON  x1", 930, 470, 20, White, true);
}

void GameScene::DrawCollection(Engine& e) {
    e.FillRect(24, 108, 1232, 510, Panel, 18);
    e.DrawText(L"HERO COLLECTION", 65, 145, 30, White, true);
    e.DrawText(L"Select a hero to inspect your roster.", 68, 188, 15, Muted);
    for (int i = 0; i < static_cast<int>(ownedHeroes_.size()); ++i) {
        const float x = 70.0f + (i % 5) * 230.0f;
        const float y = 220.0f + (i / 5) * 190.0f;
        e.FillRect(x, y, 190, 165, Panel2, 13);
        DrawHero(e, {x + 95, y + 67}, 0.72f, ownedHeroes_[i], true);
        e.DrawText(L"ALLY " + std::to_wstring(i + 1), x + 17, y + 130, 13, White, true);
        e.DrawText(L"RARE", x + 17, y + 148, 10, Gold, true);
    }
    e.FillRect(1000, 220, 210, 165, Color{45, 39, 82, 255}, 13);
    DrawHero(e, {1105, 275}, 0.85f, selectedHero_, true);
    e.DrawText(L"SELECTED HERO", 1030, 355, 12, Cyan, true);
}

void GameScene::DrawResult(Engine& e) {
    e.FillRect(24, 108, 1232, 510, Panel, 18);
    e.FillCircle(640, 320, 180, Color{83, 69, 150, 80});
    e.DrawText(victory_ ? L"REALM DEFENDED!" : L"THE CORE HAS FALLEN", 330, 205, 34, victory_ ? Gold : Pink, true);
    e.DrawText(L"Waves cleared: " + std::to_wstring(wave_), 525, 285, 19, White, true);
    e.DrawText(L"Enemies defeated: " + std::to_wstring(totalKills_), 525, 322, 16, Muted);
    e.FillRect(500, 500, 280, 70, Purple, 13);
    e.DrawText(L"RETURN TO LOBBY", 545, 524, 18, White, true);
}

void GameScene::Render(Engine& e) {
    e.Clear(Ink);
    e.FillCircle(1120, 100, 230, Color{44, 47, 105, 38});
    DrawTopBar(e);
    switch (screen_) {
    case Screen::Lobby: DrawLobby(e); break;
    case Screen::Battle: DrawBattle(e); break;
    case Screen::Summon: DrawSummon(e); break;
    case Screen::Collection: DrawCollection(e); break;
    case Screen::Result: DrawResult(e); break;
    }
    if (screen_ != Screen::Battle && screen_ != Screen::Result) DrawNavigation(e);
}

} // namespace koko
