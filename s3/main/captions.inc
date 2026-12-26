static struct {
 char words[961];
 int starts[100],ends[100],lines,len,base;
 uint32_t at;
 bool final,failed;
} caption;
static void setCaption(const char *s,int mode){
 if(voice.st!=1&&voice.st!=2)return;
 if(caption.final||over!=O_VOICE||sheet.target<=0)return;
 int common=0;
 while(s[common]&&caption.words[common]==s[common])common++;
 strlcpy(caption.words,s,sizeof caption.words);
 caption.len=strlen(caption.words);caption.at=now;
 caption.final=mode!=0;caption.failed=mode==2;caption.lines=0;
 caption.base=common;
 int a=0;
 while(a<caption.len&&caption.lines<100){
  int j=a,space=a,width=0;
  for(;j<caption.len;j++){
   width+=f19.w[glyph(f19,s[j])];if(width>206)break;
   if(s[j]==' ')space=j;
  }
  if(j<caption.len&&space>a)j=space;
  caption.starts[caption.lines]=a;caption.ends[caption.lines++]=j;
  a=j;while(s[a]==' ')a++;
 }
 if(caption.final)close_at=now+4700+(caption.len-common)*32;
}
static uint32_t voice_color(){return 0x060708;}
static void draw_voice(){
 const bool listening=voice.st==1,waiting=voice.st==2&&!caption.final;
 uint32_t c=voice.cancel||caption.failed?PEACH:caption.final?MINT:colors[recipient];
 plush(recipient,32,30,45,true,caption.final&&!caption.failed);
 text(f15,names[recipient],60,20,WHITE,0,1,164);
 if(!caption.lines){
  const char *s=voice.st==3?"Too short":voice.st==4?"Mic unavailable":voice.cancel?"Release to cancel":listening?"Listening":"Transcribing";
  text(f19,s,120,100,WHITE,1);
  if(listening||waiting)for(int i=0;i<3;i++)box(104+i*13,137+3*sinf(now*.009f-i),6,6,3,c);
 }else{
  int count=min(caption.len,caption.base+1+int((now-caption.at)/(caption.final?32:19)));
  int end=0;while(end+1<caption.lines&&caption.starts[end+1]<count)end++;
  int start=max(0,end-4);
  for(int i=start;i<=end;i++){
   int a=caption.starts[i],n=min(count,caption.ends[i])-a,y=58+27*(i-start);
   text(f19,caption.words+a,17,y,i==end?WHITE:0xc6c9ce,0,1,210,n);
   if(i==end&&(!caption.final||count<caption.len))box(20+tw(f19,caption.words+a,n),y+3,2,18,1,c);
  }
 }
 if(voice.cancel)text(f15,"Release to cancel",120,202,PEACH,1);
 else if(listening){
  for(int i=0;i<36;i++){float h=min(26.f,3+voice.lv[i]*.11f);box(30+i*5,211-h/2,3,h,1.5f,c);}
 }else if(waiting){box(18,211,204,3,1,PANEL);box(104+83*sinf(now*.004f),211,32,3,1,c);}
 else if(caption.final)text(f15,caption.failed?"Not sent":replyId?"Answered":"Queued",120,201,c,1);
}
