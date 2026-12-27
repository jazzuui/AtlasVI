// mesh.cpp: any points and triangles in the form of a ground piece (what the paint knows of each point: lists 0 4 9 24 25 26 28 29 30)
#define NOMINMAX
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>
using namespace std;
static uint16_t half_up(float x){uint32_t u;x=min(x,65000.f);memcpy(&u,&x,4);int e=(int)(u>>23&255)-127+15;uint32_t m=u&0x7FFFFF;if(e<=0)return 1;uint16_t h=(uint16_t)(e<<10|m>>13);if(m&0x1FFF)h++;return h;}
// xyz: places inside the piece; nr: facings (3 x 10 bits); col: colours of the points; w: weights of the four layers; uv: metres from the west and the north edge of the 512 m square; T: triangles (three point numbers), neighbours one after the other
// out: points, groups, triangles, references, bytes of points, bytes of the index; returns the points or < 0
extern "C" __declspec(dllexport) int loose_mesh(int n,const float*xyz,const uint32_t*nr,const uint32_t*col,const uint32_t*w,const float*uv,int nt,const int*T,const uint8_t*head,const int*ids,uint8_t*vb,int64_t vcap,uint8_t*ib,int64_t icap,int*out,int*off,float*box){
 if(n<=0||nt<=0)return 0;if(n>65535||nt>65535)return -1;struct Gr{vector<uint32_t>t;vector<uint16_t>r;};vector<Gr>gs;{Gr g;vector<int>loc(n,-1);vector<int>used;auto flush=[&]{if(!g.t.empty())gs.push_back(g);g.t.clear();g.r.clear();for(int v:used)loc[v]=-1;used.clear();};
  for(int k=0;k<nt;k++){const int*t=T+3*k;int nw=0;for(int e=0;e<3;e++)if(loc[t[e]]<0)nw++;if(g.t.size()>=128||g.r.size()+nw>128)flush();uint32_t q[3];for(int e=0;e<3;e++){int&v=loc[t[e]];if(v<0){v=(int)g.r.size();g.r.push_back((uint16_t)t[e]);used.push_back(t[e]);}q[e]=(uint32_t)v;}g.t.push_back(q[0]|q[1]<<7|q[2]<<14);}flush();}
 size_t nr_=0;for(auto&g:gs)nr_+=g.r.size();if(gs.size()>2047||nr_>65535)return -2;static const int S[9]={8,4,4,4,4,4,8,8,8};int64_t o=128;for(int k=0;k<9;k++){off[k]=(int)o;o+=S[k]*(int64_t)n;}if(o>vcap||12+16*(int64_t)gs.size()+4*(int64_t)nt+2*(int64_t)nr_+4>icap)return -3;memcpy(vb,head,128);
 for(int k=0;k<23;k++){uint32_t x=0;memcpy(&x,head+4*k,4);if(ids[k]>=0){x=(uint32_t)off[ids[k]]<<7|(x&127);memcpy(vb+4*k,&x,4);}}
 int code;memcpy(&code,head+108,4);static const int AX[3][3]={{2,1,0},{2,0,1},{0,1,2}};const int*ax=AX[code];float lo[3],sc[3];const int bits[3]={24,24,16};float b0[3]={9e9f,9e9f,9e9f},b1[3]={-9e9f,-9e9f,-9e9f};for(int i=0;i<n;i++)for(int k=0;k<3;k++)b0[k]=min(b0[k],xyz[3*i+k]),b1[k]=max(b1[k],xyz[3*i+k]);
 for(int k=0;k<3;k++){lo[k]=b0[ax[k]];sc[k]=max((b1[ax[k]]-b0[ax[k]])/(float)((1<<bits[k])-1),1e-9f);}memcpy(vb+96,lo,12);memcpy(vb+112,sc,12);
 for(int i=0;i<n;i++){const float*q=xyz+3*i;uint64_t c[3];for(int k=0;k<3;k++)c[k]=(uint64_t)max(0.0,min((double)((1<<bits[k])-1),floor(((double)q[ax[k]]-lo[k])/sc[k]+.5)));uint64_t v=c[0]<<8|(c[1]&0xFF)|(c[1]>>8)<<32|c[2]<<48;memcpy(vb+off[0]+8*(size_t)i,&v,8);
  uint32_t u4[5]={nr[i],0xC0000000u|1023u|512u<<10|512u<<20,col[i],w[i],0x40000000u};for(int k=0;k<5;k++)memcpy(vb+off[1+k]+4*(size_t)i,&u4[k],4);float x=uv[2*i],y=uv[2*i+1];float t[6]={x/512,y/512,x*.036f,y*.036f,x,y};memcpy(vb+off[6]+8*(size_t)i,t,8);memcpy(vb+off[7]+8*(size_t)i,t+2,8);memcpy(vb+off[8]+8*(size_t)i,t+4,8);}
 uint32_t G=(uint32_t)gs.size();uint32_t hd[3]={0x80000000u|G,(uint32_t)nt,(uint32_t)nr_};memcpy(ib,hd,12);uint8_t*tab=ib+12,*tw=tab+16*(size_t)G,*rw=tw+4*(size_t)nt;uint32_t ft=0,fr=0;
 for(uint32_t c=0;c<G;c++){auto&g=gs[c];float a[3]={9e9f,9e9f,9e9f},b[3]={-9e9f,-9e9f,-9e9f};for(auto r:g.r){const float*q=xyz+3*r;for(int k=0;k<3;k++)a[k]=min(a[k],q[k]),b[k]=max(b[k],q[k]);}int cell[3],x=0;float f=16;for(;x<16;x++,f/=2){bool ok=true;for(int k=0;k<3;k++){cell[k]=(int)floorf((a[k]+b[k])/2*f);ok&=cell[k]>=-2048&&cell[k]<=2047;}if(ok)break;}
  float R=0;for(auto r:g.r){const float*q=xyz+3*r;float u=0;for(int k=0;k<3;k++){float y=q[k]-(cell[k]+.5f)/f;u+=y*y;}R=max(R,u);}R=sqrtf(R)+.004f;
  uint32_t e[4]={(uint32_t)(g.r.size()-1)|(uint32_t)(g.t.size()-1)<<7|(uint32_t)half_up(R)<<16,fr|ft<<16,(uint32_t)(cell[0]+2048)|(uint32_t)(cell[1]+2048)<<12|(uint32_t)x<<28,(uint32_t)(cell[2]+2048)};memcpy(tab+16*(size_t)c,e,16);for(auto t:g.t){uint32_t v=t|c<<21;memcpy(tw+4*(size_t)ft,&v,4);ft++;}memcpy(rw+2*(size_t)fr,g.r.data(),2*g.r.size());fr+=(uint32_t)g.r.size();}
 int nb=(int)(rw-ib)+2*(int)nr_;while(nb%4)ib[nb++]=0;out[0]=n;out[1]=(int)G;out[2]=nt;out[3]=(int)nr_;out[4]=(int)o;out[5]=nb;for(int k=0;k<3;k++)box[k]=b0[k],box[3+k]=b1[k];return n;}
