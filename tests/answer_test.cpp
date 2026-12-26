// Desktop simulator: same interface code, scripted fingers, dirty-rectangle check.
// Usage: sim out.raw  (writes RGB565 frames at 30 fps and named stills)
#include <time.h>
#include <deque>
#include <string>
#include <vector>
static uint32_t T = 1000; static time_t EPOCH = 1766713130;
static time_t sim_time() { return EPOCH + T / 1000; }
#define time(x) sim_time()
#include "face.cpp"
__thread HaloBand hb;
static int d0[15], d1[15];
void halo_damage(int x0,int y0,int x1,int y1){x0=max(x0,0);y0=max(y0,0);x1=min(x1,239);y1=min(y1,239);if(x0>x1||y0>y1)return;for(int b=y0/16;b<=y1/16;b++)d0[b]=min(d0[b],x0),d1[b]=max(d1[b],x1);}
void halo_damage_f(float a,float b,float c,float d){halo_damage(halo_floor(a)-1,halo_floor(b)-1,halo_floor(c)+2,halo_floor(d)+2);}
void halo_damage_all(){halo_damage(0,0,239,239);}
static std::deque<TouchEvent> q; static std::deque<std::string> cq; static std::string last; static int buzz,lightv; static bool rec;
uint32_t board_ms(){return T;}
bool board_touch(TouchEvent*o){if(q.empty()||q.front().ms>T)return false;*o=q.front();q.pop_front();return true;}
void board_state(Board*b){*b={2,80,1};}
void board_buzz(int){buzz++;} void board_light(int l){lightv=l;}
bool board_voice_start(){rec=true;return true;} void board_voice_stop(bool){rec=false;}
static float G3[3]={0,0,1};bool board_motion(float*g){memcpy(g,G3,12);return true;}
int board_voice_level(){return rec?(int)(110+100*sinf(T*.011f)*sinf(T*.0031f)):0;}
void send_band(int,int,int,int,uint16_t*){} void did_draw(){}
int board_take_command(char*b,int){if(cq.empty())return 0;strcpy(b,cq.front().c_str());cq.pop_front();return strlen(b);}
void board_reply(const char*t){last=t;}
static uint16_t fb[240*240], full[240*240];
static FILE*out; static int nf,bad; static long area;
static void render(uint16_t*dst,bool every){for(int b=0;b<15;b++){int a=every?0:d0[b],z=every?239:d1[b];if(a>z)continue;uint16_t buf[3840]={};int w=z-a+1;hb={buf,b*16,16,a,z,a,w};if(w>=120){int m=a+w/2;hb.x1=m-1;paint_screen();hb={buf,b*16,16,m,z,a,w};}paint_screen();for(int r=0;r<16;r++)memcpy(dst+(b*16+r)*240+a,buf+r*w,w*2);if(!every)area+=w*16;}}
static void step(int ms){for(int t=0;t<ms;t+=17){T+=17-(nf%3==0);for(int b=0;b<15;b++)d0[b]=999,d1[b]=-1;update_screen(1/60.f);render(fb,false);render(full,true);if(memcmp(fb,full,sizeof fb)){if(!bad++){int i=0;while(fb[i]==full[i])i++;fprintf(stderr,"STALE at t=%u x=%d y=%d over=%d mode=%d\n",T,i%240,i/240,over,edge_mode);}}
 if(nf++%2==0&&out)fwrite(fb,2,57600,out);}}
static void still(const char*n){char p[99];sprintf(p,"shots/%s.raw",n);FILE*f=fopen(p,"wb");fwrite(fb,2,57600,f);fclose(f);}
static void tap(int x,int y){q.push_back({0,(int16_t)x,(int16_t)y,T+1});q.push_back({2,(int16_t)x,(int16_t)y,T+80});step(120);}
static void swipe(int x0,int y0,int x1,int y1,int ms=170){int n=ms/11;for(int i=0;i<=n;i++){float p=(float)i/n;q.push_back({(uint8_t)(i?1:0),(int16_t)(x0+(x1-x0)*p),(int16_t)(y0+(y1-y0)*p),T+1+i*11});}q.push_back({2,(int16_t)x1,(int16_t)y1,T+ms+12});step(ms+20);}
static void say(std::string s){cq.push_back(s);}
#define EXPECT(x) do{if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
void board_chirp(int){}
void press(int n,int hold=80){
 while(n--){q.push_back({3,0,0,T+1});step(hold);q.push_back({4,0,0,T+1});step(105);}
 step(360);
}
int main(){
 G3[2]=-1;step(300);say("R0\t1\ta\tA\tffffff\t0\tb\tB\tffffff\t1");step(140);
 say("Q203\tB\tSample question?");step(2300);EXPECT(questionOpen());
 tap(120,190);EXPECT(cur.ans<0);
 q.push_back({0,120,92,T+1});step(1400);EXPECT(rec&&replyId==203&&recipient==1);
 q.push_back({2,120,92,T+1});step(100);EXPECT(!rec&&voice.st==2);
 say("?");step(40);EXPECT(last.find("\"reply_id\":203")!=std::string::npos);
 say("C"+std::to_string(voice.t)+"\t1\tTest");step(6000);
 say("Q204\tA\tAnother sample question?\tYes\tNo");step(2300);EXPECT(questionOpen());press(1,1500);EXPECT(replyId==204&&recipient==0&&voice.st==2);
 printf("PASS hold, side button, destination, question IDs\n");
}
