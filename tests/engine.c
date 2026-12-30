#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define PLAT_POOL
#define NKEYS 27
static inline int32_t clamp(int32_t v,int32_t a,int32_t b){return v<a?a:v>b?b:v;}
#include "../base/include/fastmath.h"
#include "../app/dsp.h"
static float L[CH],R[CH];
static float B[44100*8];
static float pitch(const float*x,int n,float exp){ /* cents respecte exp Hz, autocorrelacio normalitzada a prop */
 float best=-1,bl=0;float T=44100/exp;int a=(int)(T/1.12f),b=(int)(T*1.12f)+2;static float c[4000];for(int l=a-1;l<=b+1;l++){double s=0,e1=0,e2=0;for(int i=0;i<n;i++){s+=x[i]*x[i+l];e1+=x[i]*x[i];e2+=x[i+l]*x[i+l];}c[l]=s/sqrt(e1*e2+1e-12);}
 for(int l=a;l<=b;l++)if(c[l]>best){best=c[l];bl=l;}int l=bl;float d=(c[l+1]-c[l-1])/(2*(2*c[l]-c[l-1]-c[l+1])+1e-9f);return best<.6f?9999:1200*log2f(T/(bl+d));}
int main(){px_init();int bad=0;
 for(int p=0;p<NPRE;p++){float worst=0,pk=0;int wn=0,nop=0,stuck=0;float mn=9,mx=0;st.pre=p;st_newpre=1;for(int i=0;i<4;i++)st.k[i]=PRE[p].def[i];st.k[0]=p==P_BRUTA||p==P_TRENC||p==P_STBRUT?st.k[0]:0;st.k[2]=0;st.k[3]=0;st.vib=0;
  int base=p==P_BAIX?29:53;for(int i=0;i<600;i++)px_block(L,R);
  for(int k=0;k<27;k+=1){int m=base+k;px_note(1,m,100);int n=0;for(int i=0;i<900;i++){px_block(L,R);for(int j=0;j<CH;j++){B[n++]=L[j]+R[j];if(!(fabsf(L[j])<=1)){bad++;}pk=fmaxf(pk,fabsf(L[j]));}}
   float r=0;for(int i=0;i<n;i++)r+=B[i]*B[i];r=sqrtf(r/n)/2;mn=fminf(mn,r);mx=fmaxf(mx,r);
   if(PRE[p].eng!=E_DRM&&p!=P_RASG&&p!=P_OOH&&p!=P_AAH&&p!=P_VIOLI){float c=pitch(B+13000,4096,440*powf(2,(m-69)/12.f));if(c==9999)nop++;else if(fabsf(c)>fabsf(worst)){worst=c;wn=m;}}
   px_note(0,m,0);for(int i=0;i<1100;i++)px_block(L,R);}
  for(int i=0;i<6000;i++)px_block(L,R);for(int i=0;i<NV;i++)stuck+=V[i].on;
  printf("%2d pitjor %+6.1f cents (nota %d) sense-to %d  rms %.3f..%.3f pic %.2f penjades %d\n",p,worst,wn,nop,mn,mx,pk,stuck);}
 /* pallissa: moltes notes, canvis de preset, roll, ritmes */
 srand(1);uint8_t held[127]={0};st.play=1;for(int i=0;i<400000;i++){if(rand()%40==0){int n=30+rand()%70;held[n]^=1;px_push(held[n],n,20+rand()%107);}if(rand()%900==0){st.pre=rand()%NPRE;st_newpre=1;for(int j=0;j<4;j++)st.k[j]=rand()%101;st.arp=rand()%2;st.groove=rand()%NGR;st.banda=rand()%3>0;st.roda=rand()%NRO;band_reset=1;st.gest=rand()%4>0;st.bpm=60+rand()%140;st.key=rand()%12;st.play=rand()%3;}px_block(L,R);for(int j=0;j<CH;j++)if(!(fabsf(L[j])<=1)||!(fabsf(R[j])<=1))bad++;}
 for(int i=0;i<127;i++)if(held[i])px_push(0,i,0),px_block(L,R);st.play=0;st.arp=0;for(int i=0;i<14000;i++)px_block(L,R);int s=0;for(int i=0;i<NV;i++)s+=V[i].on;printf("pallissa: mostres dolentes %d, veus penjades %d\n",bad,s);
 for(int g=0;g<NGR;g++){st.banda=0;st.gest=1;st.groove=g;st.bpm=GBPM[g];st.play=1;st.pre=P_BAT;for(int i=0;i<300;i++)px_block(L,R);float e=0,pk=0;int n=0;for(int i=0;i<12000;i++){px_block(L,R);for(int j=0;j<CH;j++){e+=L[j]*L[j];pk=fmaxf(pk,fabsf(L[j]));n++;}}printf("ritme %d rms %.3f pic %.2f\n",g,sqrtf(e/n),pk);st.play=0;for(int i=0;i<3000;i++)px_block(L,R);}
}
