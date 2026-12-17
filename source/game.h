/* Logica y render portatil (raycaster por software) */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define N 49
static int sx,sy; static uint8_t prop[N][N],sgn[N][N];
#define LEVELS 3
static uint8_t map[N][N];
static float px,py,pa,bob,flick=1;
static int level, frame, step_now, dirty;
static unsigned seed=12345;
static int rnd(int n){ seed=seed*1103515245u+12345u; return (seed>>16)%n; }
static uint32_t rgb(int r,int g,int b){
  r=r<0?0:r>255?255:r; g=g<0?0:g>255?255:g; b=b<0?0:b>255?255:b;
  return (r<<16)|(g<<8)|b; }

static void area(int x,int y,int w,int h,int v){
  for(int Y=y;Y<y+h;Y++)for(int X=x;X<x+w;X++) if(X>0&&Y>0&&X<N-1&&Y<N-1) map[Y][X]=v; }
static void flood(uint8_t *seen){
  static int q[N*N]; int h=0,t=0; memset(seen,0,N*N); q[t++]=N+1; seen[N+1]=1;
  while(h<t){ int c=q[h++], nb[4]={c+1,c-1,c+N,c-N};
    for(int i=0;i<4;i++) if(!seen[nb[i]]&&map[nb[i]/N][nb[i]%N]!=1){ seen[nb[i]]=1; q[t++]=nb[i]; } } }
static void gen(int lv){
  level=lv; dirty=1; memset(prop,0,sizeof prop); memset(sgn,0,sizeof sgn);
  memset(map,1,sizeof map); area(1,1,N-2,N-2,0);
  if(lv<2){ for(int i=0;i<(lv?110:260);i++){ int h=rnd(2),len=2+rnd(5); area(1+rnd(N-2),1+rnd(N-2),h?len:1,h?1:len,1); } }
  else { area(1,1,N-2,N-2,1); int st[N*N],sp=0; st[sp++]=N+1; map[1][1]=0;
    while(sp){ int c=st[sp-1],x=c%N,y=c/N,d[4],m=0; static const int dx[4]={2,-2,0,0},dy[4]={0,0,2,-2};
      for(int k=0;k<4;k++){ int X=x+dx[k],Y=y+dy[k]; if(X>0&&Y>0&&X<N-1&&Y<N-1&&map[Y][X]==1) d[m++]=k; }
      if(!m){sp--;continue;} int k=d[rnd(m)]; map[y+dy[k]/2][x+dx[k]/2]=0; map[y+dy[k]][x+dx[k]]=0; st[sp++]=(y+dy[k])*N+x+dx[k]; } }
  for(int i=0;i<(lv==2?2:4);i++){ /* salones enormes con columnas */
    int x=4+rnd(N-20),y=4+rnd(N-20),w=10+rnd(6),h=9+rnd(6); area(x,y,w,h,0);
    for(int Y=y+2;Y<y+h-1;Y+=4)for(int X=x+2;X<x+w-1;X+=4) map[Y][X]=1; }
  for(int i=0;i<4;i++){ /* pasillos interminables */
    int y=3+rnd(N-8),x=2+rnd(10); area(x,y-1,30,3,1); area(x-1,y,32,1,0); }
  area(1,1,3,3,0);
  /* escalera de subida */
  sx=N-7; sy=8+rnd(N-16);
  area(sx-2,sy-1,6,3,1); area(sx,sy,3,1,3); area(sx-2,sy,2,1,0);
  static uint8_t seen[N*N]; flood(seen);
  if(!seen[sy*N+sx-2]){ int x=sx-2,y=sy;
    while(x>1&&!seen[y*N+x]){ map[y][x]=0; x--; } while(y>1&&!seen[y*N+x]){ map[y][x]=0; y--; } map[y][x]=0; }
  flood(seen);
  for(int y=2;y<N-2;y++)for(int x=2;x<N-2;x++) if(!map[y][x]&&seen[y*N+x]&&(x>5||y>5)){
    int libre=1; for(int j=-1;j<2;j++)for(int i=-1;i<2;i++) if(map[y+j][x+i]) libre=0;
    if(libre&&rnd(100)<9) prop[y][x]=1+rnd(6);
    if(!libre&&rnd(100)<5) sgn[y][x]=1+rnd(4); }
  px=py=1.5f; pa=0.78f;
}
static int solid(float x,float y){ int c=map[(int)y][(int)x]; return c==3?0:c; }
static int choca(float x,float y){ int X=(int)x,Y=(int)y, p=prop[Y][X];
  float dx=x-X-0.5f, dy=y-Y-0.5f; return p&&p!=6&&dx*dx+dy*dy<0.14f; }
static float altura(float x,float y){ if(map[(int)y][(int)x]!=3) return 0; float t=(x-sx)/3; return t*1.5f; }

/* fwd, side, turn en [-1,1]; dt en segundos */
static void update(float fwd,float side,float turn,float dt,int run){
  float sp=(run?3.6f:2.0f)*dt, c=cosf(pa), s=sinf(pa);
  pa+=turn*2.4f*dt; frame++;
  float dx=(c*fwd-s*side)*sp, dy=(s*fwd+c*side)*sp, m=0.22f;
  float ex=px+dx+(dx>0?m:-m), ey=py+dy+(dy>0?m:-m);
  if(!solid(ex,py-m)&&!solid(ex,py+m)&&!choca(px+dx,py)) px+=dx;
  if(!solid(px-m,ey)&&!solid(px+m,ey)&&!choca(px,py+dy)) py+=dy;
  if(map[(int)py][(int)px]==3&&px>sx+2.6f){ gen((level+1)%LEVELS); return; }
  float old=bob;
  if(fwd*fwd+side*side>0.04f) bob+=dt*(run?13:8);
  step_now = (int)(bob/3.14159f)!=(int)(old/3.14159f);
  flick = rnd(100)<(level?5:2) ? 0.6f : flick+(1-flick)*0.25f;
}

/* Audio: zumbido de fluorescentes + pasos, 48 kHz */
static float ph1,ph2,low,stepv;
static void audio_fill(float *out,int n){
  if(step_now){ stepv=0.5f; step_now=0; }
  float f= level==0?120.0f: level==1?60.0f:45.0f;
  for(int i=0;i<n;i++){
    ph1+=f/48000; ph2+=f*3.01f/48000; if(ph1>1)ph1-=1; if(ph2>1)ph2-=1;
    float noise=(rnd(2001)-1000)/1000.0f; low+=0.04f*(noise-low);
    float s=(sinf(ph1*6.2832f)*0.07f+sinf(ph2*6.2832f)*0.03f)*flick + low*(0.15f+stepv*2);
    stepv*=0.9992f;
    out[i*2]=out[i*2+1]=s;
  }
}
