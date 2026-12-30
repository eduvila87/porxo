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
static double E;static int NN;static float PK;static int go(double s){int bad=0;E=0;NN=0;PK=0;for(int i=0;i<s*44100/CH;i++){px_block(L,R);for(int k=0;k<CH;k++){E+=L[k]*L[k];NN++;PK=fmaxf(PK,fabsf(L[k]));if(!(fabsf(L[k])<=1))bad++;}}return bad;}
static void rep(const char*n){int v=0;for(int i=0;i<NV;i++)v+=V[i].on;printf("%-26s rec %d part %d play %d barn %u len %d capes %d n=%d rms %.3f pic %.2f veus %d\n",n,rec,part,st.play,barn,TP[part].len,TP[part].nl,TP[part].l[0].n,sqrt(E/NN),PK,v);}
static void setp(int p){st.pre=p;for(int i=0;i<4;i++)st.k[i]=PRE[p].def[i];}
int main(){px_init();setp(P_BRUTA);st.groove=6;st.bpm=108;st.banda=1;st.roda=5;double bar=4*60./108;go(.2);
 rec_req=1;go(.05);rep("REC: compta");go(bar-.06);rep("abans de l'1");px_note(1,55,100);go(.5);px_note(0,55,0);rep("gravant");
 for(int b=0;b<7;b++){go(bar-.3);px_note(1,60+b,90);go(.3);px_note(0,60+b,0);}go(bar);rep("capa 1 feta");
 for(int i=0;i<TP[0].l[0].n;i++)printf("%d.%d:%d%s ",TP[0].e[0][i].bar,TP[0].e[0][i].tk,TP[0].e[0][i].note&127,TP[0].e[0][i].note&128?"+":"-");puts("");
 int ps[3]={P_ASPRE,P_OOH,P_BANJO};for(int l=0;l<3;l++){setp(ps[l]);rec_req=1;go(bar*8);px_note(1,67,100);go(bar*3);px_note(0,67,0);go(bar*6);rep("una capa mes");}
 rec_req=1;go(.1);printf("plena: msg %d\n",rec_msg);go(bar*8);rep("tot");
 part_want=1;go(bar*4);rep("tornada");go(bar*4);rep("tornada+4");rec_req=1;go(bar*17);rep("tornada: capa buida");part_want=0;go(bar*4.2);rep("estrofa altre cop");
 rec_req=2;go(.1);rep("esborra ultima");st.play=2;go(bar*1.2);rep("final");go(9);rep("silenci");
 st.play=1;go(bar*8);rep("torna a sonar");st.play=0;go(9);rep("parat");
 /* sense banda, llarg lliure */ st.banda=0;TP[0].nl=0;TP[0].len=0;setp(P_ACO);rec_req=1;go(bar);px_note(1,55,100);go(bar*2.6);px_note(0,55,0);rec_req=1;go(.1);rep("lliure");go(bar*2);rep("lliure tancat");go(bar*4);rep("volta");
 st.play=0;go(6);rep("fi");
 /* pallissa */ srand(3);int bad=0;uint8_t h[127]={0};for(int i=0;i<200000;i++){if(rand()%50==0){int n=40+rand()%50;h[n]^=1;px_push(h[n],n,40+rand()%80);}if(rand()%700==0)rec_req=1+(rand()%6==0);if(rand()%1500==0)part_want=rand()&1;if(rand()%1200==0){st.groove=rand()%NGR;st.bpm=80+rand()%140;st.key=rand()%12;st.banda=rand()%2;st.roda=rand()%NRO;band_reset=1;st.arp=rand()%4==0;}if(rand()%2000==0)st.play=rand()%3;if(rand()%900==0){do setp(rand()%NPRE);while(0);st_newpre=1;}px_block(L,R);for(int k=0;k<CH;k++)if(!(fabsf(L[k])<=1))bad++;}
 for(int i=0;i<127;i++)if(h[i]){px_push(0,i,0);px_block(L,R);}st.arp=0;st.play=0;go(14);printf("dolentes %d ",bad);rep("pallissa");}
