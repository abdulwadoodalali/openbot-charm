// Screen coordinates in pixels. Filter the projected acceleration, then integrate
// with short steps so even a long display frame cannot tunnel through another bot.
struct Toy {float x,y,vx,vy,r,roll;};
static Toy toys[5];
static int seededBots=-1;
static float gx,gy;
static int botX(int i){return seededBots==numBots?int(toys[i].x+.5f):restX(i);}
static int botY(int i){return seededBots==numBots?int(toys[i].y+.5f):restY(i);}
static void wall(float& p,float& v,float lo,float hi){
 if(p<lo){p=lo;if(v<0)v=v<-85?-v*.25f:0;}
 if(p>hi){p=hi;if(v>0)v=v>85?-v*.25f:0;}
}
static void fall(float dt){
 if(seededBots!=numBots){
  seededBots=numBots;
  for(int i=0;i<numBots;i++)toys[i]={float(restX(i)),float(restY(i)),0,0,i==chiefIndex()?44.f:33.f,0};
 }
 float mag=sqrtf(gx*gx+gy*gy);
 float force=mag<.075f?0:1550.f*min(1.4f,mag-.06f)/mag;
 dt=min(dt,.066f);
 int steps=1+int(dt*140);
 float h=dt/steps;
 for(int n=0;n<steps;n++){
  for(int i=0;i<numBots;i++){
   Toy &a=toys[i];
   float loss=1-h*(force?2.65f:8.f);
   a.vx=(a.vx+gx*force*h)*loss;a.vy=(a.vy+gy*force*h)*loss;
   a.x+=a.vx*h;a.y+=a.vy*h;
   a.roll+=(constrain(a.vx*.0015f,-.38f,.38f)-a.roll)*h*13;
  }
  for(int pass=0;pass<5;pass++){
   for(int i=0;i<numBots;i++)for(int j=i+1;j<numBots;j++){
    Toy &a=toys[i],&b=toys[j];
    float x=b.x-a.x,y=b.y-a.y,d2=x*x+y*y,span=a.r+b.r;
    if(d2>=span*span)continue;
    if(d2<.0001f){x=.01f;y=0;d2=.0001f;}
    float d=sqrtf(d2),nx=x/d,ny=y/d,wa=b.r*b.r/(a.r*a.r+b.r*b.r),wb=1-wa;
    float overlap=(span-d)*.9f;
    a.x-=nx*overlap*wa;a.y-=ny*overlap*wa;b.x+=nx*overlap*wb;b.y+=ny*overlap*wb;
    float v=(b.vx-a.vx)*nx+(b.vy-a.vy)*ny;
    if(v<0){
     float impulse=v*(v<-85?1.2f:1.f);
     a.vx+=nx*impulse*wa;a.vy+=ny*impulse*wa;
     b.vx-=nx*impulse*wb;b.vy-=ny*impulse*wb;
    }
   }
   for(int i=0;i<numBots;i++){
    Toy &a=toys[i];wall(a.x,a.vx,a.r+2,238-a.r);wall(a.y,a.vy,a.r+40,238-a.r);
   }
  }
 }
}
