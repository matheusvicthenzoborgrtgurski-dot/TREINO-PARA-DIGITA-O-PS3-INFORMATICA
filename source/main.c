/* PS3 TYPING MASTER - native PSL1GHT prototype */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <ppu-types.h>
#include <io/pad.h>
#include <io/kb.h>
#include <io/mouse.h>
#include <sysutil/sysutil.h>
#include "fb.h"
#include "font.h"
#include "ui_image.h"

static const char FONT_INDEX[] = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-.:/!?";

static const unsigned char FONT_GLYPHS[][7] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, /* space */
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, /* 0 */
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}, /* 1 */
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, /* 2 */
    {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}, /* 3 */
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, /* 4 */
    {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}, /* 5 */
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, /* 6 */
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}, /* 7 */
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, /* 8 */
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}, /* 9 */
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* A */
    {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}, /* B */
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, /* C */
    {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}, /* D */
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, /* E */
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}, /* F */
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}, /* G */
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* H */
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}, /* I */
    {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}, /* J */
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}, /* K */
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}, /* L */
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, /* M */
    {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}, /* N */
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* O */
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}, /* P */
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}, /* Q */
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}, /* R */
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}, /* S */
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}, /* T */
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* U */
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}, /* V */
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}, /* W */
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}, /* X */
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}, /* Y */
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}, /* Z */
    {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}, /* - */
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}, /* . */
    {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}, /* : */
    {0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10}, /* / */
    {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}, /* ! */
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04}, /* ? */
};


#define GLYPH_W 5
#define GLYPH_H 7
#define GLYPH_ADV 6
static int sw=1280,sh=720,page=0,selected=0,paused=0;
static char typed[512]; static unsigned short typed_xp[512]; static int typed_len=0,keyboard_ok=0;
static unsigned int hits=0,mistakes=0,xp=0,combo=0,best_combo=0;
static unsigned int total_keys=0,level=1,trophies=0,theme=0,academy_step=0;
static unsigned int session_frames=0;
static int font_status=-99;
static UiImage dashboard_background;
static UiImage cursor_image;
static unsigned int ui_frame=0;
static int mouse_ok=0,mouse_x=640,mouse_y=360,mouse_buttons=0,mouse_visible=1,mouse_exit_requested=0;
static int mouse_init_result=-99,mouse_info_result=-99,mouse_connected=0,mouse_port=-1;
static const char *lessons[]={"ASDF JKL ASDF JKL","F J D K S L A ;","QWERTY UIOP QWERTY","THE QUICK BROWN FOX JUMPS OVER THE LAZY DOG","A PRATICA CONSTANTE MELHORA SUA DIGITACAO"};
static const u32 accents[]={0x005BE3D0,0x0000D7FF,0x00B58CFF,0x00FFB45C};
static void save_progress(void){FILE *f=fopen("/dev_hdd0/game/TYPING01/USRDIR/progress.dat","wb");if(f){u32 d[6]={0x54595031,xp,level,trophies,theme,academy_step};(void)fwrite(d,sizeof(d),1,f);fclose(f);}}
static void load_progress(void){FILE *f=fopen("/dev_hdd0/game/TYPING01/USRDIR/progress.dat","rb");u32 d[6];if(f){if(fread(d,sizeof(d),1,f)==1&&d[0]==0x54595031){xp=d[1];level=d[2]?d[2]:1;trophies=d[3];theme=d[4]%4;academy_step=d[5];}fclose(f);}}
static void reset_session(void){typed_len=0;typed[0]=0;memset(typed_xp,0,sizeof(typed_xp));hits=mistakes=total_keys=combo=0;session_frames=0;}
static void load_ui_assets(void){
 if(ui_image_load(&dashboard_background,"/dev_hdd0/game/TYPING01_/USRDIR/ui/dashboard-bg.png")!=0)
  (void)ui_image_load(&dashboard_background,"/dev_hdd0/game/TYPING01/USRDIR/ui/dashboard-bg.png");
 if(ui_image_load(&cursor_image,"/dev_hdd0/game/TYPING01_/USRDIR/ui/cursor.png")!=0)
  (void)ui_image_load(&cursor_image,"/dev_hdd0/game/TYPING01/USRDIR/ui/cursor.png");
}

static void rect(u32*p,int x,int y,int w,int h,u32 c){
 int a,b;if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}if(x+w>sw)w=sw-x;if(y+h>sh)h=sh-y;
 for(a=y;a<y+h;a++)for(b=x;b<x+w;b++)p[a*sw+b]=c;
}
static void txt_style(u32*p,int x,int y,int z,u32 c,const char*s,int heading){
 int i,j,k,g;
 unsigned int pixel_size=(unsigned int)(8+7*z);
 if(font_runtime_ready() &&
    font_draw_text(p,sw,sh,x,y,pixel_size,c,s,heading)>=0)
  return;
 /* Fallback bitmap: usado somente se os TTF nao carregarem. */
 for(i=0;s[i];i++){char ch=(char)toupper((unsigned char)s[i]);
  for(g=0;FONT_INDEX[g];g++)if(FONT_INDEX[g]==ch)break;
  if(!FONT_INDEX[g]){x+=GLYPH_ADV*z;continue;}
  for(j=0;j<7;j++)for(k=0;k<5;k++)
   if(FONT_GLYPHS[g][j]&(1<<(4-k)))rect(p,x+k*z,y+j*z,z,z,c);
  x+=GLYPH_ADV*z;
 }
}
static void txt(u32*p,int x,int y,int z,u32 c,const char*s){
 txt_style(p,x,y,z,c,s,0);
}
static void txt_heading(u32*p,int x,int y,int z,u32 c,const char*s){
 txt_style(p,x,y,z,c,s,0);
}

static void panel(u32*p,int x,int y,int w,int h,int active){
 rect(p,x+3,y+4,w,h,0x00030610);rect(p,x,y,w,h,active?0x001B2A43:0x00101A2B);
 rect(p,x,y,w,2,active?accents[theme]:0x0033445D);rect(p,x,y+h-2,w,2,0x00202D43);
 rect(p,x,y,2,h,0x00202D43);rect(p,x+w-2,y,2,h,0x00202D43);
 if(active)rect(p,x+2,y+2,4,h-4,accents[theme]);
}
/* Cartao de menu com foco mais evidente, sem alterar a navegacao. */
static void menu_panel(u32*p,int x,int y,int w,int h,int active){
 int pulse=(int)(ui_frame%48);
 int lift=0;
 if(pulse>24)pulse=48-pulse;
 if(active){
  /* Elevacao curta e brilho pulsante, animados sem alterar a navegacao. */
  lift=pulse/12;
  panel(p,x,y-lift,w,h,active);
  rect(p,x+8,y-lift+5,w-16,1,accents[theme]);
  rect(p,x+8,y-lift+h-6,w-16,1,0x004B7890);
  rect(p,x+w-12,y-lift+18,2,29,accents[theme]);
  rect(p,x+w-18,y-lift+24,2,17,0x004B7890);
  rect(p,x+2,y-lift+2,2+(pulse/4),h-4,accents[theme]);
 }else{
  panel(p,x,y,w,h,0);
 }
}
/* Cartoes do painel: elevacao curta e brilho leve no foco. */
static void dashboard_card(u32*p,int x,int y,int w,int h,int active,const char*title,const char*line1,const char*line2){
 int pulse=(int)(ui_frame%40),lift;
 if(pulse>20)pulse=40-pulse;
 lift=active?(pulse/7):0;
 panel(p,x,y-lift,w,h,active);
 if(active){
  rect(p,x+10,y-lift+5,w-20,2,accents[theme]);
  rect(p,x+10,y-lift+h-7,w-20,1,0x004B7890);
  rect(p,x+w-5,y-lift+12,2,h-24,accents[theme]);
  rect(p,x+2,y-lift+2,2,h-4,accents[theme]);
 }
 txt(p,x+20,y-lift+20,2,active?accents[theme]:0x00D5DCEC,title);
 txt(p,x+20,y-lift+58,1,0x00D5DCEC,line1);
 txt(p,x+20,y-lift+81,1,0x008A9AB5,line2);
}
static void keyrow(u32*p,int x,int y,const char*s,int z){
 int i;for(i=0;s[i];i++){rect(p,x+i*z*8,y,z*7,z*7,0x002A3850);rect(p,x+i*z*8,y,z*7,2,accents[theme]);txt(p,x+i*z*8+2*z,y+z,z,0x00F3F6FF,(char[]){s[i],0});}
}
static void draw_cursor(u32*p){
 if(cursor_image.rgba!=NULL)
  ui_image_draw_at(&cursor_image,p,sw,sh,mouse_x,mouse_y,38,40);
 else{
  int x=mouse_x,y=mouse_y,k;
  for(k=0;k<13;k++){
   int yy=y+k;
   int w=(k<8)?1+(k/2):5-(k-8);
   if(yy>=0&&yy<sh){rect(p,x+k/2,yy,w+2,1,0x00000000);rect(p,x+k/2+1,yy,w,1,0x00F3F6FF);}
  }
  rect(p,x+4,y+10,5,2,0x00070B16);
 }
}
static void draw(int n){
 u32*p=fb_buffer_ptr(n);int i,y=190;char st[96];const char*target;int fs_a=-1,fs_b=-1,fs_c=-1;
 if(!p)return;
 for(i=0;i<sh;i++){u32 v=(u32)(i*7/(sh?sh:1));rect(p,0,i,sw,1,0x00070B16u+(v<<16)+(v<<8)+(v/2));}
 if(page==0 && dashboard_background.rgba!=NULL)
  ui_image_draw_cover(&dashboard_background,p,sw,sh);
 rect(p,0,0,sw,7,0x009B62FF);rect(p,0,7,sw,2,0x003A285A);
 if(page==0){
  const char*names[]={"INICIO","TREINO LIVRE","GUIA DE DEDOS","ACADEMIA","TROFEUS","CONFIGURACOES","SAIR"};
  const char*sub[]={"Visao geral do seu treinamento","Pratique letras, palavras e frases","Veja o posicionamento das maos","Avance pelas licoes por etapas","Acompanhe suas conquistas","Personalize a aparencia"};
  int side=sw/5; if(side<220)side=220; if(side>300)side=300;
  int right=sw/5; if(right<220)right=220; if(right>300)right=300;
  int cx=side+28,cw=sw-side-right-56;
  int cardw=(cw-22)/2;
  int nav_y=145,nav_h=55;
  /* Barra lateral fixa */
  rect(p,0,0,side,sh,0x00100D1B);
  rect(p,side-2,0,2,sh,0x003A285A);
  txt_heading(p,28,34,3,0x00F3F6FF,"TYPING");
  txt(p,30,70,1,accents[theme],"MASTER / PS3");
  rect(p,24,108,side-48,2,0x0033445D);
  for(i=0;i<6;i++){
   int yy=nav_y+i*nav_h;
   menu_panel(p,18,yy,side-36,46,i==selected);
   txt(p,38,yy+14,2,i==selected?accents[theme]:0x00D5DCEC,names[i+1]);
  }
  rect(p,24,sh-76,side-48,1,0x0033445D);
  txt(p,30,sh-54,1,0x008A9AB5,"START: PAUSAR");
  /* Cabecalho e painel central */
  txt_heading(p,cx,35,4,0x00F3F6FF,"PAINEL INICIAL");
  txt(p,cx,82,1,0x008A9AB5,"BEM-VINDO AO SEU ESPACO DE TREINAMENTO");
  panel(p,cx,118,cw,142,1);
  txt(p,cx+24,143,3,accents[theme],"PRONTO PARA TREINAR?");
  txt(p,cx+24,184,2,0x00F3F6FF,"Evolua no seu ritmo e acompanhe seu progresso.");
  txt(p,cx+24,218,1,0x008A9AB5,"ESCOLHA UMA ATIVIDADE NO MENU OU NOS CARTOES ABAIXO");
  /* Cartoes de acesso rapido com animacao de foco */
  dashboard_card(p,cx,282,cardw,112,selected==0,"TREINO LIVRE","Letras, palavras e frases","Pratique sem pressa");
  dashboard_card(p,cx+cardw+22,282,cardw,112,selected==1,"GUIA DE DEDOS","Posicao correta das maos","Conheca cada fileira");
  dashboard_card(p,cx,410,cardw,112,selected==2,"ACADEMIA","Licoes por etapas","Desbloqueie novos desafios");
  dashboard_card(p,cx+cardw+22,410,cardw,112,selected==3,"TROFEUS","Suas conquistas","Acompanhe sua evolucao");
  /* Painel direito: perfil e progresso */
  int rx=sw-right+18,rw=right-36;
  panel(p,rx,118,rw,178,0);
  txt(p,rx+18,140,2,0x00F3F6FF,"SEU PERFIL");
  rect(p,rx+18,176,42,42,0x003A285A);
  txt(p,rx+30,190,2,accents[theme],"P");
  txt(p,rx+72,180,1,0x00F3F6FF,"JOGADOR");
  txt(p,rx+72,201,1,0x008A9AB5,"PS3 TYPING MASTER");
  rect(p,rx+18,238,rw-36,1,0x0033445D);
  snprintf(st,sizeof(st),"NIVEL %u",level);txt(p,rx+18,252,2,0x00D69AFF,st);
  panel(p,rx,314,rw,150,0);
  txt(p,rx+18,336,2,0x00F3F6FF,"PROGRESSO");
  snprintf(st,sizeof(st),"%u XP",xp);txt(p,rx+18,376,3,0x00D69AFF,st);
  snprintf(st,sizeof(st),"%u TROFEUS",trophies);txt(p,rx+18,418,1,0x008A9AB5,st);
  rect(p,rx+18,443,rw-36,5,0x00202D43);
  rect(p,rx+18,443,(int)((rw-36)*(xp%(level*100))/(level*100)),5,accents[theme]);
  panel(p,rx,482,rw,70,0);
  txt(p,rx+16,499,1,0x005BE3A4,"SALVAMENTO LOCAL");
  txt(p,rx+16,522,1,0x008A9AB5,"PROGRESSO PRESERVADO");
  /* Rodape com comandos do controle */
  rect(p,side,sh-42,sw-side,1,0x0033445D);
  txt(p,side+22,sh-27,1,0x008A9AB5,"SETAS: NAVEGAR   X/ENTER: ABRIR   CIRCULO: VOLTAR   START: PAUSAR");
  if(font_status!=0){snprintf(st,sizeof(st),"FONTE ERRO %d",-font_status);txt(p,cx,sh-62,1,0x00FF8A9B,st);}
  snprintf(st,sizeof(st),"MOUSE INIT:%s  INFO:%d  CONECTADOS:%d  PORTA:%d",mouse_ok?"OK":"ERRO",mouse_info_result,mouse_connected,mouse_port);
  txt(p,cx,sh-82,1,mouse_ok?0x005BE3A4:0x00FF8A9B,st);
 }else if(page==1||page==3){
  int is_academy=(page==3);target=lessons[is_academy?(academy_step%5):0];
  txt_heading(p,52,30,4,0x00F3F6FF,is_academy?"ACADEMIA":"TREINO LIVRE");
  txt(p,55,78,2,accents[theme],is_academy?"DESAFIO POR ETAPAS":"PRATIQUE NO SEU RITMO");
  panel(p,52,122,sw-104,112,0);txt(p,78,143,2,0x008A9AB5,"TEXTO DO EXERCICIO");txt(p,78,180,4,0x00F3F6FF,target);
  panel(p,52,252,sw-104,206,1);txt(p,78,272,2,accents[theme],"SUA DIGITACAO");
  rect(p,72,308,sw-144,128,0x000B1222);rect(p,72,308,sw-144,2,0x003A285A);
  {int start=typed_len>42?typed_len-42:0;char view[64];int count=typed_len-start;if(count>48)count=48;memcpy(view,typed+start,(size_t)count);view[count]=0;txt(p,90,326,3,0x005BE3A4,view);}
  panel(p,52,480,sw/3-45,92,0);panel(p,sw/3+20,480,sw/3-45,92,0);panel(p,2*sw/3-5,480,sw/3-47,92,0);
  snprintf(st,sizeof(st),"%u",hits);txt(p,82,495,3,0x005BE3A4,st);txt(p,82,540,1,0x008A9AB5,"ACERTOS");
  snprintf(st,sizeof(st),"%u",mistakes);txt(p,sw/3+50,495,3,0x00FF8A9B,st);txt(p,sw/3+50,540,1,0x008A9AB5,"ERROS");
  {unsigned accuracy=total_keys?(hits*100)/total_keys:100;snprintf(st,sizeof(st),"%u%%",accuracy);txt(p,2*sw/3+25,495,3,accents[theme],st);txt(p,2*sw/3+25,540,1,0x008A9AB5,"PRECISAO");}
  {unsigned wpm=session_frames?(hits*720)/session_frames:0;snprintf(st,sizeof(st),"WPM: %u     COMBO: %u     XP: %u",wpm,combo,xp);txt(p,58,590,2,0x00D69AFF,st);}
  txt(p,58,sh-35,1,0x008A9AB5,"ENTER: PROXIMO TEXTO / REINICIAR  BACKSPACE: APAGAR  ESC/CIRCULO: VOLTAR");
 }else if(page==2){
  txt_heading(p,52,30,4,0x00F3F6FF,"GUIA DE DEDOS");txt(p,55,78,2,accents[theme],"MAPA DE POSICIONAMENTO ABNT2");
  panel(p,48,122,sw-96,470,0);txt(p,78,150,3,0x00F3F6FF,"POSICAO BASE DAS MAOS");
  {const u32 c[8]={0x00FF8A9B,0x00FFB45C,0x00F5D76E,0x005BE3A4,0x0000D7FF,0x007D9CFF,0x00B58CFF,0x00E18CFF};const char*l[8]={"MINIMO E","ANELAR E","MEDIO E","INDICADOR E","INDICADOR D","MEDIO D","ANELAR D","MINIMO D"};for(i=0;i<8;i++){int x=78+(i%4)*274;int yy=205+(i/4)*42;rect(p,x,yy,18,18,c[i]);txt(p,x+28,yy+3,1,0x00F3F6FF,l[i]);}}
  txt_heading(p,78,310,2,accents[theme],"FILEIRA SUPERIOR");keyrow(p,110,345,"Q W E R T Y U I O P",3);
  txt_heading(p,78,405,2,accents[theme],"FILEIRA CENTRAL");keyrow(p,110,438,"A S D F G H J K L",3);
  txt_heading(p,78,498,2,accents[theme],"FILEIRA INFERIOR");keyrow(p,170,530,"Z X C V B N M",3);
  txt(p,58,sh-35,1,0x008A9AB5,"CIRCULO: VOLTAR");
 }else if(page==4){
  txt_heading(p,52,38,4,0x00F3F6FF,"TROFEUS");panel(p,52,145,sw-104,390,0);
  txt(p,86,190,3,0x00D69AFF,"GALERIA DE CONQUISTAS");snprintf(st,sizeof(st),"CONQUISTAS: %u",trophies);txt(p,86,260,2,0x00F3F6FF,st);
  txt(p,86,320,2,0x008A9AB5,"BRONZE / PRATA / OURO / PLATINA");txt(p,86,380,2,0x008A9AB5,"COMPLETE AS AULAS PARA DESBLOQUEAR");
  txt(p,58,sh-35,1,0x008A9AB5,"CIRCULO: VOLTAR");
 }else if(page==5){
  txt_heading(p,52,38,4,0x00F3F6FF,"CONFIGURACOES");panel(p,52,145,sw-104,390,1);
  txt(p,86,190,3,accents[theme],"COR DE DESTAQUE");snprintf(st,sizeof(st),"TEMA ATUAL: %u / 4",theme+1);txt(p,86,255,2,0x00F3F6FF,st);
  txt(p,86,320,2,0x008A9AB5,"ENTER OU X: PROXIMA COR");txt(p,86,380,2,0x008A9AB5,"APLICADO IMEDIATAMENTE");
  txt(p,58,sh-35,1,0x008A9AB5,"CIRCULO: VOLTAR");
 }
 if(page!=0){panel(p,sw-174,24,120,40,0);txt(p,sw-155,37,1,accents[theme],"VOLTAR");}
 if(paused){rect(p,sw/2-190,sh/2-55,380,110,0x00101A2B);rect(p,sw/2-190,sh/2-55,380,3,accents[theme]);txt(p,sw/2-90,sh/2-8,3,0x00F3F6FF,"PAUSADO");txt(p,sw/2-150,sh/2+25,1,0x008A9AB5,"START: CONTINUAR");}
 if(mouse_visible)draw_cursor(p);
 fb_present(n);
}
static KbMapping kb_mapping[MAX_KB_PORT_NUM];
static void mouse_back(void){if(page!=0){page=0;paused=0;reset_session();}}
static void mouse_click_action(void){
 if(page==0){
  int side=sw/5;if(side<220)side=220;if(side>300)side=300;
  int idx=(mouse_y-145)/55;
  if(mouse_x>=18&&mouse_x<side-18&&mouse_y>=145&&idx>=0&&idx<6&&mouse_y<145+6*55){
   selected=idx;
   if(selected==5){save_progress();mouse_exit_requested=1;return;}
   page=selected+1;paused=0;reset_session();
  }
  /* Cartoes centrais abrem a atividade correspondente. */
  else{
   int right=sw/5;if(right<220)right=220;if(right>300)right=300;
   int cx=side+28,cw=sw-side-right-56,cardw=(cw-22)/2;
   if(mouse_y>=282&&mouse_y<394&&mouse_x>=cx&&mouse_x<cx+cw){
    if(mouse_x<cx+cardw){selected=0;page=1;}
    else{selected=1;page=2;}
    reset_session();
   }else if(mouse_y>=410&&mouse_y<522&&mouse_x>=cx&&mouse_x<cx+cw){
    if(mouse_x<cx+cardw){selected=2;page=3;}
    else{selected=3;page=4;}
    reset_session();
   }
  }
 }else if(mouse_x>=sw-180&&mouse_x<sw-40&&mouse_y>=18&&mouse_y<75){mouse_back();}
 else if(page==5&&mouse_y>=145&&mouse_y<535){theme=(theme+1)%4;save_progress();}
 else if((page==1||page==3)&&mouse_x>sw-180&&mouse_y<90){paused=!paused;}
}
static void poll_mouse(void){
 mouseInfo info;mouseData data;int old_buttons,i,limit;
 if(!mouse_ok)return;
 memset(&info,0,sizeof(info));
 mouse_info_result=ioMouseGetInfo(&info);
 mouse_connected=(mouse_info_result==0)?(int)info.connected:0;
 mouse_port=-1;
 if(mouse_info_result==0){
  limit=(int)info.max;
  if(limit<1)limit=1;
  if(limit>MAX_MICE)limit=MAX_MICE;
  for(i=0;i<limit;i++)if(info.status[i]){mouse_port=i;break;}
 }
 if(mouse_port<0)return;
 memset(&data,0,sizeof(data));
 if(ioMouseGetData((u32)mouse_port,&data)!=0)return;
 if(!data.update)return;
 mouse_visible=1;
 mouse_x+=(int)data.x_axis*3;mouse_y+=(int)data.y_axis*3;
 if(mouse_x<0)mouse_x=0;if(mouse_y<0)mouse_y=0;
 if(mouse_x>sw-1)mouse_x=sw-1;if(mouse_y>sh-1)mouse_y=sh-1;
 old_buttons=mouse_buttons;mouse_buttons=data.buttons;
 if(data.wheel>0&&page==0&&selected>0)selected--;
 if(data.wheel<0&&page==0&&selected<5)selected++;
 if((mouse_buttons&1)&&!(old_buttons&1))mouse_click_action();
 if((mouse_buttons&2)&&!(old_buttons&2))mouse_back();
 if(page==0){
  int side=sw/5;if(side<220)side=220;if(side>300)side=300;
  int right=sw/5;if(right<220)right=220;if(right>300)right=300;
  int cx=side+28,cw=sw-side-right-56,cardw=(cw-22)/2;
  if(mouse_x>=18&&mouse_x<side-18&&mouse_y>=145&&mouse_y<145+6*55){
   int idx=(mouse_y-145)/55;if(idx>=0&&idx<6)selected=idx;
  }else if(mouse_x>=cx&&mouse_x<cx+cardw&&mouse_y>=282&&mouse_y<394)selected=0;
  else if(mouse_x>=cx+cardw+22&&mouse_x<cx+cw&&mouse_y>=282&&mouse_y<394)selected=1;
  else if(mouse_x>=cx&&mouse_x<cx+cardw&&mouse_y>=410&&mouse_y<522)selected=2;
  else if(mouse_x>=cx+cardw+22&&mouse_x<cx+cw&&mouse_y>=410&&mouse_y<522)selected=3;
 }
}
static void init_kb(void){
 u32 p;
 if(ioKbInit(MAX_KB_PORT_NUM)!=0)return;
 keyboard_ok=1;
 for(p=0;p<MAX_KB_PORT_NUM;p++){
  KbConfig cfg;
  memset(&cfg,0,sizeof(cfg));
  kb_mapping[p]=KB_MAPPING_101;
  if(ioKbGetConfiguration(p,&cfg)==0&&cfg.mapping<=KB_MAPPING_CANADIAN_FRENCH_CANADA)
   kb_mapping[p]=(KbMapping)cfg.mapping;
  (void)ioKbSetReadMode(p,KB_RMODE_PACKET);
  (void)ioKbSetCodeType(p,KB_CODETYPE_RAW);
  (void)ioKbClearBuf(p);
 }
}
static void type_char(u16 c){
 const char*target=(page==3)?lessons[academy_step%5]:lessons[0];
 unsigned short earned=0;
 if(typed_len>=500)return;
 if(c<128)c=(u16)toupper((unsigned char)c);
 if(typed_len<(int)strlen(target)&&c==(u16)target[typed_len]){hits++;earned=5;xp+=5;combo++;if(combo>best_combo)best_combo=combo;if(combo&&combo%10==0){xp+=10;earned+=10;}}
 else{mistakes++;combo=0;}
 total_keys++;typed_xp[typed_len]=earned;typed[typed_len++]=(char)c;typed[typed_len]=0;
 if(typed_len>=(int)strlen(target)){if(page==3){academy_step++;trophies++;xp+=25;}if(xp>=level*100){xp-=level*100;level++;}save_progress();reset_session();}
}
/* Trata a tecla física já separada em código bruto e caractere convertido. */
static void handle_keyboard_key(u16 raw,u16 ch){
 u16 key=(u16)(raw&~KB_KEYPAD);
 int is_enter=(key==KB_RAWKEY_ENTER||key==KB_RAWKEY_KPAD_ENTER||ch==13||ch==10);
 int is_escape=(key==KB_RAWKEY_ESC||key==KB_RAWKEY_ESCAPE||ch==27);
 int is_back=(key==KB_RAWKEY_BS||ch==8||ch==127);
 if(key==KB_RAWKEY_UP_ARROW||ch==0x1001){
  if(page==0&&selected>0)selected--;
  return;
 }
 if(key==KB_RAWKEY_DOWN_ARROW||ch==0x1002){
  if(page==0&&selected<5)selected++;
  return;
 }
 if(key==KB_RAWKEY_LEFT_ARROW){
  if(page==0&&selected>0)selected--;
  else if(page==5){theme=(theme+3)%4;save_progress();}
  return;
 }
 if(key==KB_RAWKEY_RIGHT_ARROW){
  if(page==0&&selected<5)selected++;
  else if(page==5){theme=(theme+1)%4;save_progress();}
  return;
 }
 if(is_escape){
  if(page!=0){page=0;paused=0;reset_session();}
  return;
 }
 if(is_enter){
  if(page==0){
   if(selected==5){save_progress();exit(0);}
   page=selected+1;paused=0;reset_session();
  }else if(page==5){theme=(theme+1)%4;save_progress();}
  else if(page==1||page==3){if(paused)paused=0;else reset_session();}
  return;
 }
 if(is_back){
  if((page==1||page==3)&&typed_len>0){
   const char*target=(page==3)?lessons[academy_step%5]:lessons[0];
   typed_len--;
   if(xp>=typed_xp[typed_len])xp-=typed_xp[typed_len];else xp=0;
   typed_xp[typed_len]=0;typed[typed_len]=0;
   hits=mistakes=total_keys=combo=0;
   {int i;for(i=0;i<typed_len;i++){
    if(i<(int)strlen(target)&&typed[i]==target[i]){hits++;combo++;if(combo>best_combo)best_combo=combo;}
    else{mistakes++;combo=0;}
   }}
   total_keys=typed_len;
  }
  return;
 }
 /* WASD/JKL continuam como alternativa de navegação no menu. */
 if(page==0&&(ch=='w'||ch=='W'||ch=='k'||ch=='K')){if(selected>0)selected--;return;}
 if(page==0&&(ch=='s'||ch=='S'||ch=='j'||ch=='J')){if(selected<5)selected++;return;}
 if(page==1||page==3){
  if(paused)return;
  if(ch>=32&&ch<127)type_char(ch);
 }
}
static void poll_kb(void){
 KbInfo info;
 u32 port;
 if(!keyboard_ok)return;
 memset(&info,0,sizeof(info));
 if(ioKbGetInfo(&info)!=0)return;
 for(port=0;port<MAX_KB_PORT_NUM;port++){
  KbData d;
  int k;
  if(!info.status[port])continue;
  memset(&d,0,sizeof(d));
  if(ioKbRead(port,&d)!=0)continue;
  if(d.nb_keycode<0)d.nb_keycode=0;
  if(d.nb_keycode>MAX_KEYCODES)d.nb_keycode=MAX_KEYCODES;
  for(k=0;k<d.nb_keycode;k++){
   u16 raw=d.keycode[k];
   u16 code;
   if(raw==KB_RAWKEY_NO_EVENT)continue;
   /* No modo RAW, ESC/ENTER/setas têm códigos próprios.
      As demais teclas são convertidas conforme o mapa do teclado conectado. */
   if(raw&KB_RAWDAT)raw=(u16)(raw&~KB_RAWDAT);
   code=ioKbCnvRawCode(kb_mapping[port],d.mkey,d.led,raw);
   handle_keyboard_key(raw,code);
  }
 }
}
int main(void){
 u16 w=0,h=0;padInfo pi;padData pd;unsigned last=0,hold_circle=0;int buf=0,run=1;
 if(fb_init(&w,&h)!=0)return 1;sw=w;sh=h;(void)ioPadInit(1);load_progress();init_kb();mouse_init_result=ioMouseInit(1);mouse_ok=(mouse_init_result==0);if(mouse_ok)(void)ioMouseClearBuf(0);font_status=font_runtime_init();load_ui_assets();draw(buf);
 while(run){memset(&pi,0,sizeof(pi));if(ioPadGetInfo(&pi)==0&&pi.status[0]){
  memset(&pd,0,sizeof(pd));if(ioPadGetData(0,&pd)==0&&pd.len>0){unsigned now=0;
   if(pd.BTN_UP)now|=1;if(pd.BTN_DOWN)now|=2;if(pd.BTN_CROSS)now|=4;if(pd.BTN_CIRCLE)now|=8;if(pd.BTN_START)now|=16;
   if((now&1)&&!(last&1)&&page==0&&selected>0)selected--;
   if((now&2)&&!(last&2)&&page==0&&selected<5)selected++;
   if((now&4)&&!(last&4)){if(page==0){if(selected==5){save_progress();run=0;}else{page=selected+1;reset_session();}}else if(page==5){theme=(theme+1)%4;save_progress();}else if(page==1||page==3)reset_session();}
   if(now&8){hold_circle++;if(hold_circle>=180){save_progress();run=0;}}else{if((last&8)&&page){page=0;paused=0;}hold_circle=0;}
   if((now&16)&&!(last&16)){if(page==1||page==3)paused=!paused;else if(page==0){save_progress();run=0;}}last=now;
  }}
  if(!paused&&(page==1||page==3))session_frames++;
  poll_kb();poll_mouse();if(mouse_exit_requested)run=0;sysUtilCheckCallback();ui_frame++;buf^=1;draw(buf);usleep(16000);
 }
 save_progress();ui_image_free(&dashboard_background);ui_image_free(&cursor_image);font_runtime_shutdown();if(keyboard_ok)(void)ioKbEnd();if(mouse_ok)(void)ioMouseEnd();(void)ioPadEnd();fb_shutdown();return 0;
}
