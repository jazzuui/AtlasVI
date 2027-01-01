// grid.cpp: one piece of ground as the game wants it: a grid of points that mix four kinds of ground (sand, sand with moss, grass, leaves), with a skirt round its edge
#define NOMINMAX
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>
#include "lower.hpp"
using namespace std;
static uint16_t half_up(float x){uint32_t u;x=min(x,65000.f);memcpy(&u,&x,4);int e=(int)(u>>23&255)-127+15;uint32_t m=u&0x7FFFFF;if(e<=0)return 1;uint16_t h=(uint16_t)(e<<10|m>>13);if(m&0x1FFF)h++;return h;}
static uint32_t cd(double v){return (uint32_t)max(0.0,min(1023.0,floor((v+1)*511.5+.5)));}
// H: one height a metre, W: four bytes a metre (grass, moss, jungle, 255; the rest is golden sand), both WA x HA. The piece: its south-west corner X, Y (metres in H), n x ny squares of sx x sy metres; its place px py pz (metres in H, height)
// u0 v0: where that corner lies on the pictures, in metres; head: the first 128 bytes of a near piece's points, ids[23]: which of our nine lists each of its places means
// out: points, groups, triangles, references, bytes of points, bytes of the index
extern "C" __declspec(dllexport) int ground_grid(const float*H,const uint8_t*W,int WA,int HA,int X,int Y,int n,int ny,int sx,int sy,double px,double py,double pz,float skirt,double u0,double v0,const uint8_t*head,const int*ids,uint8_t*vb,int64_t vcap,uint8_t*ib,int64_t icap,int*out,int*off,float*box){
 auto at=[&](int x,int y){return (size_t)min(HA-1,max(0,y))*WA+min(WA-1,max(0,x));};auto h=[&](int i,int j){return H[at(X+i*sx,Y+j*sy)];};
 struct P{float x,y,z;uint32_t f,w;float u,v;};vector<P>V;auto id=[&](int i,int j){return j*(n+1)+i;};
 for(int j=0;j<=ny;j++)for(int i=0;i<=n;i++){double wx=X+(double)i*sx,wy=Y+(double)j*sy,x=(h(i-1,j)-h(i+1,j))/(2.*sx),y=(h(i,j-1)-h(i,j+1))/(2.*sy),l=fabs(x)+fabs(y)+1;
  int64_t g=0,m=0,u=0;for(int b=-sy/2;b<sy-sy/2;b++)for(int a=-sx/2;a<sx-sx/2;a++){const uint8_t*w=W+4*at(X+i*sx+a,Y+j*sy+b);g+=w[0];m+=w[1];u+=w[2];}int64_t q=(int64_t)sx*sy;uint32_t G=(uint32_t)((g+q/2)/q),M=(uint32_t)((m+q/2)/q),J=(uint32_t)((u+q/2)/q),S=255-min(255u,G+M+J);
  V.push_back({(float)(wx-px),(float)(wy-py),(float)(h(i,j)-pz),cd(x/l)|cd(y/l)<<10|0x80000000u,S|M<<8|G<<16|255u<<24,(float)(u0+(double)i*sx),(float)(v0-(double)j*sy)});}
 // the pieces with a point every 16 m stand a little lower where they would rise above the land and throw shadows on it (lower.hpp)
 if(sx==lower::kStep&&sy==lower::kStep&&n==ny){vector<float>down((size_t)(n+1)*(n+1));lower::points([&](int x,int y){return H[at(X+x,Y+y)];},n,down.data());for(size_t k=0;k<down.size();k++)V[k].z-=down[k];}
 // Two pieces side by side have to have the same heights where they meet. Each kept its heights in 65,536 steps of its own size, and they were up to 2 mm apart: a dark hair on a hill (seen 2027-01-01). So the steps are a power of two now, and the points at the edge lie on whole 64ths of a metre, which every piece has
 for(int j=0;j<=ny;j++)for(int i=0;i<=n;i++)if(i==0||j==0||i==n||j==ny){float&z=V[id(i,j)].z;z=(float)(floor((z+pz)*64+.5)/64-pz);}
 struct Gr{vector<uint32_t>t;vector<uint16_t>r;};vector<Gr>gs;
 for(int b=0;b<ny;b+=8)for(int a=0;a<n;a+=8){Gr g;int loc[81];for(int&v:loc)v=-1;auto lp=[&](int i,int j){int&v=loc[(j-b)*9+(i-a)];if(v<0){v=(int)g.r.size();g.r.push_back((uint16_t)id(i,j));}return (uint32_t)v;};
  for(int j=b;j<min(ny,b+8);j++)for(int i=a;i<min(n,a+8);i++){float z0=V[id(i,j)].z,z1=V[id(i+1,j)].z,z2=V[id(i+1,j+1)].z,z3=V[id(i,j+1)].z;uint32_t A=lp(i,j),B=lp(i+1,j),C=lp(i+1,j+1),D=lp(i,j+1);if(fabsf(z0-z2)<=fabsf(z1-z3)){g.t.push_back(A|B<<7|C<<14);g.t.push_back(A|C<<7|D<<14);}else{g.t.push_back(A|B<<7|D<<14);g.t.push_back(B|C<<7|D<<14);}}gs.push_back(g);}
 // aprons: walk round counter-clockwise, the wall looks outwards
 {vector<vector<int>>ring(4);for(int i=0;i<=n;i++)ring[0].push_back(id(i,0));for(int j=0;j<=ny;j++)ring[1].push_back(id(n,j));for(int i=n;i>=0;i--)ring[2].push_back(id(i,ny));for(int j=ny;j>=0;j--)ring[3].push_back(id(0,j));
  for(auto&r:ring){int m=(int)r.size()-1;for(int a=0;a<m;a+=32){int e=min(m,a+32);Gr g;int f=(int)V.size();for(int k=a;k<=e;k++){P q=V[r[k]];q.z-=skirt;V.push_back(q);}for(int k=a;k<=e;k++)g.r.push_back((uint16_t)r[k]);for(int k=a;k<=e;k++)g.r.push_back((uint16_t)(f+k-a));int c=e-a+1;for(int k=0;k<e-a;k++){uint32_t t0=k,t1=k+1,b0=c+k,b1=c+k+1;g.t.push_back(b0|b1<<7|t1<<14);g.t.push_back(b0|t1<<7|t0<<14);}gs.push_back(g);}}}
 static const int S[9]={8,4,4,4,4,4,8,8,8};int np=(int)V.size();int64_t o=128;for(int k=0;k<9;k++){off[k]=(int)o;o+=S[k]*(int64_t)np;}uint32_t nt=0,nr=0;for(auto&g:gs)nt+=(uint32_t)g.t.size(),nr+=(uint32_t)g.r.size();if(np>65535||nt>65535||nr>65535||gs.size()>2047)return -2;if(o>vcap||12+16*(int64_t)gs.size()+4*(int64_t)nt+2*(int64_t)nr+4>icap)return -3;
 memcpy(vb,head,128);for(int k=0;k<23;k++)if(ids[k]>=0){uint32_t x;memcpy(&x,head+4*k,4);x=(uint32_t)off[ids[k]]<<7|(x&127);memcpy(vb+4*k,&x,4);}
 int code;memcpy(&code,head+108,4);if(code<0||code>2)return -5;static const int AX[3][3]={{2,1,0},{2,0,1},{0,1,2}};const int*ax=AX[code];float lo[3],sc[3];const int bits[3]={24,24,16};float b0[3]={9e9f,9e9f,9e9f},b1[3]={-9e9f,-9e9f,-9e9f};for(auto&p:V){const float*q=&p.x;for(int k=0;k<3;k++)b0[k]=min(b0[k],q[k]),b1[k]=max(b1[k],q[k]);}
 for(int k=0;k<3;k++){const double a=b0[ax[k]],b=b1[ax[k]],most=(double)((1<<bits[k])-1);double u=bits[k]<20?1./2048:1./65536;while(b-floor(a/u)*u>u*most)u*=2;lo[k]=(float)(floor(a/u)*u);sc[k]=(float)u;} /* the finest steps that reach over the piece; not finer than a float holds them in land 4,500 m high */ memcpy(vb+96,lo,12);memcpy(vb+112,sc,12);
 for(int i=0;i<np;i++){const P&p=V[i];const float*q=&p.x;uint64_t c[3];for(int e=0;e<3;e++)c[e]=(uint64_t)max(0.0,min((double)((1<<bits[e])-1),floor(((double)q[ax[e]]-lo[e])/sc[e]+.5)));uint64_t v=c[0]<<8|(c[1]&0xFF)|(c[1]>>8)<<32|c[2]<<48;memcpy(vb+off[0]+8*(size_t)i,&v,8);
  uint32_t u4[5]={p.f,0xC0000000u|1023u|512u<<10|512u<<20,0x00FFFFFFu,p.w,0x40000000u};for(int k=0;k<5;k++)memcpy(vb+off[1+k]+4*(size_t)i,&u4[k],4);float t[6]={p.u/512,p.v/512,p.u*.036f,p.v*.036f,p.u,p.v};for(int k=0;k<3;k++)memcpy(vb+off[6+k]+8*(size_t)i,t+2*k,8);}
 uint32_t G=(uint32_t)gs.size();uint32_t hd[3]={0x80000000u|G,nt,nr};memcpy(ib,hd,12);uint8_t*tab=ib+12,*tw=tab+16*(size_t)G,*rw=tw+4*(size_t)nt;uint32_t ft=0,fr=0;
 for(uint32_t c=0;c<G;c++){auto&g=gs[c];float a[3]={9e9f,9e9f,9e9f},b[3]={-9e9f,-9e9f,-9e9f};for(auto r:g.r){const float*q=&V[r].x;for(int k=0;k<3;k++)a[k]=min(a[k],q[k]),b[k]=max(b[k],q[k]);}int cell[3],x=0;float f=16;for(;x<15;x++,f/=2){bool ok=true;for(int k=0;k<3;k++){cell[k]=(int)floorf((a[k]+b[k])/2*f);ok&=cell[k]>=-2048&&cell[k]<=2047;}if(ok)break;}
  float R=0;for(auto r:g.r){const float*q=&V[r].x;float u=0;for(int k=0;k<3;k++){float y=q[k]-(cell[k]+.5f)/f;u+=y*y;}R=max(R,u);}R=sqrtf(R)+.004f+.866f/f/2;
  uint32_t e[4]={(uint32_t)(g.r.size()-1)|(uint32_t)(g.t.size()-1)<<7|(uint32_t)half_up(R)<<16,fr|ft<<16,(uint32_t)(cell[0]+2048)|(uint32_t)(cell[1]+2048)<<12|(uint32_t)x<<28,(uint32_t)(cell[2]+2048)};memcpy(tab+16*(size_t)c,e,16);
  for(auto t:g.t){uint32_t v=t|c<<21;memcpy(tw+4*(size_t)ft,&v,4);ft++;}memcpy(rw+2*(size_t)fr,g.r.data(),2*g.r.size());fr+=(uint32_t)g.r.size();}
 int nb=(int)(rw-ib)+2*(int)nr;while(nb%4)ib[nb++]=0;out[0]=np;out[1]=(int)G;out[2]=(int)nt;out[3]=(int)nr;out[4]=(int)o;out[5]=nb;for(int k=0;k<3;k++)box[k]=b0[k],box[3+k]=b1[k];return np;}
