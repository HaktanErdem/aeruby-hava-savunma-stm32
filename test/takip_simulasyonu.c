#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "pid.h"
#include "step_motor.h"
#define PX_PER_STEP (1920.0/70.0*0.225)
#define GECIKME_MS 100
static float Rampa(float m,float h,float dt){float f=h-m,a=4000.0f*dt; if(f>a)return m+a; if(f<-a)return m-a; return h;}
int main(int argc,char**argv){
  int hareketli = argc>1 && argv[1][0]=='h'; float KP=argc>2?atof(argv[2]):0.6f, KI=argc>3?atof(argv[3]):0.6f, W=argc>4?atof(argv[4]):60.0f;
  GPIO_TypeDef p={0}; StepMotor_t m; StepMotor_Baslat(&m,&p,1,&p,2,&p,4,&p,8,-750,750); StepMotor_Etkinlestir(&m);
  PID_t pid; PID_Baslat(&pid,KP,KI,0.0f,1200.0f,500.0f,W);
  int gecmis[100000]; float hedefHiz=0,hiz=0; int sonHedef=-1000; float maxAsim=0; int yerlesme=-1;
  for(int us100=0; us100<40000; us100++){
    int ms = us100/10;
    double hedefAdim = hareketli ? 150.0 + 40.0*ms/1000.0 : 150.0;
    if(us100%10==0) gecmis[ms]=m.konum;
    if(us100%10==0 && ms%33==0 && ms>=GECIKME_MS){
      int gorulen = gecmis[ms-GECIKME_MS];
      double eskiHedef = hareketli ? 150.0 + 40.0*(ms-GECIKME_MS)/1000.0 : 150.0; int ex = (int)lround((eskiHedef - gorulen)*PX_PER_STEP);
      float dt = (ms-sonHedef)/1000.0f; if(sonHedef<0||dt>0.2f){PID_Sifirla(&pid); dt=0.033f;} sonHedef=ms;
      hedefHiz=PID_Hesapla(&pid,abs(ex)<=5?0.0f:(float)ex,dt);
    }
    if(us100%100==0){ hiz=Rampa(hiz,hedefHiz,0.01f); StepMotor_HizAyarla(&m,(int32_t)hiz); }
    StepMotor_Tick(&m);
    if(us100%10==0){ double h=hedefAdim-m.konum; if(!hareketli && m.konum-150>maxAsim) maxAsim=m.konum-150;
      if(fabs(h)*PX_PER_STEP>15) yerlesme=-1; else if(yerlesme<0) yerlesme=ms; }
    if(us100%2000==0) printf("t=%4d ms konum=%4d hedef=%6.1f hata=%6.1f px hiz=%6.0f\n",ms,m.konum,hedefAdim,(hedefAdim-m.konum)*PX_PER_STEP,hiz);
  }
  printf("%s: asim=%.0f adim, 15px icine yerlesme=%d ms\n", hareketli?"HAREKETLI":"SABIT", maxAsim, yerlesme);
}
