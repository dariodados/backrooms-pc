/* Texturas 256x256, iluminacion precalculada y geometria para la GPU (tiny3D) */
#define TS 256
#define S 4
static float lm[N][N][S+1][S+1];

static float hsh(int x,int y){ unsigned n=x*374761393u+y*668265263u; n=(n^(n>>13))*1274126177u; return (n&1023)/1023.0f; }
static float noise(int x,int y,int c){ /* ruido suave que se repite cada TS */
  int X=x/c,Y=y/c,m=TS/c; float fx=(x%c)/(float)c, fy=(y%c)/(float)c;
  float a=hsh(X,Y), b=hsh((X+1)%m,Y), d=hsh(X,(Y+1)%m), e=hsh((X+1)%m,(Y+1)%m);
  return a+(b-a)*fx+(d-a)*fy+(a-b-d+e)*fx*fy; }

static void textures(uint32_t *t){ /* 0 pared 1 piso 2 techo 3 puerta 4 lampara */
  static const int col[3][3][3]={
    {{214,192,104},{150,128,76},{214,206,168}},
    {{140,142,138},{104,104,100},{118,120,122}},
    {{138,86,60},{86,70,62},{96,74,62}}};
  for(int k=0;k<5;k++) for(int y=0;y<TS;y++) for(int x=0;x<TS;x++){
    float n=(noise(x,y,64)-0.5f)*30+(noise(x,y,8)-0.5f)*16+(hsh(x+k*311,y)-0.5f)*(k==1?44:14);
    const int *c=col[level][k<3?k:0]; float d=n, stain=noise(x,y,32)*noise(x,y,128);
    if(k==0){
      if(level==0){ int z=abs((x%32)-16); if(x%32<2) d-=20; if((y+z)%24<3) d-=14; if(stain>0.55f) d-=(stain-0.55f)*90;
        if(y>236) d=n-60; if(y>236&&y<240) d+=30; }
      if(level==1){ if(x%128<3||y%128<3) d-=40; if(stain>0.45f) d-=(stain-0.45f)*80; }
      if(level==2){ int p=y%85; d+= p<40 ? 55*sinf(p/40.0f*3.14159f)-15 : -28; if(x%128<10) d-=30; if(stain>0.5f) d+=(stain-0.5f)*60; } }
    if(k==2&&(x%128<3||y%128<3)) d-=45;
    int r=c[0]+d, g=c[1]+d, b=c[2]+d*0.8f;
    if(k==3){ r=g=b=215+(int)n; }
    if(k==4){ int borde=x<20||x>235||y<20||y>235||abs(x-128)<6; r=g=borde?150:255; b=borde?140:228; }
    t[k*TS*TS+y*TS+x]=0xFF000000u|rgb(r,g,b);
  }
}

static void carteles(uint32_t *t){
  static const int f[27]={025755,065656,034443,065556,074647,074644,034553,055755,072227,011152,055655,044447,057755,
    065555,025552,065644,025573,065655,034216,072222,055557,055552,055775,055255,055222,071247};
  static const char *tx[4][3]={{"SALIDA","NO",""},{"NO MIRES","ATRAS",""},{"PISO","MOJADO",""},{"USTED NO","ESTA","AQUI"}};
  for(int s=0;s<4;s++){ uint32_t *p=t+(5+s)*TS*TS, bg=s==0?0xFF127A3Cu:s==3?0xFFE8E4D8u:0xFFE8C020u, fg=s==0?0xFFFFFFFFu:0xFF141414u;
    for(int i=0;i<TS*TS;i++){ int x=i%TS,y=i/TS; p[i]=(x<8||x>247||y<8||y>247)?fg:bg; }
    for(int l=0;l<3;l++){ const char *w=tx[s][l]; int len=strlen(w), x0=128-len*14, y0=40+l*68;
      for(int c=0;c<len;c++) if(w[c]!=' ') for(int b=0;b<15;b++) if(f[w[c]-'A']>>(14-b)&1)
        for(int y=0;y<9;y++)for(int x=0;x<8;x++) p[(y0+(b/3)*9+y)*TS+x0+c*28+(b%3)*8+x]=fg; } }
}

static int lamp(int x,int y){ return x>0&&y>0&&x<N-1&&y<N-1&&!map[y][x]&& (level==2? (x+y)%4==0 : x%2==1&&y%2==1); }

static int ve(float ax,float ay,float bx,float by){ /* linea de vision */
  for(int i=1;i<16;i++){ float t=i/16.0f; if(map[(int)(ay+(by-ay)*t)][(int)(ax+(bx-ax)*t)]==1) return 0; }
  return 1; }

static void bake(void){
  static const float amb[3]={0.30f,0.10f,0.12f}, pot[3]={0.34f,0.55f,0.62f};
  for(int y=1;y<N-1;y++) for(int x=1;x<N-1;x++) if(map[y][x]!=1)
  for(int j=0;j<=S;j++) for(int i=0;i<=S;i++){
    float u=i/(float)S, v=j/(float)S, wx=x+0.02f+u*0.96f, wy=y+0.02f+v*0.96f, l=amb[level], ao=1;
    for(int Y=y-3;Y<=y+3;Y++) for(int X=x-3;X<=x+3;X++) if(lamp(X,Y)){
      float dx=X+0.5f-wx, dy=Y+0.5f-wy, q=1-(dx*dx+dy*dy)/12.0f; if(q<=0) continue;
      int vis=ve(wx,wy,X+0.3f,Y+0.3f)+ve(wx,wy,X+0.7f,Y+0.3f)+ve(wx,wy,X+0.3f,Y+0.7f)+ve(wx,wy,X+0.7f,Y+0.7f);
      l+=pot[level]*q*q*vis/4; }
    if(map[y][x-1]==1&&i==0) ao*=0.68f;  if(map[y][x+1]==1&&i==S) ao*=0.68f;
    if(map[y-1][x]==1&&j==0) ao*=0.68f;  if(map[y+1][x]==1&&j==S) ao*=0.68f;
    lm[y][x][j][i]=(l>1?1:l)*ao;
  }
}

static float cs,sn,eye; static int tr=255,tg=255,tb=255;
static void vert(float x,float z,float h,float u,float v,float l){
  float dx=x-px, dy=z-py, f=dx*cs+dy*sn, r=dy*cs-dx*sn;
  static const float fk[3]={0.07f,0.17f,0.20f};
  float d=(dx*dx+dy*dy), k=l/(1+d*fk[level]*fk[level]*3)*flick;
  int c=(int)(k*255); c=c>255?255:c;
  tiny3d_VertexPos(r,h-eye,f);
  tiny3d_VertexColor(((u32)(c*tr/255)<<24)|((c*tg/255)<<16)|((c*tb/255)<<8)|255);
  tiny3d_VertexTexture(u,v);
}

/* tipo: 0 piso, 1 techo. Pared: de (ax,ay) a (bx,by) */
static void plane(int x,int y,int ceil){
  tiny3d_SetPolygon(TINY3D_QUADS);
  for(int j=0;j<S;j++) for(int i=0;i<S;i++) for(int k=0;k<4;k++){
    int a=i+(k==1||k==2), b=j+(k>1); float u=a/(float)S, v=b/(float)S;
    vert(x+u,y+v,ceil?1.0f:0.0f,u,v,lm[y][x][b][a]*(ceil?0.92f:1)); }
  tiny3d_End();
}
static void wall(int x,int y,int side,float h0,float h1){
  tiny3d_SetPolygon(TINY3D_QUADS);
  for(int j=0;j<S;j++) for(int i=0;i<S;i++) for(int k=0;k<4;k++){
    int a=i+(k==1||k==2), b=j+(k>1); float u=a/(float)S, v=b/(float)S;
    float wx=side==0?x:side==1?x+1:x+u, wy=side==2?y:side==3?y+1:y+u;
    float l= side<2? lm[y][x][a][side?S:0] : lm[y][x][side==3?S:0][a];
    float alto= b==S?0.62f: b==0?0.85f: 1;
    vert(wx,wy,h1-v*(h1-h0),u,v,l*alto*(side<2?0.86f:1)); }
  tiny3d_End();
}

static int near_(int x,int y){ float dx=x+0.5f-px, dy=y+0.5f-py;
  return map[y][x]!=1 && dx*dx+dy*dy<121 && dx*cs+dy*sn>-1.2f; }

/* caja girada: centro, medio ancho/fondo, base y tope */
static void box(float x,float z,float ang,float ox,float oz,float w,float d,float y0,float y1,float l){
  float c=cosf(ang),s=sinf(ang), X[4],Z[4];
  for(int k=0;k<4;k++){ float a=ox+((k==1||k==2)?w:-w), b=oz+(k>1?d:-d); X[k]=x+a*c-b*s; Z[k]=z+a*s+b*c; }
  tiny3d_SetPolygon(TINY3D_QUADS);
  for(int k=0;k<4;k++){ int j=(k+1)%4; float m=l*(k&1?0.75f:0.6f);
    vert(X[k],Z[k],y1,0,0,m); vert(X[j],Z[j],y1,1,0,m); vert(X[j],Z[j],y0,1,1,m*0.7f); vert(X[k],Z[k],y0,0,1,m*0.7f); }
  for(int k=0;k<4;k++) vert(X[k],Z[k],y1,k==1||k==2,k>1,l);
  tiny3d_End();
}
static void silla(float x,float z,float a,float l,int techo){
  #define B(ox,oz,w,d,y0,y1) box(x,z,a,ox,oz,w,d,techo?1-(y1):(y0),techo?1-(y0):(y1),l)
  for(int k=0;k<4;k++) B((k&1?0.11f:-0.11f),(k&2?0.11f:-0.11f),0.015f,0.015f,0,0.24f);
  B(0,0,0.14f,0.14f,0.24f,0.28f); B(0,0.125f,0.14f,0.018f,0.28f,0.58f);
}
static void mueble(int x,int y){
  int p=prop[y][x]; float cx=x+0.5f, cz=y+0.5f, a=hsh(x,y)*6.28f, l=lm[y][x][2][2]+0.12f;
  tr=150; tg=100; tb=60;
  if(p==1) silla(cx,cz,a,l,0);
  if(p==6) silla(cx,cz,a,l,1);
  if(p==2){ box(cx,cz,a,0,0,0.3f,0.2f,0.33f,0.37f,l);
    for(int k=0;k<4;k++) box(cx,cz,a,k&1?0.27f:-0.27f,k&2?0.17f:-0.17f,0.02f,0.02f,0,0.33f,l); }
  if(p==3) for(int k=0;k<3;k++){ tg=100+k*30; silla(cx+(k-1)*0.1f,cz+(k&1)*0.1f,a+k*2.1f,l,0); box(cx,cz,a+k,0,0,0.12f,0.12f,0.58f+k*0.1f,0.66f+k*0.1f,l); }
  if(p==4){ tr=150; tg=60; tb=55; box(cx,cz,a,0,0,0.34f,0.17f,0.05f,0.2f,l); box(cx,cz,a,0,0.14f,0.34f,0.05f,0.2f,0.45f,l);
    box(cx,cz,a,-0.3f,0,0.05f,0.17f,0.2f,0.3f,l); box(cx,cz,a,0.3f,0,0.05f,0.17f,0.2f,0.3f,l); }
  if(p==5){ tr=tg=tb=200; box(cx,cz,a,0,0,0.02f,0.02f,0,0.62f,l); tr=190; tg=30; tb=30; box(cx,cz,a,0,0,0.17f,0.025f,0.5f,0.8f,l+0.2f); }
  tr=tg=tb=255;
}
static void cartel(int x,int y){
  int side=-1; if(map[y][x+1]==1) side=1; else if(map[y][x-1]==1) side=0; else if(map[y-1][x]==1) side=2; else if(map[y+1][x]==1) side=3;
  if(side<0) return;
  float l=lm[y][x][2][2]+0.25f;
  tiny3d_SetPolygon(TINY3D_QUADS);
  for(int k=0;k<4;k++){ int u=(k==1||k==2), v=k>1; float t=0.25f+u*0.5f, wx,wy;
    if(side==1){wx=x+0.99f;wy=y+t;} else if(side==0){wx=x+0.01f;wy=y+1-t;} else if(side==2){wx=x+t;wy=y+0.01f;} else {wx=x+1-t;wy=y+0.99f;}
    vert(wx,wy,0.75f-v*0.4f,u,v,l); }
  tiny3d_End();
}
static void escalera(void){
  float l=0.75f;
  for(int k=0;k<12;k++){ tr=170;tg=140;tb=100; box(sx+k*0.25f+0.125f,sy+0.5f,0,0,0,0.125f,0.5f,0,(k+1)*0.125f,l); }
  tr=tg=tb=255;
}

static void scene(const u32 *off){
  cs=cosf(pa); sn=sinf(pa); eye=0.55f+altura(px,py)+sinf(bob)*0.015f;
  #define TEX(k) tiny3d_SetTexture(0,off[k],TS,TS,TS*4,TINY3D_TEX_FORMAT_A8R8G8B8,TEXTURE_LINEAR)
  #define CELLS for(int y=1;y<N-1;y++) for(int x=1;x<N-1;x++) if(near_(x,y))
  TEX(1); CELLS if(map[y][x]!=3) plane(x,y,0);
  TEX(2); CELLS if(map[y][x]!=3) plane(x,y,1);
  TEX(0); CELLS { float h=map[y][x]==3?2.5f:1;
    for(int d=0;d<4;d++){ int X=x+(d==1)-(d==0), Y=y+(d==3)-(d==2);
      if(map[Y][X]==1){ wall(x,y,d,0,1); if(h>1) wall(x,y,d,1,h); } }
    if(map[y][x]==3&&x==sx) wall(x,y,0,1,h); }
  TEX(3); CELLS if(prop[y][x]) mueble(x,y);
  if(near_(sx,sy)) escalera();
  for(int s=0;s<4;s++){ TEX(5+s); CELLS if(sgn[y][x]==s+1) cartel(x,y); }
  TEX(0); if(near_(sx,sy)){ TEX(5); tiny3d_SetPolygon(TINY3D_QUADS);
    for(int k=0;k<4;k++){ int u=(k==1||k==2), v=k>1; vert(sx+2.99f,sy+0.2f+u*0.6f,2.45f-v*0.5f,u,v,1.3f); } tiny3d_End(); }
  TEX(4); CELLS if(lamp(x,y)){ tiny3d_SetPolygon(TINY3D_QUADS);
    for(int k=0;k<4;k++){ int a=(k==1||k==2), b=k>1; vert(x+0.25f+a*0.5f,y+0.25f+b*0.5f,0.995f,a,b,2.2f); }
    tiny3d_End(); }
}
