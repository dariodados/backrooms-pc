/* Version Windows: Win32 + OpenGL + waveOut */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <stdio.h>
#include <time.h>
#include <stdint.h>
typedef uint32_t u32;
#define TINY3D_QUADS 0
#define TINY3D_TEX_FORMAT_A8R8G8B8 0
#define TEXTURE_LINEAR 1
static float vx,vy,vz; static GLubyte cr,cg,cb;
static void tiny3d_SetTexture(int unit,u32 id,int w,int h,int pitch,int fmt,int filtro){ glBindTexture(GL_TEXTURE_2D,id+1); }
static void tiny3d_SetPolygon(int t){ glBegin(GL_QUADS); }
static void tiny3d_End(void){ glEnd(); }
static void tiny3d_VertexPos(float x,float y,float z){ vx=x; vy=y; vz=z; }
static void tiny3d_VertexColor(u32 c){ cr=c>>24; cg=c>>16; cb=c>>8; }
static void tiny3d_VertexTexture(float u,float v){ glColor3ub(cr,cg,cb); glTexCoord2f(u,v); glVertex3f(vx,vy,-vz); }
#include "game.h"
#include "scene.h"

static u32 mem[9*TS*TS];
static int running=1;
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
  if(m==WM_CLOSE||(m==WM_KEYDOWN&&a==VK_ESCAPE)){ running=0; return 0; }
  return DefWindowProc(w,m,a,b); }
static int key(int k){ return (GetAsyncKeyState(k)&0x8000)!=0; }

#define SM 1024
static HWAVEOUT wo; static WAVEHDR hd[4]; static short pcm[4][SM*2];
static void sonido(void){
  static float f[SM*2];
  for(int b=0;b<4;b++) if(hd[b].dwFlags&WHDR_DONE){
    audio_fill(f,SM);
    for(int i=0;i<SM*2;i++){ float s=f[i]>1?1:f[i]<-1?-1:f[i]; pcm[b][i]=(short)(s*30000); }
    waveOutWrite(wo,&hd[b],sizeof hd[b]); }
}

int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPSTR cmd,int show){
  SetProcessDPIAware();
  WNDCLASSA wc={0}; wc.style=CS_OWNDC; wc.lpfnWndProc=proc; wc.hInstance=inst; wc.lpszClassName="backrooms";
  RegisterClassA(&wc);
  int W=GetSystemMetrics(SM_CXSCREEN), H=GetSystemMetrics(SM_CYSCREEN);
  HWND win=CreateWindowA("backrooms","Backrooms",WS_POPUP|WS_VISIBLE,0,0,W,H,0,0,inst,0);
  HDC dc=GetDC(win);
  PIXELFORMATDESCRIPTOR p={0}; p.nSize=sizeof p; p.nVersion=1;
  p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER; p.cColorBits=32; p.cDepthBits=24;
  SetPixelFormat(dc,ChoosePixelFormat(dc,&p),&p);
  wglMakeCurrent(dc,wglCreateContext(dc));
  BOOL (WINAPI *swap)(int)=(void*)wglGetProcAddress("wglSwapIntervalEXT"); if(swap) swap(1);
  glViewport(0,0,W,H); glEnable(GL_DEPTH_TEST); glEnable(GL_TEXTURE_2D);
  glMatrixMode(GL_PROJECTION); glLoadIdentity();
  double n=0.02, t=n*H/W; glFrustum(-n,n,-t,t,n,60);
  glMatrixMode(GL_MODELVIEW); glLoadIdentity();

  WAVEFORMATEX wf={WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
  if(waveOutOpen(&wo,WAVE_MAPPER,&wf,0,0,CALLBACK_NULL)==MMSYSERR_NOERROR)
    for(int b=0;b<4;b++){ hd[b].lpData=(LPSTR)pcm[b]; hd[b].dwBufferLength=sizeof pcm[b];
      waveOutPrepareHeader(wo,&hd[b],sizeof hd[b]); hd[b].dwFlags|=WHDR_DONE; }

  seed=(unsigned)time(NULL); gen(0); ShowCursor(FALSE); SetCursorPos(W/2,H/2);
  u32 off[9]={0,1,2,3,4,5,6,7,8};
  DWORD last=timeGetTime();
  while(running){
    MSG msg; while(PeekMessage(&msg,0,0,0,PM_REMOVE)) DispatchMessage(&msg);
    if(dirty){
      textures(mem); carteles(mem); bake(); dirty=0;
      for(int k=0;k<9;k++){ glBindTexture(GL_TEXTURE_2D,k+1);
        gluBuild2DMipmaps(GL_TEXTURE_2D,3,TS,TS,0x80E1 /* BGRA */,GL_UNSIGNED_BYTE,mem+k*TS*TS);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR); }
      last=timeGetTime();
    }
    DWORD now=timeGetTime(); float dt=(now-last)/1000.0f; last=now; if(dt>0.08f) dt=0.08f;
    if(GetForegroundWindow()==win){
      POINT m; GetCursorPos(&m); pa+=(m.x-W/2)*0.0025f; SetCursorPos(W/2,H/2);
      update(key('W')-key('S'), key('D')-key('A'), key(VK_RIGHT)-key(VK_LEFT), dt, key(VK_SHIFT));
    }
    sonido();
    if(!dirty){ glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); scene(off); SwapBuffers(dc); }
    Sleep(1);
  }
  waveOutReset(wo); waveOutClose(wo);
  return 0;
}
