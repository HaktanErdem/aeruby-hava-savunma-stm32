#include <stdio.h>
#include <string.h>
#include <math.h>
#include "komut.h"
#include "pid.h"
#include "odak.h"
#include "step_motor.h"
#include "lidar.h"
int hata=0;
#define KONTROL(k,m) do{ if(!(k)){ printf("HATA: %s (satir %d)\n", m, __LINE__); hata++; } }while(0)

static Komut_t besle(KomutAyirici_t *a, const char *s, int *adet){
  Komut_t k; memset(&k,0,sizeof k); *adet=0;
  for(const char*p=s;*p;p++){ Komut_t t; if(KomutAyirici_Bayt(a,(uint8_t)*p,&t)){k=t;(*adet)++;} }
  return k;
}
static uint8_t xorcs(const char*s){uint8_t c=0; while(*s) c^=(uint8_t)*s++; return c;}

int main(void){
  KomutAyirici_t a; KomutAyirici_Baslat(&a); int n; Komut_t k;
  k=besle(&a,"$HEDEF,-120,45\r\n",&n); KONTROL(n==1&&k.tip==KOMUT_HEDEF&&k.arguman[0]==-120&&k.arguman[1]==45,"HEDEF");
  k=besle(&a,"$LAZER,80\n",&n); KONTROL(n==1&&k.tip==KOMUT_LAZER&&k.arguman[0]==80,"LAZER");
  k=besle(&a,"$RESET_OK\r\n",&n); KONTROL(n==1&&k.tip==KOMUT_RESET_OK,"RESET_OK");
  k=besle(&a,"$ARM\n$DISARM\n",&n); KONTROL(n==2&&k.tip==KOMUT_DISARM,"iki komut");
  k=besle(&a,"$HEDEF,10\n",&n); KONTROL(n==1&&k.tip==KOMUT_GECERSIZ,"eksik arguman");
  k=besle(&a,"$HEDEF,1,2,3\n",&n); KONTROL(n==1&&k.tip==KOMUT_GECERSIZ,"fazla arguman");
  k=besle(&a,"$HEDEF,1x,2\n",&n); KONTROL(n==1&&k.tip==KOMUT_GECERSIZ,"bozuk sayi");
  k=besle(&a,"$HEDEF,,2\n",&n); KONTROL(n==1&&k.tip==KOMUT_GECERSIZ,"bos arguman");
  k=besle(&a,"$ATES\n",&n); KONTROL(n==1&&k.tip==KOMUT_GECERSIZ,"bilinmeyen");
  k=besle(&a,"cop$EV\n",&n); KONTROL(n==1&&k.tip==KOMUT_EV,"$ ile senkron");
  k=besle(&a,"\r\n\n",&n); KONTROL(n==0,"bos satir");
  char uzun[200]; memset(uzun,'A',150); uzun[0]='$'; uzun[150]='\n'; uzun[151]=0;
  k=besle(&a,uzun,&n); KONTROL(n==1&&k.tip==KOMUT_GECERSIZ,"tasma");
  k=besle(&a,"$DUR\n",&n); KONTROL(n==1&&k.tip==KOMUT_DUR,"tasma sonrasi toparlanma");
  char buf[64]; snprintf(buf,64,"$HEDEF,3,-4*%02X\n",xorcs("HEDEF,3,-4"));
  k=besle(&a,buf,&n); KONTROL(n==1&&k.tip==KOMUT_HEDEF&&k.arguman[1]==-4,"checksum dogru");
  snprintf(buf,64,"$HEDEF,3,-4*%02X\n",xorcs("HEDEF,3,-4")^1);
  k=besle(&a,buf,&n); KONTROL(n==1&&k.tip==KOMUT_GECERSIZ,"checksum yanlis");
  k=besle(&a,"$HEDEF,99999999999,1\n",&n); KONTROL(n==1&&k.tip==KOMUT_GECERSIZ,"sayi sinir");
  KONTROL(strcmp(Komut_Isim(KOMUT_ODAK),"ODAK")==0,"isim");

  float x=Odak_SanalKaynakKonumu(); KONTROL(fabsf(x+225.0f)<0.01f,"sanal kaynak -225");
  KONTROL(fabsf(Odak_Mercek2Konumu(4895.0f)-95.0f)<0.01f,"4895mm -> 95mm (rapor Sekil 16)");
  float m6=Odak_Mercek2Konumu(6016.0f); KONTROL(fabsf(m6-91.0f)<0.02f,"6016mm -> 91mm (rapor Sekil 17)");
  KONTROL(Odak_Mercek2Konumu(1000.0f)==95.0f,"yakin -> sinir 95");
  KONTROL(Odak_Mercek2Konumu(12000.0f)==91.0f,"uzak -> sinir 91");
  KONTROL(fabsf(Odak_ServoAcisi(95.0f))<0.01f && fabsf(Odak_ServoAcisi(91.0f)-180.0f)<0.01f,"servo aci");
  KONTROL(Odak_ServoDarbeUs(0)==500 && Odak_ServoDarbeUs(90)==1500 && Odak_ServoDarbeUs(180)==2500,"darbe");
  printf("Odak tablosu:\n");
  for(int d=4800; d<=6200; d+=200){ float p=Odak_Mercek2Konumu((float)d); printf("  %5d mm -> mercek2 %.2f mm, servo %.1f derece, %u us\n",d,p,Odak_ServoAcisi(p),Odak_ServoDarbeUs(Odak_ServoAcisi(p))); }

  PID_t pid; PID_Baslat(&pid,1.0f,0.2f,0.0f,1200.0f,500.0f,1e9f);
  KONTROL(fabsf(PID_Hesapla(&pid,100.0f,0.033f)-(100.0f+0.2f*3.3f))<0.01f,"PID ilk");
  for(int i=0;i<10000;i++) PID_Hesapla(&pid,5000.0f,0.033f);
  KONTROL(pid.integral<=500.0f,"integral siniri");
  KONTROL(PID_Hesapla(&pid,5000.0f,0.033f)==1200.0f,"cikis siniri");
  KONTROL(PID_Hesapla(&pid,1.0f,0.0f)==0.0f,"dt=0");

  GPIO_TypeDef port={0}; StepMotor_t m;
  StepMotor_Baslat(&m,&port,1,&port,2,&port,4,&port,8,-10,10);
  KONTROL(port.ODR==0,"baslangicta bobinler kapali");
  StepMotor_HizAyarla(&m,1000); for(int i=0;i<100;i++) StepMotor_Tick(&m);
  KONTROL(m.konum==0,"etkin degilken adim yok");
  StepMotor_Etkinlestir(&m); KONTROL(port.ODR==1&&m.hiz==0,"etkinlestirmede faz0 enerjili, hiz sifir");
  StepMotor_HizAyarla(&m,1000);
  int adim=0; for(int i=0;i<1000;i++) adim+=StepMotor_Tick(&m);
  KONTROL(m.konum==10&&adim==10,"ust sinirda dur");
  StepMotor_HizAyarla(&m,-3000); KONTROL(m.hiz==-STEP_MAKS_HIZ,"hiz siniri");
  for(int i=0;i<10000;i++) StepMotor_Tick(&m);
  KONTROL(m.konum==-10,"alt sinir");
  StepMotor_Baslat(&m,&port,1,&port,2,&port,4,&port,8,-100000,100000); StepMotor_Etkinlestir(&m);
  StepMotor_HizAyarla(&m,333); adim=0; for(int i=0;i<STEP_TICK_FREKANS*3;i++) adim+=StepMotor_Tick(&m);
  KONTROL(adim==999,"333 adim/s x 3 s = 999 adim");
  uint8_t gor[16]={0}; 
  for(int f=0;f<8;f++){ uint8_t d=StepMotor_FazDeseni((uint8_t)f); uint8_t A=(d>>2)&3, B=d&3; KONTROL(A!=3&&B!=3,"ayni anda IN1=IN2=1 (fren) olmamali"); gor[d]++; 
    uint8_t s=StepMotor_FazDeseni((uint8_t)(f+1)); int deg=__builtin_popcount(d^s); KONTROL(deg==1,"ardisik fazlarda tek pin degismeli"); }
  for(int i=0;i<16;i++) KONTROL(gor[i]<=1,"fazlar benzersiz");
  StepMotor_HizAyarla(&m,500); for(int i=0;i<50;i++) StepMotor_Tick(&m);
  StepMotor_Serbest(&m); KONTROL(port.ODR==0&&m.etkin==0&&m.hiz==0,"serbest birak");

  uint8_t ham[7]={0x01,0x00,0x2C,0x01,0xC8,0x00,0x07}; uint16_t mes,guc; uint8_t mod;
  KONTROL(Lidar_Coz(ham,&mes,&guc,&mod)==1&&mes==300&&guc==200&&mod==7,"lidar coz");
  ham[0]=0; KONTROL(Lidar_Coz(ham,&mes,&guc,&mod)==0,"trigger 0");
  ham[0]=1; ham[4]=10; KONTROL(Lidar_Coz(ham,&mes,&guc,&mod)==0,"zayif sinyal");
  ham[4]=200; ham[2]=0xFF; ham[3]=0xFF; KONTROL(Lidar_Coz(ham,&mes,&guc,&mod)==0,"0xFFFF");
  ham[2]=20; ham[3]=0; KONTROL(Lidar_Coz(ham,&mes,&guc,&mod)==0,"kor bolge");

  printf(hata? "\n%d HATA\n" : "\nTUM TESTLER GECTI\n", hata);
  return hata;
}
