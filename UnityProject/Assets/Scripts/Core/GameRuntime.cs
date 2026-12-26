using System;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.UI;
using UnityEngine.EventSystems;

namespace AnimeTowerDefense
{
    [Serializable] public class UnitData
    {
        public string id, title, rarity;
        public int level, count;
        public UnitData(string i, string t, string r) { id=i; title=t; rarity=r; level=1; count=1; }
    }

    [Serializable] public class SaveData
    {
        public int gold=650, gems=30, wave=0, wins=0;
        public List<UnitData> units=new List<UnitData>();
    }

    public sealed class GameRuntime : MonoBehaviour
    {
        private const string SaveKey="ATD_UNITY_SAVE_1";
        private SaveData data;
        private Canvas canvas;
        private Font font;
        private RectTransform root, content;
        private string page="Home";
        private int selected=-1, placed=0, enemyCount=0, baseHp=100;
        private float battleClock, enemyClock, attackClock;
        private bool waveRunning;\n        private Text battleStatus;
        private readonly List<float> enemies=new List<float>();
        private readonly List<int> towers=new List<int>();
        private readonly string[] ids={"yuji","ichigo","denji","tanjiro","gojo","kisuke"};
        private readonly string[] names={"Yuji Itadori","Ichigo Kurosaki","Denji","Tanjiro Kamado","Satoru Gojo","Kisuke Urahara"};
        private readonly string[] rarities={"Rare","Epic","Legendary","Epic","Mythic","Legendary"};
        private readonly Color[] colors={new Color(.82f,.24f,.28f),new Color(.2f,.25f,.42f),new Color(.9f,.65f,.2f),new Color(.22f,.62f,.42f),new Color(.28f,.72f,.95f),new Color(.5f,.36f,.72f)};
        private Color ink=new Color(.91f,.94f,1f), muted=new Color(.58f,.65f,.77f), panel=new Color(.075f,.095f,.15f), accent=new Color(.37f,.55f,1f);

        private void Start()
        {
            Load();
            if(data.units.Count==0) data.units.Add(new UnitData(ids[0],names[0],"Rare"));
            BuildCanvas();
            ShowHome();
        }
        private void Load()
        {
            string json=PlayerPrefs.GetString(SaveKey,"");
            if(!string.IsNullOrEmpty(json)) { try { data=JsonUtility.FromJson<SaveData>(json); } catch { data=null; } }
            if(data==null) data=new SaveData();
            if(data.units==null) data.units=new List<UnitData>();
        }
        private void Save() { PlayerPrefs.SetString(SaveKey,JsonUtility.ToJson(data)); PlayerPrefs.Save(); }
        private void BuildCanvas()
        {
            font=Resources.GetBuiltinResource<Font>("Arial.ttf");
            var go=new GameObject("ATD Canvas",typeof(Canvas),typeof(CanvasScaler),typeof(GraphicRaycaster));
            canvas=go.GetComponent<Canvas>(); canvas.renderMode=RenderMode.ScreenSpaceOverlay;
            var scaler=go.GetComponent<CanvasScaler>(); scaler.uiScaleMode=CanvasScaler.ScaleMode.ScaleWithScreenSize; scaler.referenceResolution=new Vector2(1600,900); scaler.matchWidthOrHeight=.5f;
            if(FindFirstObjectByType<EventSystem>()==null) new GameObject("EventSystem",typeof(EventSystem),typeof(StandaloneInputModule));
            root=MakeRect("Root",go.transform); Stretch(root); Image bg=root.gameObject.AddComponent<Image>(); bg.color=new Color(.035f,.047f,.078f);
            var glow=MakeRect("TopGlow",root); glow.anchorMin=new Vector2(0,1); glow.anchorMax=new Vector2(1,1); glow.pivot=new Vector2(.5f,1); glow.sizeDelta=new Vector2(0,180); glow.anchoredPosition=Vector2.zero; glow.gameObject.AddComponent<Image>().color=new Color(.10f,.16f,.29f,.42f);
            var header=MakeRect("Header",root); header.anchorMin=new Vector2(0,1); header.anchorMax=new Vector2(1,1); header.pivot=new Vector2(.5f,1); header.sizeDelta=new Vector2(0,82); header.anchoredPosition=Vector2.zero;
            Label(header,"ANIME  /  TOWER DEFENSE",26,ink,TextAnchor.MiddleLeft,new Vector2(30,0),new Vector2(600,82));
            Label(header,"UNITY EDITION",13,muted,TextAnchor.MiddleRight,new Vector2(-30,0),new Vector2(260,82),new Vector2(1,0));
            content=MakeRect("PageContent",root); content.anchorMin=new Vector2(0,0); content.anchorMax=new Vector2(1,1); content.offsetMin=new Vector2(28,24); content.offsetMax=new Vector2(-28,-100);
        }
        private RectTransform MakeRect(string name,Transform parent) { var g=new GameObject(name,typeof(RectTransform)); g.transform.SetParent(parent,false); return g.GetComponent<RectTransform>(); }
        private void Stretch(RectTransform r) { r.anchorMin=Vector2.zero; r.anchorMax=Vector2.one; r.offsetMin=Vector2.zero; r.offsetMax=Vector2.zero; }
        private void Clear() { for(int i=content.childCount-1;i>=0;i--) Destroy(content.GetChild(i).gameObject); }
        private Text Label(Transform p,string s,int size,Color c,TextAnchor a,Vector2 pos,Vector2 dimensions,Vector2? pivot=null)
        {
            var r=MakeRect("Text",p); r.anchorMin=r.anchorMax=pivot??new Vector2(0,1); r.pivot=pivot??new Vector2(0,1); r.anchoredPosition=pos; r.sizeDelta=dimensions;
            var t=r.gameObject.AddComponent<Text>(); t.font=font; t.text=s; t.fontSize=size; t.color=c; t.alignment=a; t.horizontalOverflow=HorizontalWrapMode.Wrap; t.verticalOverflow=VerticalWrapMode.Overflow; return t;
        }
        private Image Card(Transform p,Vector2 pos,Vector2 size,Color c)
        {
            var r=MakeRect("Card",p); r.anchorMin=r.anchorMax=new Vector2(0,1); r.pivot=new Vector2(0,1); r.anchoredPosition=pos; r.sizeDelta=size;
            var im=r.gameObject.AddComponent<Image>(); im.color=c; return im;
        }
        private Button Btn(Transform p,string text,Vector2 pos,Vector2 size,Action action,Color? color=null)
        {
            var im=Card(p,pos,size,color??accent); var b=im.gameObject.AddComponent<Button>(); b.targetGraphic=im; b.onClick.AddListener(()=>action());
            var t=Label(im.transform,text,18,ink,TextAnchor.MiddleCenter,Vector2.zero,size,new Vector2(.5f,.5f)); t.rectTransform.anchorMin=Vector2.zero; t.rectTransform.anchorMax=Vector2.one; t.rectTransform.offsetMin=Vector2.zero; t.rectTransform.offsetMax=Vector2.zero; return b;
        }
        private void Heading(string title,string subtitle)
        {
            Label(content,title,38,ink,TextAnchor.MiddleLeft,new Vector2(8,-6),new Vector2(850,54));
            Label(content,subtitle,16,muted,TextAnchor.MiddleLeft,new Vector2(10,-62),new Vector2(1000,30));
            Label(content,"GOLD  "+data.gold+"     GEMS  "+data.gems,17,new Color(1f,.82f,.38f),TextAnchor.MiddleRight,new Vector2(-12,-16),new Vector2(340,34),new Vector2(1,1));
        }
        private void Nav()
        {
            var bar=MakeRect("Navigation",root); bar.anchorMin=new Vector2(0,0); bar.anchorMax=new Vector2(1,0); bar.pivot=new Vector2(.5f,0); bar.sizeDelta=new Vector2(0,74); bar.anchoredPosition=Vector2.zero;
            Card(bar,Vector2.zero,new Vector2(2000,74),new Color(.055f,.07f,.11f));
            string[] labels={"LOBBY","SUMMON","BACKPACK","BATTLE"};
            Action[] actions={ShowHome,ShowSummon,ShowBackpack,ShowBattle};
            for(int i=0;i<labels.Length;i++) Btn(bar,labels[i],new Vector2(22+i*190,12),new Vector2(170,50),actions[i],page==new[]{"Home","Summon","Backpack","Battle"}[i]?new Color(.22f,.31f,.52f):new Color(.11f,.14f,.21f));
        }
        private void FinishPage() { Nav(); }
        private void ShowHome()
        {
            page="Home"; Clear(); Heading("THE GATEWAY","Build your squad. Summon new fighters. Defend the realm.");
            Card(content,new Vector2(8,-112),new Vector2(880,440),new Color(.09f,.12f,.19f));
            Label(content,"A NEW ERA OF DEFENSE",30,ink,TextAnchor.MiddleLeft,new Vector2(42,-160),new Vector2(650,48));
            Label(content,"Six iconic fighters. Endless enemy waves.\nCreate your team and push your strongest units to victory.",19,muted,TextAnchor.UpperLeft,new Vector2(44,-222),new Vector2(690,90));
            Btn(content,"ENTER BATTLE",new Vector2(44,-350),new Vector2(240,62),ShowBattle);
            Btn(content,"SUMMON FIGHTERS",new Vector2(302,-350),new Vector2(240,62),ShowSummon,new Color(.48f,.29f,.72f));
            Card(content,new Vector2(930,-112),new Vector2(560,440),new Color(.09f,.12f,.19f));
            Label(content,"YOUR ACCOUNT",24,ink,TextAnchor.MiddleLeft,new Vector2(966,-150),new Vector2(400,42));
            Label(content,"Owned fighters     "+data.units.Count+"\nHighest wave        "+data.wave+"\nVictories             "+data.wins+"\nBase integrity       100%",20,muted,TextAnchor.UpperLeft,new Vector2(970,-220),new Vector2(440,180));
            Label(content,"TIP  •  Upgrade units during battle to increase damage and range.",15,new Color(.55f,.76f,1f),TextAnchor.MiddleLeft,new Vector2(966,-480),new Vector2(500,45));
            FinishPage();
        }
        private void ShowSummon()
        {
            page="Summon"; Clear(); Heading("SUMMON PORTAL","Spend 100 gold to call a random fighter into your collection.");
            Card(content,new Vector2(8,-112),new Vector2(950,520),new Color(.09f,.12f,.19f));
            Label(content,"✦  THE ASTRAL GATE  ✦",32,new Color(.75f,.69f,1f),TextAnchor.MiddleCenter,new Vector2(483,-170),new Vector2(700,60),new Vector2(.5f,1));
            Label(content,"RARITY ODDS\nRare  45%\nEpic  30%\nLegendary  20%\nMythic  5%",21,muted,TextAnchor.MiddleCenter,new Vector2(483,-260),new Vector2(300,170),new Vector2(.5f,1));
            Btn(content,"SUMMON  ×1  •  100 GOLD",new Vector2(250,-500),new Vector2(460,68),Summon,new Color(.43f,.28f,.72f));
            Card(content,new Vector2(990,-112),new Vector2(500,520),new Color(.09f,.12f,.19f));
            Label(content,"RECENT COLLECTION",22,ink,TextAnchor.MiddleLeft,new Vector2(1020,-150),new Vector2(430,40));
            for(int i=Math.Max(0,data.units.Count-5);i<data.units.Count;i++) Label(content,data.units[i].title+"  •  "+data.units[i].rarity,new int[]{17,17,17,17,17}[i-Math.Max(0,data.units.Count-5)],colors[Array.IndexOf(ids,data.units[i].id)],TextAnchor.MiddleLeft,new Vector2(1020,-210-(i-Math.Max(0,data.units.Count-5))*54),new Vector2(430,38));
            FinishPage();
        }
        private void Summon()
        {
            if(data.gold<100) { ShowPopup("Not enough gold","You need 100 gold for a summon."); return; }
            data.gold-=100; float roll=UnityEngine.Random.value; string rarity=roll<.05f?"Mythic":roll<.25f?"Legendary":roll<.55f?"Epic":"Rare";
            int index=rarity=="Mythic"?4:rarity=="Legendary"?(UnityEngine.Random.value<.5f?2:5):rarity=="Epic"?(UnityEngine.Random.value<.5f?1:3):0;
            var found=data.units.Find(x=>x.id==ids[index]);
            if(found!=null) found.count++; else data.units.Add(new UnitData(ids[index],names[index],rarity));
            Save(); ShowPopup("SUMMON SUCCESS",names[index]+"\n"+rarity+" fighter added to your collection."); ShowSummon();
        }
        private void ShowBackpack()
        {
            page="Backpack"; Clear(); Heading("FIGHTER COLLECTION","Select a fighter to inspect it. Duplicate summons increase its copy count.");
            int cols=3;
            for(int i=0;i<data.units.Count;i++)
            {
                int index=i; var u=data.units[i]; int x=i%cols,y=i/cols; int charIndex=Math.Max(0,Array.IndexOf(ids,u.id));
                Card(content,new Vector2(8+x*495,-116-y*185),new Vector2(465,160),new Color(.09f,.12f,.19f));
                Card(content,new Vector2(30+x*495,-138-y*185),new Vector2(92,112),colors[charIndex]);
                Label(content,u.title,22,ink,TextAnchor.MiddleLeft,new Vector2(142+x*495,-144-y*185),new Vector2(280,36));
                Label(content,u.rarity+"  •  Lv."+u.level+"  •  Copies: "+u.count,16,muted,TextAnchor.MiddleLeft,new Vector2(142+x*495,-183-y*185),new Vector2(290,30));
                Btn(content,"SELECT",new Vector2(142+x*495,-220-y*185),new Vector2(140,38),()=>{selected=index;ShowPopup("FIGHTER SELECTED",u.title+" is ready for deployment.");},new Color(.2f,.35f,.55f));
            }
            if(data.units.Count==0) Label(content,"No fighters yet. Visit the summon portal.",22,muted,TextAnchor.MiddleLeft,new Vector2(12,-130),new Vector2(700,50));
            FinishPage();
        }
        private void ShowBattle()
        {
            page="Battle"; Clear(); Heading("DEFENSE FRONT","Deploy fighters, start a wave and protect the core.");
            Card(content,new Vector2(8,-112),new Vector2(1060,570),new Color(.075f,.105f,.13f));
            for(int i=0;i<5;i++) Card(content,new Vector2(45+i*190,-210),new Vector2(145,330),new Color(.12f,.17f,.17f));
            Label(content,"ENEMY ROUTE  ➜",18,new Color(.95f,.65f,.38f),TextAnchor.MiddleCenter,new Vector2(530,-390),new Vector2(300,35),new Vector2(.5f,.5f));
            for(int i=0;i<towers.Count;i++)
            {
                int x=i%5,y=i/5; Card(content,new Vector2(90+x*190,-260-y*140),new Vector2(58,58),colors[towers[i]%colors.Length]);
                Label(content,"★",23,ink,TextAnchor.MiddleCenter,new Vector2(119+x*190,-289-y*140),new Vector2(58,58),new Vector2(.5f,.5f));
            }
            Label(content,"CORE  "+baseHp+" HP",20,ink,TextAnchor.MiddleLeft,new Vector2(1120,-145),new Vector2(350,36));
            battleStatus=Label(content,"WAVE  "+(data.wave+1)+"\nENEMIES  "+enemies.Count+"\nDEPLOYED  "+towers.Count+"/10",19,muted,TextAnchor.UpperLeft,new Vector2(1120,-205),new Vector2(350,130));
            Btn(content,"DEPLOY SELECTED",new Vector2(1120,-370),new Vector2(350,54),Deploy);
            Btn(content,waveRunning?"WAVE IN PROGRESS":"START WAVE",new Vector2(1120,-438),new Vector2(350,54),StartWave,new Color(.25f,.55f,.38f));
            Btn(content,"UPGRADE LAST UNIT",new Vector2(1120,-506),new Vector2(350,48),Upgrade,new Color(.3f,.37f,.58f));
            Btn(content,"SELL LAST UNIT  +35G",new Vector2(1120,-566),new Vector2(350,44),Sell,new Color(.52f,.29f,.29f));
            Label(content,"Choose units in Backpack first. Deploy up to 10 fighters.",15,muted,TextAnchor.MiddleLeft,new Vector2(12,-610),new Vector2(1000,30));
            FinishPage();
        }
        private void Deploy()
        {
            if(selected<0||selected>=data.units.Count) { selected=0; }
            if(data.units.Count==0) { ShowPopup("No fighters","Summon a fighter before deploying."); return; }
            if(towers.Count>=10) { ShowPopup("Squad full","You can deploy up to 10 fighters."); return; }
            towers.Add(Math.Max(0,Array.IndexOf(ids,data.units[selected].id))); ShowBattle();
        }
        private void StartWave()
        {
            if(waveRunning) return;
            if(towers.Count==0) { ShowPopup("Deploy first","Place at least one fighter before starting a wave."); return; }
            waveRunning=true; enemyCount=5+data.wave*2; enemies.Clear(); enemyClock=0; battleClock=0; ShowBattle();
        }
        private void Upgrade()
        {
            if(towers.Count==0) return;
            int cost=80+data.wave*10;
            if(data.gold<cost) { ShowPopup("Not enough gold","Upgrade cost: "+cost); return; }
            data.gold-=cost; Save(); ShowPopup("UPGRADE","Your last deployed fighter gained a power tier."); ShowBattle();
        }
        private void Sell()
        {
            if(towers.Count==0) return;
            towers.RemoveAt(towers.Count-1); data.gold+=35; Save(); ShowBattle();
        }
        private void Update()
        {
            if(page!="Battle"||!waveRunning) return;
            float dt=Time.deltaTime; battleClock+=dt; enemyClock+=dt; attackClock+=dt;
            if(enemyCount>0&&enemyClock>=1.15f) { enemyClock=0; enemies.Add(0); enemyCount--; }
            for(int i=enemies.Count-1;i>=0;i--) { enemies[i]+=dt*(.055f+data.wave*.002f); if(enemies[i]>=1) { enemies.RemoveAt(i); baseHp-=10; } }
            if(attackClock>=.7f&&towers.Count>0) { attackClock=0; int kills=Math.Min(enemies.Count,Math.Max(1,towers.Count/2)); for(int k=0;k<kills;k++) enemies.RemoveAt(0); data.gold+=kills*12; }
            if(baseHp<=0) { baseHp=100; waveRunning=false; ShowPopup("CORE DESTROYED","The defense was overwhelmed. Try a stronger squad."); ShowBattle(); return; }
            if(enemyCount==0&&enemies.Count==0) { waveRunning=false; data.wave++; data.wins++; data.gold+=100+data.wave*15; Save(); ShowPopup("WAVE CLEARED","Victory! Gold reward added to your account."); ShowBattle(); }
            if(battleStatus!=null) battleStatus.text="WAVE  "+(data.wave+1)+"\\nENEMIES  "+enemies.Count+"\\nDEPLOYED  "+towers.Count+"/10\\nCORE  "+baseHp+" HP";
        }
        private void ShowPopup(string title,string message)
        {
            var shade=Card(root,new Vector2(0,0),new Vector2(2000,1200),new Color(0,0,0,.72f)); shade.rectTransform.anchorMin=Vector2.zero; shade.rectTransform.anchorMax=Vector2.one; shade.rectTransform.offsetMin=Vector2.zero; shade.rectTransform.offsetMax=Vector2.zero;
            var box=Card(shade.transform,new Vector2(0,0),new Vector2(560,300),new Color(.10f,.13f,.21f)); box.rectTransform.anchorMin=box.rectTransform.anchorMax=new Vector2(.5f,.5f); box.rectTransform.pivot=new Vector2(.5f,.5f); box.rectTransform.anchoredPosition=Vector2.zero;
            Label(box.transform,title,27,ink,TextAnchor.MiddleCenter,new Vector2(0,100),new Vector2(500,50),new Vector2(.5f,.5f));
            Label(box.transform,message,19,muted,TextAnchor.MiddleCenter,new Vector2(0,20),new Vector2(480,90),new Vector2(.5f,.5f));
            Btn(box.transform,"CONTINUE",new Vector2(0,-95),new Vector2(190,48),()=>Destroy(shade.gameObject),new Color(.27f,.4f,.68f)).GetComponent<RectTransform>().anchorMin=new Vector2(.5f,.5f);
        }
    }
}
