static char tasks[5][10][78];
static int counts[5],firstTask;
static bool activity;
static void readTasks(int id,char **fields,int n){
 if(id<0||id>4)return;
 counts[id]=min(n,10);
 for(int k=0;k<counts[id];k++)strlcpy(tasks[id][k],fields[k],78);
 if(id==picked&&firstTask>=counts[id])firstTask=0;
}
static void startPeek(){
 peek=true;activity=!counts[picked];offsetTrail=firstTask=0;
 for(int k=0;k<counts[picked];k++)if(tasks[picked][k][0]=='A'){firstTask=k/3*3;break;}
}
static void listTasks(){
 int n=counts[picked];char label[32];
 sprintf(label,"Tasks   %d / %d",firstTask/3+1,(n+2)/3);
 text(f13,label,63,37,colors[picked]);
 for(int i=0;i<3&&i+firstTask<n;i++){
  const char *s=tasks[picked][firstTask+i];int y=63+54*i;
  char st=*s++;uint32_t c=st=='D'?MINT:st=='A'?colors[picked]:MUTED;
  if(st=='A')box(9,y-3,222,51,13,colors[picked],.22f);
  if(st=='D'){line(18,y+14,23,y+19,c,3);line(23,y+19,31,y+9,c,3);}
  else {box(18,y+8,13,13,7,c);if(st!='A')box(20,y+10,9,9,5,INK);}
  int len=strlen(s),k=len;
  while(k>1&&tw(f15,s,k)>178)k--;
  if(k<len){int cut=k;while(cut>0&&s[cut]!=' ')cut--;if(cut)k=cut;}
  text(f15,s,40,y+1,WHITE,0,1,182,k);
  s+=k;while(*s==' ')s++;
  if(*s)text(f15,s,40,y+21,WHITE,0,.9f,182);
 }
}
