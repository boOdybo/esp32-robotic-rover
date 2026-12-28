// =====================================================
// SMART ROBOT - ESP32  v2
// Modes: Manual / Auto / Voice
// WiFi Web UI + Bluetooth Serial
// PARTITION: Tools > Partition Scheme > Huge APP (3MB No OTA)
// =====================================================
#include <WiFi.h>
#include <WebServer.h>
#include <BluetoothSerial.h>

// ─── WiFi AP ──────────────────────────────────────
const char* AP_SSID = "Prototype-Demo";
const char* AP_PASS = "ChangeThisDemoPassword";

// ─── Pins ─────────────────────────────────────────
#define FRONT_TRIG 5
#define FRONT_ECHO 18
#define RIGHT_TRIG 19
#define RIGHT_ECHO 21
#define LEFT_TRIG  22
#define LEFT_ECHO  23
#define IN1 13
#define IN2 14
#define IN3 26
#define IN4 27

// ─── Tuning ───────────────────────────────────────
const int SAFE_DIST    = 20;   // cm
const int MIN_MOVE_MS  = 1500;
const int STOP_GAP_MS  = 500;

// ─── State ────────────────────────────────────────
enum Mode  { MANUAL=0, AUTO=1, VOICE=2 };
enum MState{ STOP=0,FWD=1,BWD=2,RGHT=3,LFT=4 };

Mode   mode  = MANUAL;
MState mstate= STOP;
unsigned long lastChg=0, lastSens=0;
long dF=400,dR=400,dL=400;

// Map: ring buffer of visited cells
struct Cell{int8_t x;int8_t y;};
Cell cells[60];
uint8_t cellCnt=0;
int8_t rx=0,ry=0;
int16_t rdir=0;

WebServer srv(80);
BluetoothSerial BT;

// ─── Ultrasonic ───────────────────────────────────
long readDist(int trig,int echo){
  digitalWrite(trig,LOW); delayMicroseconds(4);
  digitalWrite(trig,HIGH); delayMicroseconds(10);
  digitalWrite(trig,LOW);
  long t=pulseIn(echo,HIGH,25000);
  return t?t*0.017:400;
}

// ─── Motors (active-low relays) ───────────────────
void mStop() {
  digitalWrite(IN1,HIGH);digitalWrite(IN2,HIGH);
  digitalWrite(IN3,HIGH);digitalWrite(IN4,HIGH);
  mstate=STOP;
}
void mFwd() {
  digitalWrite(IN1,LOW);digitalWrite(IN2,HIGH);
  digitalWrite(IN3,LOW);digitalWrite(IN4,HIGH);
  mstate=FWD;
}
void mBwd() {
  digitalWrite(IN1,HIGH);digitalWrite(IN2,LOW);
  digitalWrite(IN3,HIGH);digitalWrite(IN4,LOW);
  mstate=BWD;
}
void mRight() {
  digitalWrite(IN1,LOW);digitalWrite(IN2,HIGH);
  digitalWrite(IN3,HIGH);digitalWrite(IN4,HIGH);
  mstate=RGHT;
}
void mLeft() {
  digitalWrite(IN1,HIGH);digitalWrite(IN2,HIGH);
  digitalWrite(IN3,LOW);digitalWrite(IN4,HIGH);
  mstate=LFT;
}

bool canChg(){ return millis()-lastChg>MIN_MOVE_MS; }

void safeDo(MState ns){
  if(ns==mstate||!canChg())return;
  mStop(); delay(STOP_GAP_MS);
  switch(ns){
    case FWD:mFwd();break;case BWD:mBwd();break;
    case RGHT:mRight();break;case LFT:mLeft();break;
    default:mStop();
  }
  lastChg=millis();
}

// ─── Map ──────────────────────────────────────────
void mapStep(){
  if(cellCnt<60) cells[cellCnt++]={rx,ry};
  else{ memmove(cells,cells+1,59*sizeof(Cell)); cells[59]={rx,ry}; }
  if(mstate==FWD){
    if(rdir==0)ry--; else if(rdir==90)rx++;
    else if(rdir==180)ry++; else rx--;
  }
  if(mstate==RGHT)rdir=(rdir+90)%360;
  if(mstate==LFT) rdir=(rdir+270)%360;
}

// ─── Auto Avoidance (Bug-style) ───────────────────
void autoStep(){
  if(dF>SAFE_DIST){ safeDo(FWD); return; }
  bool oR=dR>SAFE_DIST, oL=dL>SAFE_DIST;
  if(!oR&&!oL){
    if(canChg()){ mStop();delay(300);mBwd();delay(500);mStop();lastChg=millis(); }
    return;
  }
  if(oR&&oL) safeDo(dR>=dL?RGHT:LFT);
  else safeDo(oR?RGHT:LFT);
}

// ─── Voice Parser ─────────────────────────────────
void parseVoice(String s){
  s.toLowerCase(); s.trim();
  if(s.indexOf("forward")>=0||s.indexOf("امام")>=0)  safeDo(FWD);
  else if(s.indexOf("back")>=0||s.indexOf("خلف")>=0) safeDo(BWD);
  else if(s.indexOf("right")>=0||s.indexOf("يمين")>=0)safeDo(RGHT);
  else if(s.indexOf("left")>=0||s.indexOf("يسار")>=0) safeDo(LFT);
  else if(s.indexOf("stop")>=0||s.indexOf("قف")>=0)   mStop();
  else if(s.indexOf("auto")>=0||s.indexOf("تلقائي")>=0){mode=AUTO;}
  else if(s.indexOf("manual")>=0||s.indexOf("يدوي")>=0){mode=MANUAL;mStop();}
}

// ─── Bluetooth ────────────────────────────────────
void handleBT(){
  if(!BT.available())return;
  String msg=BT.readStringUntil('\n'); msg.trim();
  if(msg=="F")safeDo(FWD); else if(msg=="B")safeDo(BWD);
  else if(msg=="R")safeDo(RGHT); else if(msg=="L")safeDo(LFT);
  else if(msg=="S")mStop();
  else if(msg=="M0"){mode=MANUAL;mStop();}
  else if(msg=="M1")mode=AUTO;
  else if(msg=="M2")mode=VOICE;
  else if(msg.startsWith("V:"))parseVoice(msg.substring(2));
  BT.println("D:"+String(dF)+","+String(dR)+","+String(dL)+
             ","+String(mode)+","+String(mstate));
}

// ─── Web Handlers ─────────────────────────────────
void cors(){ srv.sendHeader("Access-Control-Allow-Origin","*"); }

void hStatus(){
  cors();
  srv.send(200,"application/json",
    "{\"F\":"+String(dF)+",\"R\":"+String(dR)+",\"L\":"+String(dL)+
    ",\"mode\":"+String(mode)+",\"state\":"+String(mstate)+
    ",\"mapX\":"+String(rx)+",\"mapY\":"+String(ry)+",\"mapDir\":"+String(rdir)+"}");
}

void hMap(){
  cors();
  String j="[";
  for(int i=0;i<cellCnt;i++){
    if(i)j+=",";
    j+="{\"x\":"+String(cells[i].x)+",\"y\":"+String(cells[i].y)+"}";
  }
  srv.send(200,"application/json",j+"]");
}

void hCmd(){
  cors();
  if(!srv.hasArg("c")){srv.send(400,"text/plain","err");return;}
  String c=srv.arg("c");
  if(c=="F")safeDo(FWD); else if(c=="B")safeDo(BWD);
  else if(c=="R")safeDo(RGHT); else if(c=="L")safeDo(LFT);
  else if(c=="S")mStop();
  srv.send(200,"text/plain","OK");
}

void hMode(){
  cors();
  if(!srv.hasArg("m")){srv.send(400,"text/plain","err");return;}
  int m=srv.arg("m").toInt();
  if(m>=0&&m<=2){mode=(Mode)m;if(m!=AUTO)mStop();}
  srv.send(200,"text/plain","OK");
}

void hVoice(){
  cors();
  if(!srv.hasArg("v")){srv.send(400,"text/plain","err");return;}
  parseVoice(srv.arg("v"));
  srv.send(200,"text/plain","OK");
}

void hMapReset(){
  cors(); cellCnt=0;rx=0;ry=0;rdir=0;
  srv.send(200,"text/plain","OK");
}

// ─── HTML Page (compact) ──────────────────────────
// ~9.4KB minified inline HTML
const char PAGE[] PROGMEM =
"<!DOCTYPE html><html lang=ar dir=rtl><head><meta charset=UTF-8>"
"<meta name=viewport content=\"width=device-width,initial-scale=1\">"
"<title>Robot</title><style>"
"*{box-sizing:border-box;margin:0;padding:0}"
"body{background:#0f1117;color:#e8eaf6;font-family:sans-serif;padding:10px}"
".hd{display:flex;justify-content:space-between;align-items:center;margin-bottom:10px}"
"h1{font-size:1.1rem;color:#4f8cff}"
".dot{width:8px;height:8px;border-radius:50%;background:#22d3a0}"
".tabs{display:flex;gap:6px;margin-bottom:10px}"
".tab{flex:1;padding:7px;border-radius:10px;border:1px solid #2e3350;background:#1a1d27;color:#7b83b5;font-size:.8rem;cursor:pointer;text-align:center}"
".tab.on{background:#4f8cff;border-color:#4f8cff;color:#fff}"
".box{background:#1a1d27;border:1px solid #2e3350;border-radius:10px;padding:12px;margin-bottom:10px}"
".bars{display:flex;gap:6px;margin-top:8px}"
".bar{flex:1;background:#20243a;border-radius:8px;padding:7px;text-align:center}"
".bar .l{font-size:.68rem;color:#7b83b5;margin-bottom:3px}"
".bar .v{font-size:.95rem;font-weight:700}"
".gn{color:#22d3a0}.yw{color:#f59e0b}.rd{color:#ef4444}"
".dpad{display:grid;grid-template-columns:repeat(3,52px);gap:5px;margin:0 auto 10px;justify-content:center}"
".db{border-radius:10px;border:1px solid #2e3350;background:#20243a;color:#e8eaf6;font-size:1.1rem;cursor:pointer;display:flex;align-items:center;justify-content:center;height:52px}"
".db:active,.db.pr{background:#4f8cff;border-color:#4f8cff}"
".de{background:transparent!important;border:none!important}"
".inp{width:100%;background:#20243a;border:1px solid #2e3350;border-radius:8px;padding:9px;color:#e8eaf6;font-size:.85rem;margin-bottom:7px}"
".inp:focus{outline:none;border-color:#4f8cff}"
".btn{padding:9px 16px;border-radius:9px;border:none;cursor:pointer;font-weight:600;font-size:.82rem}"
".ba{background:#4f8cff;color:#fff;width:100%}.bd{background:#ef4444;color:#fff}"
".sb{background:#1a1d27;border:1px solid #2e3350;border-radius:10px;padding:9px 12px;font-size:.75rem;color:#7b83b5;display:flex;justify-content:space-between;align-items:center}"
".bg{padding:3px 9px;border-radius:6px;font-weight:700;font-size:.72rem}"
".s0{background:#2e3350;color:#7b83b5}.s1{background:#1a3a22;color:#22d3a0}.s3{background:#2e2520;color:#f59e0b}"
"#mc{display:block;margin:0 auto;border-radius:7px;background:#20243a}"
"</style></head><body>"
"<div class=hd><h1>&#129302; Robot</h1>"
"<div style=\"display:flex;align-items:center;gap:7px\">"
"<span id=cl style=\"font-size:.72rem;color:#7b83b5\">&#9679;</span>"
"<div class=dot id=cd></div></div></div>"
"<div class=tabs>"
"<div class=tab id=t0 onclick=sM(0)>&#128379; &#1610;&#1583;&#1608;&#1610;</div>"
"<div class=tab id=t1 onclick=sM(1)>&#129302; &#1578;&#1604;&#1602;&#1575;&#1574;&#1610;</div>"
"<div class=tab id=t2 onclick=sM(2)>&#127897; &#1589;&#1608;&#1578;&#1610;</div>"
"</div>"
"<div class=box>"
"<div style=\"font-size:.73rem;color:#7b83b5;margin-bottom:8px\">&#1575;&#1604;&#1581;&#1587;&#1575;&#1587;&#1575;&#1578;</div>"
"<div style=\"display:flex;justify-content:center\">"
"<svg width=170 height=130 viewBox=\"0 0 170 130\">"
"<rect x=55 y=40 width=60 height=65 rx=8 fill=#20243a stroke=#4f8cff stroke-width=1.5/>"
"<circle cx=74 cy=58 r=5 fill=#4f8cff/>"
"<circle cx=96 cy=58 r=5 fill=#4f8cff/>"
"<path d=\"M72 76 Q85 86 98 76\" fill=none stroke=#22d3a0 stroke-width=2 stroke-linecap=round id=mo/>"
"<line x1=85 y1=40 x2=85 y2=7 stroke=#22d3a0 stroke-width=2 stroke-dasharray=\"4 3\" id=bf/>"
"<polygon points=\"78,11 85,1 92,11\" fill=#22d3a0 id=bft/>"
"<line x1=115 y1=70 x2=153 y2=70 stroke=#22d3a0 stroke-width=2 stroke-dasharray=\"4 3\" id=br/>"
"<polygon points=\"149,64 163,70 149,76\" fill=#22d3a0 id=brt/>"
"<line x1=55 y1=70 x2=17 y2=70 stroke=#22d3a0 stroke-width=2 stroke-dasharray=\"4 3\" id=bl/>"
"<polygon points=\"21,64 7,70 21,76\" fill=#22d3a0 id=blt/>"
"<rect x=42 y=60 width=13 height=26 rx=5 fill=#2e3350/>"
"<rect x=115 y=60 width=13 height=26 rx=5 fill=#2e3350/>"
"</svg></div>"
"<div class=bars>"
"<div class=bar id=Bl><div class=l>&#8592; &#1610;&#1587;&#1575;&#1585;</div><div class=v id=vl>--</div></div>"
"<div class=bar id=Bf><div class=l>&#8593; &#1571;&#1605;&#1575;&#1605;</div><div class=v id=vf>--</div></div>"
"<div class=bar id=Br><div class=l>&#1610;&#1605;&#1610;&#1606; &#8594;</div><div class=v id=vr>--</div></div>"
"</div></div>"
"<div id=p0>"
"<div class=dpad>"
"<div class=de></div>"
"<div class=db id=df onpointerdown=\"c('F')\" onpointerup=\"c('S')\">&#9650;</div>"
"<div class=de></div>"
"<div class=db id=dl onpointerdown=\"c('L')\" onpointerup=\"c('S')\">&#9668;</div>"
"<div class=db id=ds onclick=\"c('S')\" style=\"font-size:.6rem;color:#7b83b5\">&#9209;</div>"
"<div class=db id=dr onpointerdown=\"c('R')\" onpointerup=\"c('S')\">&#9658;</div>"
"<div class=de></div>"
"<div class=db id=db onpointerdown=\"c('B')\" onpointerup=\"c('S')\">&#9660;</div>"
"<div class=de></div>"
"</div></div>"
"<div id=p1 style=display:none class=box>"
"<div style=\"text-align:center;color:#22d3a0;font-size:.88rem\">&#129302; &#1575;&#1604;&#1608;&#1590;&#1593; &#1575;&#1604;&#1578;&#1604;&#1602;&#1575;&#1574;&#1610; &#1605;&#1601;&#1593;&#1617;&#1604;<br>"
"<span style=\"color:#7b83b5;font-size:.78rem\">&#1575;&#1604;&#1585;&#1608;&#1576;&#1608;&#1578; &#1610;&#1578;&#1581;&#1585;&#1603; &#1608;&#1610;&#1578;&#1580;&#1606;&#1576; &#1575;&#1604;&#1593;&#1608;&#1575;&#1574;&#1602;</span></div>"
"</div>"
"<div id=p2 style=display:none class=box>"
"<div style=\"text-align:center;margin-bottom:8px\">"
"<button id=mb onclick=tM() style=\"width:50px;height:50px;border-radius:50%;border:none;background:#22d3a0;color:#fff;font-size:1.3rem;cursor:pointer\">&#127897;</button>"
"</div>"
"<input class=inp id=vi placeholder=\"&#1571;&#1605;&#1575;&#1605; / &#1582;&#1604;&#1601; / &#1610;&#1605;&#1610;&#1606; / &#1610;&#1587;&#1575;&#1585; / &#1602;&#1601;\"/>"
"<button class=\"btn ba\" onclick=sV()>&#1573;&#1585;&#1587;&#1575;&#1604;</button>"
"</div>"
"<div class=box>"
"<div style=\"display:flex;justify-content:space-between;align-items:center;margin-bottom:7px\">"
"<span style=\"font-size:.73rem;color:#7b83b5\">&#128506; &#1575;&#1604;&#1582;&#1585;&#1610;&#1591;&#1577;</span>"
"<button class=\"btn bd\" onclick=cM() style=\"padding:3px 9px;font-size:.7rem\">&#1605;&#1587;&#1581;</button>"
"</div>"
"<canvas id=mc width=260 height=175></canvas>"
"</div>"
"<div class=sb><span id=sm>&#1575;&#1604;&#1608;&#1590;&#1593;: &#1610;&#1583;&#1608;&#1610;</span><span class=\"bg s0\" id=ss>&#1605;&#1578;&#1608;&#1602;&#1601;</span></div>"
"<script>"
"const SD=20,CE=11,OX=130,OY=87;"
"let md=0,tr=[{x:0,y:0}],rx=0,ry=0,rd=0;"
"const mn=['\\u064a\\u062f\\u0648\\u064a','\\u062a\\u0644\\u0642\\u0627\\u0626\\u064a','\\u0635\\u0648\\u062a\\u064a'],"
"sn=['\\u0645\\u062a\\u0648\\u0642\\u0641','\\u0644\\u0644\\u0623\\u0645\\u0627\\u0645','\\u0644\\u0644\\u062e\\u0644\\u0641','\\u064a\\u0645\\u064a\\u0646','\\u064a\\u0633\\u0627\\u0631'],"
"sc=['s0','s1','s1','s3','s3'];"
"function sM(m){"
"md=m;"
"[0,1,2].forEach(i=>{"
"document.getElementById('t'+i).className='tab'+(i==m?' on':'');"
"document.getElementById('p'+i).style.display=i==m?'block':'none';"
"});"
"document.getElementById('sm').textContent='\\u0627\\u0644\\u0648\\u0636\\u0639: '+mn[m];"
"fetch('/mode?m='+m);}"
"function c(x){"
"if(md!=0)return;"
"['df','dl','dr','db'].forEach(v=>document.getElementById(v).classList.remove('pr'));"
"const mp={F:'df',B:'db',L:'dl',R:'dr'};"
"if(mp[x])document.getElementById(mp[x]).classList.add('pr');"
"fetch('/cmd?c='+x);}"
"function sV(){"
"const v=document.getElementById('vi').value.trim();"
"if(!v)return;"
"fetch('/voice?v='+encodeURIComponent(v));"
"document.getElementById('vi').value='';}"
"function cM(){tr=[{x:0,y:0}];rx=0;ry=0;rd=0;dM();fetch('/mapreset');}"
"let rc=false,SR=null;"
"function tM(){"
"const mb=document.getElementById('mb');"
"if(!('webkitSpeechRecognition'in window||'SpeechRecognition'in window)){alert('Use Chrome');return;}"
"if(rc){SR.stop();return;}"
"SR=new(window.SpeechRecognition||window.webkitSpeechRecognition)();"
"SR.lang='ar-SA';"
"SR.onstart=()=>{rc=true;mb.style.background='#ef4444';};"
"SR.onend=()=>{rc=false;mb.style.background='#22d3a0';};"
"SR.onresult=e=>{"
"const t=e.results[0][0].transcript;"
"document.getElementById('vi').value=t;"
"fetch('/voice?v='+encodeURIComponent(t));};"
"SR.start();}"
"function sBar(id,vid,d){"
"const b=document.getElementById(id),v=document.getElementById(vid);"
"if(d>=400){v.textContent='--';v.className='v gn';return;}"
"v.textContent=d+'cm';"
"v.className='v '+(d>SD?'gn':d>10?'yw':'rd');}"
"function sBm(li,ti,blk){"
"const c=blk?'#ef4444':'#22d3a0';"
"document.getElementById(li).setAttribute('stroke',c);"
"document.getElementById(ti).setAttribute('fill',c);}"
"function dM(){"
"const cv=document.getElementById('mc'),ctx=cv.getContext('2d');"
"ctx.clearRect(0,0,260,175);"
"ctx.strokeStyle='#2e3350';ctx.lineWidth=.5;"
"for(let x=0;x<260;x+=CE){ctx.beginPath();ctx.moveTo(x,0);ctx.lineTo(x,175);ctx.stroke();}"
"for(let y=0;y<175;y+=CE){ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(260,y);ctx.stroke();}"
"tr.forEach((c,i)=>{"
"ctx.fillStyle=i==tr.length-1?'#4f8cff44':'#22d3a033';"
"ctx.fillRect(OX+c.x*CE-CE/2,OY+c.y*CE-CE/2,CE,CE);});"
"ctx.save();ctx.translate(OX+rx*CE,OY+ry*CE);ctx.rotate(rd*Math.PI/180);"
"ctx.fillStyle='#4f8cff';ctx.beginPath();ctx.arc(0,0,6,0,Math.PI*2);ctx.fill();"
"ctx.fillStyle='#fff';ctx.beginPath();ctx.moveTo(0,-9);ctx.lineTo(4,0);ctx.lineTo(-4,0);ctx.closePath();ctx.fill();"
"ctx.restore();}"
"function poll(){"
"fetch('/status').then(r=>r.json()).then(d=>{"
"sBar('Bl','vl',d.L);sBar('Bf','vf',d.F);sBar('Br','vr',d.R);"
"sBm('bf','bft',d.F<=SD);sBm('br','brt',d.R<=SD);sBm('bl','blt',d.L<=SD);"
"document.getElementById('mo').setAttribute('d',d.F<=SD?'M72 82 Q85 72 98 82':'M72 76 Q85 86 98 76');"
"const ss=document.getElementById('ss');"
"ss.textContent=sn[d.state]||'--';ss.className='bg '+(sc[d.state]||'s0');"
"document.getElementById('cd').style.background='#22d3a0';"
"if(d.mapX!=null){"
"rx=d.mapX;ry=d.mapY;rd=d.mapDir;"
"fetch('/mapdata').then(r=>r.json()).then(cells=>{"
"tr=cells.length?cells.map(c=>({x:c.x,y:c.y})):[{x:0,y:0}];dM();"
"}).catch(()=>{});}"
"}).catch(()=>{"
"document.getElementById('cd').style.background='#ef4444';});}"
"sM(0);dM();setInterval(poll,600);poll();"
"<\\/script></body></html>";

void hRoot(){ srv.send_P(200,"text/html",PAGE); }

// ─── Setup ────────────────────────────────────────
void setup(){
  Serial.begin(115200);
  pinMode(IN1,OUTPUT);pinMode(IN2,OUTPUT);
  pinMode(IN3,OUTPUT);pinMode(IN4,OUTPUT);
  mStop();
  pinMode(FRONT_TRIG,OUTPUT);pinMode(FRONT_ECHO,INPUT);
  pinMode(RIGHT_TRIG,OUTPUT);pinMode(RIGHT_ECHO,INPUT);
  pinMode(LEFT_TRIG,OUTPUT); pinMode(LEFT_ECHO,INPUT);

  WiFi.softAP(AP_SSID,AP_PASS);
  Serial.print("IP: "); Serial.println(WiFi.softAPIP());

  srv.on("/",       hRoot);
  srv.on("/status", hStatus);
  srv.on("/mapdata",hMap);
  srv.on("/cmd",    hCmd);
  srv.on("/mode",   hMode);
  srv.on("/voice",  hVoice);
  srv.on("/mapreset",hMapReset);
  srv.begin();

  BT.begin("ESP32-Robot");
  Serial.println("Ready");
  delay(500);
}

// ─── Loop ─────────────────────────────────────────
void loop(){
  srv.handleClient();
  handleBT();
  if(millis()-lastSens>150){
    dF=readDist(FRONT_TRIG,FRONT_ECHO);
    dR=readDist(RIGHT_TRIG,RIGHT_ECHO);
    dL=readDist(LEFT_TRIG,LEFT_ECHO);
    lastSens=millis();
    if(mode==AUTO){ autoStep(); mapStep(); }
  }
}
