// land.cpp: a plan's strokes on the land, its solid ground, and a square of the in-game map
// solids(heights, paints, their width and height, the world's x and y of their first point, "X Y number" lines (world metres), a square of the game's solid ground as mould, out folder, where the boxes go) -> files made, or below 0:
// one file for 256 x 256 m, four meshes of 128 m, on the same points as the ground one sees (every 2 m, 4 or 8 where that changes nothing)
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <thread>
#include <atomic>
#include <unordered_map>
#include <array>
#include "mouths.hpp"
#include "stone.hpp"
using namespace std;
// set_mouths(six numbers a mouth: x, y, nx, ny, half, z; how many): the mouths of tunnels for this build; none = the land is closed everywhere
extern "C" __declspec(dllexport) void set_mouths(const double*m,int n){auto&M=mouths();M.clear();for(int i=0;m&&i<n;i++){const double*q=m+6*i,l=sqrt(q[2]*q[2]+q[3]*q[3]);if(l>1e-9&&q[4]>0)M.push_back({q[0],q[1],q[2]/l,q[3]/l,q[4]});}}
struct P3{float x,y,z;};struct Box{float lo[3],hi[3];};struct R{uint16_t v[3],b[3];uint8_t a[3];uint8_t m;};struct Quad{float p[4][3];uint32_t kind;};
struct Out{vector<uint8_t>d;size_t put(const void*p,size_t n){d.resize((d.size()+15)/16*16);size_t a=d.size();d.resize(a+n);if(p)memcpy(&d[a],p,n);return a;}template<class T>void w(size_t o,T v){memcpy(&d[o],&v,sizeof v);}};
static const uint64_t B=0x50000000;
struct Tree{vector<int>order;struct N{Box b;int first,count;};vector<N>n;const vector<Box>*x;void go(int*a,int k){Box b={{9e9f,9e9f,9e9f},{-9e9f,-9e9f,-9e9f}};for(int i=0;i<k;i++)for(int e=0;e<3;e++){b.lo[e]=min(b.lo[e],(*x)[a[i]].lo[e]);b.hi[e]=max(b.hi[e],(*x)[a[i]].hi[e]);}int me=(int)n.size();n.push_back({b,0,0});if(k<=4){n[me].first=(int)order.size();n[me].count=k;order.insert(order.end(),a,a+k);return;}int ax=0;for(int e=1;e<3;e++)if(b.hi[e]-b.lo[e]>b.hi[ax]-b.lo[ax])ax=e;int h=k/2;nth_element(a,a+h,a+k,[&](int p,int q){float u=(*x)[p].lo[ax]+(*x)[p].hi[ax],v=(*x)[q].lo[ax]+(*x)[q].hi[ax];return u<v||(u==v&&p<q);});go(a,h);go(a+h,k-h);n[me].first=(int)n.size()-me;}};
static size_t put_tree(Out&o,const Tree&t){auto&r=t.n[0].b;float mid[3],q[3],one=0;uint8_t h[0x70]={0};uint32_t i1=1,a1=0x4B47FE70,a2=0x33A3D852;float e1=.005f,e2=.0025f;(void)one;float inv[3];for(int k=0;k<3;k++){mid[k]=(r.lo[k]+r.hi[k])/2;q[k]=max((r.hi[k]-r.lo[k])/2,.01f)/32760;inv[k]=1/q[k];}memcpy(h,r.lo,12);memcpy(h+12,&i1,4);memcpy(h+16,r.hi,12);memcpy(h+28,&e1,4);memcpy(h+32,mid,12);memcpy(h+44,&e2,4);memcpy(h+48,inv,12);memcpy(h+60,&a1,4);memcpy(h+64,q,12);memcpy(h+76,&a2,4);
 vector<uint8_t>nb(16*t.n.size());for(size_t i=0;i<t.n.size();i++){int16_t v[8];for(int k=0;k<3;k++){v[k]=(int16_t)max(-32768.f,floorf((t.n[i].b.lo[k]-mid[k])/q[k])-1);v[3+k]=(int16_t)min(32767.f,ceilf((t.n[i].b.hi[k]-mid[k])/q[k])+1);}uint16_t f=(uint16_t)t.n[i].first,c=(uint16_t)t.n[i].count;memcpy(&v[6],&f,2);memcpy(&v[7],&c,2);memcpy(&nb[16*i],v,16);}
 uint64_t p=B+o.put(nb.data(),nb.size());uint32_t c=(uint32_t)t.n.size();memcpy(h+80,&p,8);memcpy(h+88,&c,4);memcpy(h+92,&c,4);return o.put(h,0x70);}
static void head(Out&o,size_t b,const Box&x){float r=0;for(int k=0;k<3;k++){float m=(x.lo[k]+x.hi[k])/2;o.w<float>(b+0x20+4*k,x.hi[k]);o.w<float>(b+0x30+4*k,x.lo[k]);o.w<float>(b+0x40+4*k,m);o.w<float>(b+0x50+4*k,m);r+=(x.hi[k]-m)*(x.hi[k]-m);}o.w<float>(b+0x14,sqrtf(r)*1.0001f+.001f);}
extern "C" __declspec(dllexport) int solids(const float*H,const uint32_t*W,int WA,int HA,double X0,double Y0,const char*jobs,const wchar_t*base_,const wchar_t*O_,const wchar_t*boxes_){
 vector<uint8_t>base;{FILE*f=_wfopen(base_,L"rb");uint8_t t[4096];size_t n;while((n=fread(t,1,4096,f))>0)base.insert(base.end(),t,t+n);fclose(f);}auto bp=[&](size_t o){uint64_t v;memcpy(&v,&base[o],8);return (size_t)(v&0xFFFFFFF);};size_t c0=bp(bp(0x70)),m0=bp(0x78),g0=bp(8),k0=bp(0x88);
 struct J{int x,y;uint64_t n;};vector<J>js;{const char*p=jobs;J j;int k;while(sscanf(p,"%d %d %llx%n",&j.x,&j.y,(unsigned long long*)&j.n,&k)==3){j.x-=(int)X0;j.y-=(int)Y0;js.push_back(j);p+=k;}}
 atomic<int>nx{0},bad{0};atomic<size_t>bytes{0},tris{0},none{0};atomic<int>st[5]={};vector<string>log(js.size());vector<thread>T;for(int t=0;t<4;t++)T.emplace_back([&]{for(int i;(i=nx++)<(int)js.size();){auto&j=js[i];Out o;o.d.assign(base.begin(),base.begin()+0xB0);vector<uint64_t>kids;vector<Box>kb;vector<uint8_t>marks;
  auto mesh=[&](vector<P3>&V,vector<R>&r,const vector<uint64_t>&kinds,const uint8_t*mark){if(r.empty())return;Box vb={{9e9f,9e9f,9e9f},{-9e9f,-9e9f,-9e9f}};for(auto&p:V){const float*f=&p.x;for(int k=0;k<3;k++)vb.lo[k]=min(vb.lo[k],f[k]),vb.hi[k]=max(vb.hi[k],f[k]);}float mid[3],qs[3];vector<int16_t>pv(3*V.size());for(int k=0;k<3;k++){mid[k]=(vb.lo[k]+vb.hi[k])/2;qs[k]=max((vb.hi[k]-vb.lo[k])/2,.01f)/32766;}for(size_t v=0;v<V.size();v++){float*f=&V[v].x;for(int k=0;k<3;k++){pv[3*v+k]=(int16_t)max(-32767.f,min(32767.f,roundf((f[k]-mid[k])/qs[k])));f[k]=pv[3*v+k]*qs[k]+mid[k];}}
   vector<Box>bx(r.size());for(size_t t=0;t<r.size();t++){Box b={{9e9f,9e9f,9e9f},{-9e9f,-9e9f,-9e9f}};for(int v:r[t].v){const float*f=&V[v].x;for(int k=0;k<3;k++)b.lo[k]=min(b.lo[k],f[k]-.002f),b.hi[k]=max(b.hi[k],f[k]+.002f);}bx[t]=b;}
   Tree tr;tr.x=&bx;vector<int>ix(r.size());for(size_t t=0;t<ix.size();t++)ix[t]=(int)t;tr.go(ix.data(),(int)ix.size());vector<R>r2(r.size());for(size_t t=0;t<r.size();t++)r2[t]=r[tr.order[t]];
   // neighbours and the angle at every edge
   auto nor=[&](const R&t){P3 A=V[t.v[0]],B2=V[t.v[1]],C=V[t.v[2]];double ux=B2.x-A.x,uy=B2.y-A.y,uz=B2.z-A.z,wx=C.x-A.x,wy=C.y-A.y,wz=C.z-A.z,x=uy*wz-uz*wy,y=uz*wx-ux*wz,z=ux*wy-uy*wx,l=sqrt(x*x+y*y+z*z);return array<double,3>{x/l,y/l,z/l};};unordered_map<uint32_t,int>E;E.reserve(3*r2.size());vector<array<double,3>>N(r2.size());for(size_t t=0;t<r2.size();t++){N[t]=nor(r2[t]);for(int k=0;k<3;k++)E[(uint32_t)r2[t].v[k]<<16|r2[t].v[(k+1)%3]]=(int)t;}
   vector<uint8_t>rec(16*r2.size()),mt(r2.size());for(size_t t=0;t<r2.size();t++){uint8_t*w=&rec[16*t];mt[t]=r2[t].m;memcpy(w+4,r2[t].v,6);for(int k=0;k<3;k++){uint16_t e=0xFFFF;auto it=E.find((uint32_t)r2[t].v[(k+1)%3]<<16|r2[t].v[k]);if(it!=E.end()){int n2=it->second;e=(uint16_t)n2;const P3&A=V[r2[t].v[0]];double up=0;for(int v:r2[n2].v){double s_=(V[v].x-A.x)*N[t][0]+(V[v].y-A.y)*N[t][1]+(V[v].z-A.z)*N[t][2];if(fabs(s_)>fabs(up))up=s_;}double c=N[t][0]*N[n2][0]+N[t][1]*N[n2][1]+N[t][2]*N[n2][2],an=acos(max(-1.,min(1.,c)))*180/3.14159265358979;w[k]=up>0?(an>1?255:0):(uint8_t)(an/180*255);}memcpy(w+10+2*k,&e,2);}}
   vector<uint8_t>c(base.begin()+c0,base.begin()+c0+0x150);auto cw=[&](size_t p,auto v){memcpy(&c[p],&v,sizeof v);};for(size_t p=0x70;p<0x150;p+=8)if(p!=0x80&&p!=0x90&&p!=0x98&&p!=0xA0&&p!=0xA8&&p!=0xD0&&p!=0xD8){uint64_t v;memcpy(&v,&c[p],8);if(v>>28==5)cw(p,(uint64_t)0);}
   uint32_t nv=(uint32_t)V.size(),nr=(uint32_t)r2.size();cw(0x84,nv);cw(0xD0,nv);cw(0xD4,nr);for(int k=0;k<3;k++)cw(0x90+4*k,qs[k]),cw(0xA0+4*k,mid[k]);cw(0x88,(uint64_t)(B+o.put(rec.data(),rec.size())));cw(0xB0,(uint64_t)(B+o.put(pv.data(),2*pv.size())));int used[256];fill(used,used+256,-1);vector<uint64_t>ms;for(size_t g=0;g<kinds.size();g++)for(uint8_t m:mt)if(m==g){used[g]=(int)ms.size();ms.push_back(kinds[g]);break;}for(uint8_t&m:mt)m=(uint8_t)used[m];cw(0xF0,(uint64_t)(B+o.put(ms.data(),8*ms.size())));cw(0x120,(uint32_t)ms.size());cw(0x118,(uint64_t)(B+o.put(mt.data(),mt.size())));cw(0x130,(uint64_t)(B+put_tree(o,tr)));
   uint64_t tag=0;size_t tb=bp(c0+0x138);memcpy(&tag,&base[tb],8);uint16_t run[2]={0,(uint16_t)nr};cw(0x138,(uint64_t)(B+o.put(&tag,8)));cw(0x140,1u);cw(0x144,2u);cw(0x148,(uint64_t)(B+o.put(run,4)));size_t at=o.put(c.data(),c.size());head(o,at,tr.n[0].b);kids.push_back(B+at);kb.push_back(tr.n[0].b);marks.insert(marks.end(),mark,mark+16);tris+=nr;};
  for(int q=0;q<4;q++){int x0=j.x+128*(q&1),y0=j.y+128*(q>>1);auto h=[&](int x,int y){return H[(size_t)min(HA-1,y0+y)*WA+min(WA-1,x0+x)];};int s=2;const bool open=mouth_near(X0+x0,Y0+y0,X0+x0+128,Y0+y0+128,8);
   if(!open)for(int c:{8,4}){bool ok=true;for(int y=0;y<128&&ok;y+=c)for(int x=0;x<128&&ok;x+=c){float A=h(x,y),C1=h(x+c,y),C=h(x+c,y+c),D=h(x,y+c);bool ac=fabsf(A-C)<=fabsf(C1-D);for(int v=0;v<=c&&ok;v+=2)for(int u=0;u<=c;u+=2){float p=(float)u/c,r=(float)v/c,z=ac?(p>=r?A+p*(C1-A)+r*(C-C1):A+r*(D-A)+p*(C-D)):(p+r<=1?A+p*(C1-A)+r*(D-A):C+(1-p)*(D-C)+(1-r)*(C1-C)),k=h(x+u,y+v);if(fabsf(z-k)>(k<-3?.2f:.04f)){ok=false;break;}}}if(ok){s=c;break;}}
   st[s/2]++;int n=128/s;vector<int>id((size_t)(n+1)*(n+1),-1);vector<P3>V;vector<R>r;auto pt=[&](int x,int y){int&v=id[(size_t)y*(n+1)+x];if(v<0){v=(int)V.size();V.push_back({(float)(X0+x0+x*s),(float)(Y0+y0+y*s),h(x*s,y*s)});}return (uint16_t)v;};
   for(int y=0;y<n;y++)for(int x=0;x<n;x++){uint16_t A=pt(x,y),B_=pt(x+1,y),C=pt(x+1,y+1),D=pt(x,y+1);uint32_t w=W[(size_t)min(HA-1,y0+y*s+s/2)*WA+min(WA-1,x0+x*s+s/2)];uint8_t m=w>>24==kStone?2:(w&255)+(w>>8&255)+(w>>16&255)<115?1:0;bool ac=fabsf(V[A].z-V[C].z)<=fabsf(V[B_].z-V[D].z);auto tri=[&](uint16_t a,uint16_t b_,uint16_t c){if(open){const double p[3][2]={{V[a].x,V[a].y},{V[b_].x,V[b_].y},{V[c].x,V[c].y}};if(mouth_takes(p))return;}r.push_back({{a,b_,c},{},{},m});};if(ac){tri(A,B_,C);tri(A,C,D);}else{tri(A,B_,D);tri(B_,C,D);}}
   mesh(V,r,{0x5DEF,0x1084,0x3053},&base[k0]);} // grass, deep dry sand, hard rock: the game's own numbers of surfaces
  if(kids.empty()){none++;continue;}size_t k=kids.size();vector<uint8_t>mm(64*k),kd=marks;for(size_t e=0;e<k;e++)memcpy(&mm[64*e],&base[m0],64);uint64_t p=B+o.put(kids.data(),8*k);o.w(0x70,p);p=B+o.put(mm.data(),mm.size());o.w(0x78,p);o.w(0x80,p);p=B+o.put(kd.data(),kd.size());o.w(0x88,p);o.w<uint16_t>(0x98,(uint16_t)k);o.w<uint16_t>(0x9A,(uint16_t)k);o.w<uint64_t>(0xA0,0);Box all=kb[0];for(auto&b:kb)for(int e=0;e<3;e++)all.lo[e]=min(all.lo[e],b.lo[e]),all.hi[e]=max(all.hi[e],b.hi[e]);head(o,0,all);p=B+o.put(&base[g0],32);o.w(8,p);o.d.resize((o.d.size()+15)/16*16+16);if(o.d.size()>0x10000)o.d.resize((o.d.size()+0xFFFF)/0x10000*0x10000);
  uint32_t hd[4]={0x38435352,0x1F2F,2u|(uint32_t)o.d.size(),15};char f[500];wchar_t file[1100];swprintf(file,1100,L"%s\\hash_%016llx.zbn",O_,(unsigned long long)j.n);FILE*g=(_wremove(file),_wfopen(file,L"wb"));if(!g){bad++;continue;}fwrite(hd,1,16,g);fwrite(o.d.data(),1,o.d.size(),g);fclose(g);bytes+=o.d.size();sprintf(f,"%016llx %.3f %.3f %.3f %.3f %.3f %.3f",(unsigned long long)j.n,all.lo[0],all.lo[1],all.lo[2],all.hi[0],all.hi[1],all.hi[2]);log[i]=f;}});
 for(auto&t:T)t.join();FILE*g=_wfopen(boxes_,L"w");if(!g)return -1;for(auto&l:log)if(!l.empty())fprintf(g,"%s\n",l.c_str());fclose(g);return bad?-2:(int)(js.size()-none);}
// One part of the land, a point a metre from x0, y0 (the world's metres): a flat sea bed of golden sand with the plan's strokes on it. f, fp: a field's number east and north (64 m each, from the world's middle); add: metres,
// p: golden sand, mossy sand, fresh grass, how much. W: fresh grass, mossy sand, jungle leaves, 255 (the rest is golden sand). -> the highest point
extern "C" __declspec(dllexport) float part_land(float*H,uint8_t*W,int w,int h,int x0,int y0,float flat,int n,const int32_t*f,const float*add,int np,const int32_t*fp,const uint8_t*p){
 float top=flat;for(size_t i=0;i<(size_t)w*h;i++){H[i]=flat;W[4*i]=W[4*i+1]=W[4*i+2]=0;W[4*i+3]=255;}
 for(int k=0;k<n;k++)for(int v=0;v<64;v++)for(int u=0;u<64;u++){int x=64*f[2*k]+u-x0,y=64*f[2*k+1]+v-y0;if(x<0||y<0||x>=w||y>=h)continue;float&z=H[(size_t)y*w+x];z+=add[4096*(size_t)k+64*v+u];top=max(top,z);}
 for(int k=0;k<np;k++)for(int v=0;v<64;v++)for(int u=0;u<64;u++){const uint8_t*q=p+4*(4096*(size_t)k+64*v+u);int a=q[3],x=64*fp[2*k]+u-x0,y=64*fp[2*k+1]+v-y0;if(!a||x<0||y<0||x>=w||y>=h)continue;
  uint8_t*o=W+4*((size_t)y*w+x);const int was[3]={255-o[0]-o[1]-o[2],o[1],o[0]};int now[3];for(int i=0;i<3;i++)now[i]=(was[i]*(255-a)+q[i]*a+127)/255;while(now[0]+now[1]+now[2]>255){int i=0;for(int j=1;j<3;j++)if(now[j]>now[i])i=j;--now[i];}
  o[0]=(uint8_t)now[2];o[1]=(uint8_t)now[1];o[2]=(uint8_t)(255-now[0]-now[1]-now[2]);}
 return top;}
// The lakes above the sea in that part of the land: n rectangles of (west, south, east, north, how high the water stands), whole metres. In them the land counts from the water on afterwards, so what is under water lies below 0.3 like the sea's bed. Round them, 12 m wide, the dry land does so too: the masks are made of squares of 8 m, and the shore would have steps
extern "C" __declspec(dllexport) void part_lakes(float*H,int w,int h,int x0,int y0,int n,const double*b){
 const int M=12;vector<float>up((size_t)w*h);for(int k=0;k<n;k++,b+=5){const int a0=(int)b[0]-x0,a1=(int)b[2]-x0,c0=(int)b[1]-y0,c1=(int)b[3]-y0;for(int y=max(0,c0-M);y<min(h,c1+M+1);y++)for(int x=max(0,a0-M);x<min(w,a1+M+1);x++){
  const size_t i=(size_t)y*w+x;if((x<a0||x>a1||y<c0||y>c1)&&H[i]<b[4])continue;up[i]=max(up[i],(float)(b[4]-.3));}}
 for(size_t i=0;i<up.size();i++)H[i]-=up[i];}
// points of each field that hold something: metres (kind 0) or paint (kind 1)
extern "C" __declspec(dllexport) void count_points(int n,const void*d,int kind,int32_t*o){for(int k=0;k<n;k++){o[k]=0;for(int i=0;i<4096;i++)o[k]+=kind?((const uint8_t*)d)[4*(4096*(size_t)k+i)+3]!=0:((const float*)d)[4096*(size_t)k+i]!=0;}}
// One 1,024 m square of the in-game map from a part of the land that reaches 640 m further on every side (H, W: 2,304 x 2,304 points, a point a metre): eight masks of 145 x 145 dots, 8 m apart, the first one 64 m south-west of the
// square's corner: land, ring 1 to 3 of paler water round it, sand, woods; 128 and more = inside. Z: 37 x 37 heights, 32 m apart. -> 0 nothing to draw, 1 only water, 2 land
extern "C" __declspec(dllexport) int map_square(const float*H,const uint8_t*W,uint8_t*out,float*Z){
 const int S=2304,N=288;static const double RING[3]={80,210,550};vector<float>h((size_t)N*N),d((size_t)N*N);auto C=[&](int i){return min(S-1,max(0,i));};
 for(int j=0;j<N;j++)for(int i=0;i<N;i++){double t=0;for(int b=-4;b<4;b++)for(int a=-4;a<4;a++)t+=H[(size_t)C(8*j+b)*S+C(8*i+a)];h[(size_t)j*N+i]=(float)(t/64);}
 // metres to the nearest land, exact between the dots
 vector<int>q((size_t)N*N);const int none=1<<14;bool any=false;for(int i=0;i<N;i++){for(int j=0;j<N;j++){bool l=h[(size_t)j*N+i]>.3f;any|=l;q[j*N+i]=l?0:j?min(none,q[(j-1)*N+i]+1):none;}for(int j=N-2;j>=0;j--)q[j*N+i]=min(q[j*N+i],q[(j+1)*N+i]+1);}if(!any)return 0;
 for(int j=72;j<72+145;j++)for(int i=72;i<72+145;i++){double b=1e18;for(int k=0;k<N;k++)if(q[j*N+k]<none){double u=k-i,v=q[j*N+k];b=min(b,u*u+v*v);}d[j*N+i]=(float)(8*sqrt(b));}
 int kind=0;auto put=[](double v){return (uint8_t)max(0.0,min(255.0,floor(127.5+v+.5)));};
 for(int j=0;j<145;j++)for(int i=0;i<145;i++){int k=(j+72)*N+i+72,o=j*145+i;double z=h[k];out[o]=put((z-.3)*40);for(int r=0;r<3;r++)out[(r+1)*21025+o]=put((RING[r]-d[k])*4);
  double g=0,m=0,u=0;for(int b=-12;b<12;b+=2)for(int a=-12;a<12;a+=2){const uint8_t*w=W+4*((size_t)C(8*(j+72)+b)*S+C(8*(i+72)+a));g+=w[0];m+=w[1];u+=w[2];}g/=144;m/=144;u/=144;out[4*21025+o]=put((255-g-u-127.5)*3);out[5*21025+o]=put((u-127.5)*3);
  if(i>=8&&j>=8&&i<=136&&j<=136){if(d[k]<560)kind=max(kind,1);if(z>.2)kind=2;}}
 for(int j=0;j<37;j++)for(int i=0;i<37;i++){double t=0;for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++)t+=max(0.f,h[(size_t)(72+4*j+b)*N+72+4*i+a]);Z[37*j+i]=(float)(t/9);}
 return kind;}
