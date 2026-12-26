#include "fur.inc"
#include "felt.inc"
static int groupNo,wanted,groups=1,numBots=0,shape[]={0,1,2,3,4},selectAfter=-1;
static char keys[5][70],voiceKey[70];
static char names[5][40]={"Idea Agent","X","Prototype Builder","Design Critic","Chief of Staff"};
static uint32_t colors[]={0xd6b98c,0x8b5cf6,0xf08a24,0x5d67ee,0xe8483f};
static const int px[]={40,84,129,162,199},py[]={203,178,205,151,204};
static int picked=-1,recipient=4,offsetTrail,peekTab;
static bool peek,settings,sounds=true,haptics=true,autoSleep=true,sleeping;
static uint32_t pickedAt,powerUntil;
static char trail[5][10][34],chatBuf[5][420];
static int botId(const char *s){for(int i=0;i<numBots;i++)if(!strcmp(s,names[i]))return i;return -1;}

static bool chiefEyes;
static uint32_t askUntil, arrivalAt;
static bool arriving;
static int arrivalId;
static bool appArrival(){return asks && askUntil && (int32_t)(askUntil-now)>4800;}

static int chiefIndex(){
 for(int i=0;i<numBots;i++)if(!strcmp(keys[i],"chief"))return i;
 return -1;
}
static HaloSpring tiltX={},tiltY={};
static const auto tiltK=halo_spring(.39f,.72f);
static float lean(float g){return copysignf(constrain((fabsf(g)-.045f)*1.45f,0.f,1.f),g);}
// Keep the four teammates pinned. The center belongs to Chief by identity.
static int homeSlot(int i){
 int chief=chiefIndex();
 if(chief<0||numBots!=5)return i;
 return i==chief?4:i==4?chief:i;
}
static int restX(int i){
 if(i==chiefIndex())return 120;
 return numBots==5?px[homeSlot(i)]:120+(i-(numBots-1)*.5f)*56;
}
static int restY(int i){
 if(i==chiefIndex())return numBots==1?123:98;
 return numBots==1?123:numBots==5?py[homeSlot(i)]:190-(i%2)*55;
}
#include "gravity.inc"
static int defaultBot(){int c=chiefIndex();return c>=0?c:min(4,numBots-1);}
static bool chiefBusy(int i){
 if(i<0)return false;
 for(int k=0;k<njobs;k++)if(jobs[k].st==1&&!strcmp(names[i],jobs[k].who))return true;
 return false;
}
static void chiefFace(int i){
 bool online=board.link==2, busy=online&&chiefBusy(i), waiting=online&&asks&&!strcmp(asker,names[i]);
 float dx=tiltX.x*13+(busy?10*sinf(now*.005f):0),dy=tiltY.x*12;
 float h=waiting?84:busy?72+4*sinf(now*.01f):online?13+2*sinf(now*.0025f):7;
 uint32_t color=!online?MUTED:waiting?PEACH:busy?MINT:WHITE;
 for(int side=-1;side<=1;side+=2)box(96+side*44+dx,120+dy-h/2,48,h,min(24.f,h/2),color);
}
static void rememberJob(const Job& j){
 int i=botId(j.who);
 if(i<0||!j.what[0]||!strcmp(trail[i][0],j.what))return;
 memmove(trail[i]+1,trail[i],9*34);strlcpy(trail[i][0],j.what,34);
}
static void plush(int i,int x,int y,int d,bool awake,bool grin=false,float pct=1,float roll=0){
 float cs=cosf(roll),sn=sinf(roll);
 int midX=x+ox,midY=y+oy,half=(d+1)/2+int(fabsf(sn)*d*.4f);
 int l=midX-half,t=midY-half;
 if(!halo_hits(l,t,l+2*half,t+2*half))return;
 uint32_t c=colors[i];
 int r=c>>16,g=c>>8&255,b=c&255;
 int sx=int(cs*8388608/d),sy=int(sn*8388608/d);
 for(int v=max(t,hb.y);v<min(t+2*half,hb.y+hb.rows);v++){
  auto src=fur[shape[i]];auto dest=halo_row(v);
  int lum=(!awake?196:v-midY+d/2<d*(1-pct)?112:256)*oa;
  int start=max(l,hb.x0),X=4194304+(start-midX)*sx+(v-midY)*sy,Y=4194304+(v-midY)*sx-(start-midX)*sy;
  for(int u=start;u<=min(l+2*half-1,hb.x1);u++,X+=sx,Y-=sy){
   if((unsigned)(X|Y)>=8388608u)continue;
   int a=src[(Y>>16)*128+(X>>16)];if(a<16)continue;
   int k=36+26*(a&15);
   halo_blend(dest+u,min(31,r*k>>11),min(63,g*k>>10),min(31,b*k>>11),((a>>4)*17+1)*lum>>8);
  }
 }
 float s=d*.01f;
 for(int side=-1;side<=1;side+=2){
  float cx=x+side*14*s+(awake?(3*sinf(now*.002f)+tiltX.x*5)*s:0),cy=y+(shape[i]==2?5:1)*s+tiltY.x*s*4;
  cy+=side*14*s*sn;
  if(grin){line(cx-6*s,cy,cx,cy-5*s,0xfff2db,5*s);line(cx,cy-5*s,cx+6*s,cy,0xfff2db,5*s);}
  else if(!awake||eye_open<.22f)box(cx-6*s,cy,12*s,max(2.f,2.5f*s),2,0xfff2db,.9f);
  else {
   int w=max(5,int(18*s)),h=max(4,int(26*s*eye_open));
   int left=ox+int(cx)-w/2,top=oy+int(cy)-h/2;
   for(int v=max(top,hb.y);v<min(top+h,hb.y+hb.rows);v++){
    auto dst=halo_row(v);auto row=felt+48*((v-top)*80/h);
    for(int u=max(left,hb.x0);u<=min(left+w-1,hb.x1);u++){
     int f=row[(u-left)*48/w],c=f&255;
     halo_blend(dst+u,c>>3,c*61>>8,c*28>>8,(f>>8)*oa);
    }
   }
  }
 }
}
static void drawArrival(){
 int i=botId(arriving?inbox[0].from:asker);
 float age=arriving?float(now-arrivalAt):6500.f-(askUntil-now);
 float t=halo_clamp01(age/340.f),p=1-powf(1-t,3.f);
 int x=324-124*p+6*sinf(age*.013f),y=139+4*sinf(age*.009f);
 if(i>=0)plush(i,x,y,164,true);
 else {box(x-59,y-52,118,104,50,PANEL);for(int j=-1;j<=1;j+=2)box(x-26+j*21,y-15,15,30,7,WHITE);}
 int cx=x-82,cy=y-64;
 char count[12];sprintf(count,"%d",min(99,pending()+asks));
 for(int y=max(cy-26,hb.y);y<min(cy+26,hb.y+hb.rows);y++){
  auto row=fur[13]+128*((y-cy+26)*128/52);
  for(int x=max(cx-26,hb.x0);x<=min(cx+25,hb.x1);x++){
   int a=row[(x-cx+26)*128/52],k=min(255,135+12*(a&15));
   halo_blend(halo_row(y)+x,k>>3,k>>2,k>>3,(a>>4)*17);
  }
 }
 text(f19,count,cx,cy-12,INK,1);
}
#include "tasks.inc"
static int pileHit(int x,int y){
 if((int32_t)(powerUntil-now)>0)return 77;
 if(settings)return y<46?84:y<85?80:y<122?81:y<159?82:y<196?87:83;
 if(peek)return y<52?76:0;
 if(chiefEyes)return abs(x-120)<92&&abs(y-120)<72?70+chiefIndex():79;
 if(picked<0&&chiefIndex()>=0&&x>=104&&x<=156&&y<40)return 78;
 if(x>156&&y<40&&home.need)return 10;
 if(x<104&&y<40)return 11;
 if(picked>=0)return abs(x-120)<78&&abs(y-124)<84?75:76;
 int d=2304,k=0;
 for(int i=0;i<numBots;i++){int a=x-botX(i),b=y-botY(i);if(a*a+b*b<d)d=a*a+b*b,k=70+i;}
 return k;
}
static void draw_home(){
 if((int32_t)(powerUntil-now)>0){
  char s[20]="?";if(board.battery>=0)sprintf(s,"%d%%",board.battery);
  text(f56,s,120,69,WHITE,1);
  box(40,145,160,10,5,PANEL);if(board.battery>0)box(40,145,max(6,board.battery*16/10),10,5,MINT);
  text(f19,board.charging?"Charging":board.usb?"USB power":"On battery",120,173,MINT,1);
  return;
 }
 if(settings){
  text(f19,"Settings",19,14,WHITE);text(f19,"x",208,14,MUTED,1);
  char battery[32]="Battery";if(board.battery>=0)sprintf(battery,"Battery   %d%%",board.battery);
  const char *titles[]={"Voice & sound","Vibration","24-hour clock","Auto sleep",battery};
  bool on[]={sounds,haptics,h24,autoSleep};
  for(int i=0;i<5;i++){
   int y=48+i*37;
   box(12,y,216,33,12,PANEL);text(f15,titles[i],24,y+7,WHITE);
   if(i<4){box(176,y+6,39,21,10,on[i]?MINT:MUTED);box(179+17*on[i],y+9,15,15,7,INK);}
   else text(f15,board.charging?"Charging":board.usb?"USB":">",214,y+7,MINT,2);
  }
  return;
 }
 if(peek&&picked>=0){
  plush(picked,30,27,40,true);
  text(f19,names[picked],56,7,WHITE,0,1,150);
  text(f15,"x",218,12,MUTED,1);
  const char *tabName = peekTab==0 ? "Chat" : peekTab==1 ? "Tasks" : "Activity";
  text(f13,tabName,56,31,colors[picked]);
  if(peekTab==0){
   if(chatBuf[picked][0])mdDrawStr(chatBuf[picked],colors[picked],54,234,1.f,false);
   else text(f15,"No messages yet",120,126,MUTED,1);
   return;
  }
  if(peekTab==1&&counts[picked]){listTasks();return;}
  if(peekTab==1){text(f15,"No tasks",120,126,MUTED,1);return;}
  if(!trail[picked][0][0])text(f15,"No recent activity",120,126,MUTED,1);
  for(int j=0;j<5;j++){
   int k=offsetTrail+j,y=68+j*32;if(!trail[picked][k][0])break;
   if(j)line(27,y-21,27,y+9,PANEL2,2);
   box(22,y+5,11,11,5,colors[picked]);
   text(f15,trail[picked][k],46,y, k?MUTED:WHITE,0,1,185);
  }
  return;
 }
 int chief=chiefIndex();
 if(chiefEyes&&chief>=0){chiefFace(chief);return;}
 if(chief>=0&&picked<0){
  for(int x=109;x<=123;x+=14)box(x,15,8,16,4,chiefBusy(chief)?MINT:WHITE);
 }
 if(groups>1){char pg[32];snprintf(pg,sizeof pg,"%d/%d",groupNo+1,groups);text(f13,pg,chief>=0?82:120,16,MUTED,1);}
 text(f15,clk,18,14,WHITE,0,.84f);
 if(home.need){char s[12];sprintf(s,"%d",min(99,home.need));box(181,7,43,34,17,WHITE);text(f19,s,202,12,INK,1);}
 int requesting=first_pending()>=0?botId(inbox[first_pending()].from):botId(asker);
 if(picked>=0){
  float p=halo_clamp01((now-pickedAt)/260.f);p=1-(1-p)*(1-p)*(1-p);
  plush(picked,botX(picked)+(120-botX(picked))*p,botY(picked)+(124-botY(picked))*p+3*sinf(now*.004f),72+100*p,true,now-pickedAt<425);
  return;
 }
 int leader=chiefIndex();
 for(int pass=0;pass<2;pass++)for(int i=0;i<numBots;i++){
  bool center=i==leader;
  if(pass!=int(center))continue;
  Job *j=nullptr;for(int k=0;k<njobs;k++)if(!strcmp(names[i],jobs[k].who))j=jobs+k;
  bool ask=home.need&&requesting==i,active=ask||(j&&j->st),shake=(int32_t)(dizzy_until-now)>0;
  int d=center?101:75;
  plush(i,botX(i),botY(i),d,center||active||shake||(int32_t)(curious_until-now)>0,
        shake||(j&&j->st==2),j&&j->st==1&&j->pct>=0?j->pct:1,toys[i].roll);
 }
}
