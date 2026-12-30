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
int main(int c,char**a){FILE*f;int p,b,i,j;px_init();float out[NPRE][5];
 for(p=0;p<NPRE;p++)for(b=0;b<5;b++){st.pre=p;st_newpre=1;st.k[0]=b*25;for(i=1;i<4;i++)st.k[i]=i>1?0:PRE[p].def[i];memset(V,0,sizeof V);for(i=0;i<1500;i++)px_block(L,R);
  double e=0;int n=0;float pk=0;static const int N[4][3]={{55,62,67},{53,60,64},{57,64,69},{48,55,60}};int one=p==P_VIOLI||p==P_OOH||p==P_AAH||p==P_RASG||p==P_BAIX;
  for(j=0;j<4;j++){for(i=0;i<(one?1:3);i++)px_note(1,p==P_BAT?53+j*2+i*4:p==P_BAIX?N[j][0]-19:N[j][one?2:i],105);
   for(i=0;i<1100;i++){px_block(L,R);float m=0;for(int k=0;k<CH;k++){float y=tlp;(void)y;m+=(L[k]*L[k]);pk=fm_maxf(pk,fm_fabsf(L[k]));}e+=m;n+=CH;}
   for(i=0;i<(one?1:3);i++)px_note(0,p==P_BAT?53+j*2+i*4:p==P_BAIX?N[j][0]-19:N[j][one?2:i],0);for(i=0;i<60;i++)px_block(L,R);}
  float r=sqrt(e/n);if(c>1)printf("%d b%d rms %.3f pk %.2f\n",p,b*25,r,pk);out[p][b]=CAL[p][b]*(p==P_BAT?1:.10f/fm_maxf(r,1e-5f));}
 f=fopen("calib.new","w");fprintf(f,"static const float CAL[NPRE][5]={");for(p=0;p<NPRE;p++){fprintf(f,"{");for(b=0;b<5;b++)fprintf(f,"%.4ff,",fm_clampf(out[p][b],.01f,30));fprintf(f,"},\n");}fprintf(f,"};\n");fclose(f);return 0;}
