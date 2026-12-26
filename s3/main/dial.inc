// Only the physical key task generates events 3 and 4.
static bool dialDown,dialRecording;
static int clicks;
static uint32_t downAt,upAt;
static void cycleBot(int dir){
 if(!numBots)return;
 int next=picked+dir;
 if(groups>1&&(next<0||next>=numBots)){
   wanted=(groupNo+groups+dir)%groups; selectAfter=dir>0?0:4;
 }else picked=(next+numBots)%numBots;
}
static void switchView(int n){
 if(voice.st==1)return;
 wake();fin={};pressed.target=0;
 if(over)close_sheet();
 pager.target=HOME;peek=false;powerUntil=0;offsetTrail=0;
 chiefEyes=false;settings=n==3;
 if(n==1)cycleBot(1);else {picked=-1;selectAfter=-1;wanted=groupNo;}
 pickedAt=now;paint_all=true;board_buzz(1);
 if(picked>=0)board_chirp(picked);
}
static void keyEvent(const TouchEvent &e){
 wake();
 if(e.kind==3){
  if(dialDown||voice.st==1||fin.down)return;
  dialDown=true;downAt=e.ms;
 }else if(dialDown){
  dialDown=false;
  if(dialRecording){
   if(voice.st==1)voice_end(true);
   dialRecording=false;clicks=0;
  }else{
   upAt=e.ms;
   if(++clicks==3){switchView(3);clicks=0;}
  }
 }
}
static void dialTick(){
 if(!dialDown&&clicks&&now-upAt>=320){switchView(clicks);clicks=0;}
 if(dialDown&&!dialRecording&&now-downAt>=440){
  clicks=0;dialRecording=true;
  replyId=questionOpen()?cur.id:0;
  int target=questionOpen()?botId(cur.from):chiefEyes?chiefIndex():picked>=0?picked:defaultBot();if(target<0||!keys[target][0])return;
  settings=peek=false;powerUntil=0;pager.target=HOME;
  caption={};voice={};voice.t=now;
  voice.st=board_voice_start()?1:4;
  if(voice.st==1){recipient=target;strlcpy(voiceKey,keys[target],sizeof voiceKey);}
  open_sheet(O_VOICE);
  if(voice.st==4)close_at=now+1800;
  board_buzz(1);paint_all=true;
 }
}
