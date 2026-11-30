/* PS3 TYPING MASTER - native PSL1GHT prototype */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <ppu-types.h>
#include <io/pad.h>
#include <io/kb.h>
#include <sysutil/sysutil.h>
#include "fb.h"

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
static int sw=1280,sh=720,page=0,selected=0;
static char typed[256]; static int typed_len=0,keyboard_ok=0;
static unsigned int hits=0,mistakes=0,xp=0;
static const char lesson_text[]="ASDF JKL ASDF JKL";

static void rect(u32*p,int x,int y,int w,int h,u32 c){
 int a,b;if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}if(x+w>sw)w=sw-x;if(y+h>sh)h=sh-y;
 for(a=y;a<y+h;a++)for(b=x;b<x+w;b++)p[a*sw+b]=c;
}
static void txt(u32*p,int x,int y,int z,u32 c,const char*s){
 int i,j,k,g;for(i=0;s[i];i++){char ch=(char)toupper((unsigned char)s[i]);
 for(g=0;FONT_INDEX[g];g++)if(FONT_INDEX[g]==ch)break;
 if(!FONT_INDEX[g]){x+=GLYPH_ADV*z;continue;}
 for(j=0;j<7;j++)for(k=0;k<5;k++)if(FONT_GLYPHS[g][j]&(1<<(4-k)))rect(p,x+k*z,y+j*z,z,z,c);
 x+=GLYPH_ADV*z;}
}
/* Draw wrapped text and keep the newest lines visible inside the TV panel. */
static void txt_wrap_scroll(u32*p,int x,int y,int z,u32 color,const char*s,int max_width,int max_lines){
 int i,j,k,g,line=0,col=0,first,total=1;
 int adv=GLYPH_ADV*z, line_h=10*z, max_cols=max_width/adv;
 if(max_cols<1)max_cols=1;
 for(i=0;s[i];i++){
  if(s[i]=='\n'){line++;col=0;total=line+1;continue;}
  if(col>=max_cols){line++;col=0;total=line+1;}
  col++;
 }
 first=total-max_lines;if(first<0)first=0;
 line=0;col=0;
 for(i=0;s[i];i++){
  if(s[i]=='\n'){line++;col=0;continue;}
  if(col>=max_cols){line++;col=0;}
  if(line>=first && line<first+max_lines){
   char ch=(char)toupper((unsigned char)s[i]);
   for(g=0;FONT_INDEX[g];g++)if(FONT_INDEX[g]==ch)break;
   if(FONT_INDEX[g])for(j=0;j<7;j++)for(k=0;k<5;k++)
    if(FONT_GLYPHS[g][j]&(1<<(4-k)))
     rect(p,x+col*adv+k*z,y+(line-first)*line_h+j*z,z,z,color);
  }
  col++;
 }
}
static void panel(u32*p,int x,int y,int w,int h,int active){
 /* Layered panels: subtle depth, thin outline and a crisp focus accent. */
 rect(p,x+4,y+5,w,h,0x00030610);
 rect(p,x,y,w,h,active?0x001B2A43:0x00101A2B);
 rect(p,x,y,w,2,active?0x0000D7FF:0x0033445D);
 rect(p,x,y+h-2,w,2,0x00202D43);
 rect(p,x,y,2,h,0x00202D43);
 rect(p,x+w-2,y,2,h,0x00202D43);
 if(active) rect(p,x+2,y+2,4,h-4,0x009B62FF);
}
static void keyrow(u32*p,int x,int y,const char*s,int z){
 int i;for(i=0;s[i];i++){rect(p,x+i*z*8,y,z*7,z*7,0x002A3850);rect(p,x+i*z*8,y,z*7,2,0x0000BFE8);txt(p,x+i*z*8+2*z,y+z,z,0x00F3F6FF,(char[]){s[i],0});}
}
static void draw(int n){
 u32*p=fb_buffer_ptr(n);int i,y=205;if(!p)return;
 /* Deep navy vertical gradient gives the interface more depth at 720p. */
 for(i=0;i<sh;i++){
  u32 shade=(u32)(i*7/(sh?sh:1));
  u32 color=0x00070B16u+(shade<<16)+(shade<<8)+(shade/2);
  rect(p,0,i,sw,1,color);
 }
 rect(p,0,0,sw,7,0x009B62FF);
 rect(p,0,7,sw,2,0x003A285A);
 if(page==0){
  const char*names[]={"ACADEMIA","GUIA DOS DEDOS","TREINO LIVRE","DESAFIOS"};
  const char*sub[]={"Aulas passo a passo para aprender a digitar.","Posicao correta de cada dedo no teclado.","Pratique com seu teclado USB ou Bluetooth.","Velocidade, precisao e evolucao."};
  txt(p,54,42,5,0x00F3F6FF,"PS3 TYPING MASTER");txt(p,58,91,2,0x0000D7FF,"GAMING EDITION  /  ABNT2 BRASIL");
  rect(p,54,139,sw-108,2,0x0033445D);txt(p,58,164,2,0x008A9AB5,"SEU TREINAMENTO COMeca AQUI");
  for(i=0;i<4;i++){panel(p,54,y+i*105,sw-108,86,i==selected);txt(p,82,y+18+i*105,3,i==selected?0x0000D7FF:0x00F3F6FF,names[i]);txt(p,82,y+53+i*105,1,0x008A9AB5,sub[i]);}
  panel(p,sw-320,42,265,72,0);txt(p,sw-296,58,2,0x005BE3A4,keyboard_ok?"TECLADO OK":"TECLADO OFF");txt(p,sw-296,86,1,0x008A9AB5,"USB / BLUETOOTH");
  txt(p,58,sh-45,1,0x008A9AB5,"W/S OU J/K: NAVEGAR   ENTER: SELECIONAR   START: SAIR");
 }else if(page==1){
  txt(p,52,38,4,0x00F3F6FF,"ACADEMIA DE DIGITACAO");txt(p,55,88,2,0x0000D7FF,"AULA 01 / POSICAO INICIAL");
  panel(p,48,140,sw-96,470,0);txt(p,78,174,3,0x00F3F6FF,"TECLADO ABNT2 - POSICAO INICIAL");
  txt(p,80,224,2,0x0000D7FF,"MAO ESQ.: A S D F  |  MAO DIR.: J K L");keyrow(p,140,300,"Q W E R T Y U I O P",4);keyrow(p,164,340,"A S D F G H J K L Ç",4);keyrow(p,188,380,"Z X C V B N M",4);
  txt(p,80,488,2,0x005BE3A4,"INDICADORES: F E J  |  POLEGARES: ESPACO");txt(p,80,528,2,0x008A9AB5,"ABNT2: PRATIQUE TAMBEM Ç E ACENTOS");txt(p,80,563,2,0x008A9AB5,"USE OS DEDOS SEM OLHAR PARA O TECLADO");
  txt(p,58,sh-45,1,0x008A9AB5,"CIRCLE: VOLTAR   START: SAIR");
 }else if(page==2){
  txt(p,52,30,4,0x00F3F6FF,"GUIA DOS DEDOS");
  txt(p,55,78,2,0x0000D7FF,"MAPA VISUAL DE POSICIONAMENTO / ABNT2");
  panel(p,48,122,sw-96,470,0);
  txt(p,78,150,3,0x00F3F6FF,"POSICIONE OS DEDOS NESTAS TECLAS");
  /* Color groups identify which finger should press each key. */
  { const u32 colors[8]={0x00FF8A9B,0x00FFB45C,0x00F5D76E,0x005BE3A4,0x0000D7FF,0x007D9CFF,0x00B58CFF,0x00E18CFF};
    const char *labels[8]={"MINIMO E","ANELAR E","MEDIO E","INDICADOR E","INDICADOR D","MEDIO D","ANELAR D","MINIMO D"};
    int i; for(i=0;i<8;i++){int x=78+(i%4)*274;int y=205+(i/4)*42;rect(p,x,y,18,18,colors[i]);txt(p,x+28,y+3,1,0x00F3F6FF,labels[i]);}
  }
  txt(p,78,310,2,0x0000D7FF,"FILEIRA SUPERIOR");
  keyrow(p,110,345,"Q W E R T Y U I O P",3);
  txt(p,78,405,2,0x0000D7FF,"FILEIRA CENTRAL");
  keyrow(p,110,438,"A S D F G H J K L",3);
  txt(p,78,498,2,0x0000D7FF,"FILEIRA INFERIOR");
  keyrow(p,170,530,"Z X C V B N M",3);
  txt(p,78,570,1,0x005BE3A4,"INDICADORES: F/J  |  POLEGARES: ESPACO  |  ABNT2: Ç E ACENTOS");
  txt(p,58,sh-45,1,0x008A9AB5,"CIRCLE: VOLTAR   START: SAIR");
 }else if(page==3){
  txt(p,52,30,4,0x00F3F6FF,"TREINO LIVRE");
  txt(p,55,78,2,0x0000D7FF,"PRATIQUE NO SEU RITMO  /  TECLADO ABNT2");
  /* Lesson target is isolated from the typing field. */
  panel(p,52,122,sw-104,112,0);
  txt(p,78,143,2,0x008A9AB5,"SEQUENCIA DO EXERCICIO");
  txt(p,78,180,4,0x00F3F6FF,lesson_text);
  /* Dedicated typing area: scrolling is clipped by its own short line count. */
  panel(p,52,252,sw-104,206,1);
  txt(p,78,272,2,0x0000D7FF,"SUA DIGITACAO");
  rect(p,72,308,sw-144,128,0x000B1222);
  rect(p,72,308,sw-144,2,0x003A285A);
  txt_wrap_scroll(p,90,326,3,0x005BE3A4,typed,sw-200,3);
  /* Independent status cards, always below the typing viewport. */
  panel(p,52,480,sw/3-45,92,0);
  panel(p,sw/3+20,480,sw/3-45,92,0);
  panel(p,2*sw/3-5,480,sw/3-47,92,0);
  { char st[32]; snprintf(st,sizeof(st),"%u",hits); txt(p,82,495,3,0x005BE3A4,st); txt(p,82,540,1,0x008A9AB5,"ACERTOS"); }
  { char st[32]; snprintf(st,sizeof(st),"%u",mistakes); txt(p,sw/3+50,495,3,0x00FFB45C,st); txt(p,sw/3+50,540,1,0x008A9AB5,"ERROS"); }
  { char st[32]; snprintf(st,sizeof(st),"%u",xp); txt(p,2*sw/3+25,495,3,0x0000D7FF,st); txt(p,2*sw/3+25,540,1,0x008A9AB5,"XP"); }
  txt(p,58,610,1,0x008A9AB5,"ENTER: NOVO EXERCICIO   BACKSPACE: APAGAR   ESC/CIRCLE: VOLTAR");
  txt(p,58,sh-45,1,0x008A9AB5,"START: SAIR");
 }else{
  txt(p,52,38,4,0x00F3F6FF,"DESAFIOS");
  panel(p,52,145,sw-104,390,0);
  { char st[72]; snprintf(st,sizeof(st),"XP ACUMULADO: %u",xp); txt(p,86,190,3,0x0000D7FF,st); }
  txt(p,86,255,2,0x00F3F6FF,"AULAS ABNT2 E PRATICA DIARIA");
  { char st[72]; snprintf(st,sizeof(st),"TECLAS CERTAS: %u",hits); txt(p,92,315,2,0x008A9AB5,st); snprintf(st,sizeof(st),"ERROS REGISTRADOS: %u",mistakes); txt(p,92,360,2,0x008A9AB5,st); }
  txt(p,92,405,2,0x008A9AB5,"RECORDES E XP SERAO EXPANDIDOS");
  txt(p,58,sh-45,1,0x008A9AB5,"CIRCLE: VOLTAR   START: SAIR");
 }
 fb_present(n);
}
static void init_kb(void){
 u32 p;if(ioKbInit(MAX_KB_PORT_NUM)!=0)return;keyboard_ok=1;
 for(p=0;p<MAX_KB_PORT_NUM;p++){(void)ioKbSetReadMode(p,KB_RMODE_INPUTCHAR);(void)ioKbSetCodeType(p,KB_CODETYPE_ASCII);(void)ioKbClearBuf(p);}
}
static void poll_kb(void){
 KbInfo info;u32 port;if(!keyboard_ok)return;memset(&info,0,sizeof(info));
 if(ioKbGetInfo(&info)!=0)return;keyboard_ok=info.connected>0;
 for(port=0;port<MAX_KB_PORT_NUM;port++){KbData d;int k;if(!info.status[port])continue;memset(&d,0,sizeof(d));if(ioKbRead(port,&d)!=0)continue;
 for(k=0;k<d.nb_keycode&&k<MAX_KEYCODES;k++){u16 c=d.keycode[k];if(!c)continue;
 /* Menu keyboard controls: W/S move, Enter/Space select, 1-4 jump. */
 if(page==0){
  if((c=='w'||c=='W'||c=='k'||c=='K')&&selected>0)selected--;
  else if((c=='s'||c=='S'||c=='j'||c=='J')&&selected<3)selected++;
  else if(c>='1'&&c<='4')selected=(int)(c-'1');
  else if(c==13||c==' '){page=selected+1;typed_len=0;typed[0]=0;}
 }else if(c==0x1B){page=0;}
 else if(c==8||c==127){if(page==3&&typed_len)typed[--typed_len]=0;}
 else if(c==13){if(page==3){typed_len=0;typed[0]=0;hits=0;mistakes=0;}}
 else if(c>=32&&c<127&&page==3&&typed_len<250){if(typed_len<(int)(sizeof(lesson_text)-1)&&c==lesson_text[typed_len]){hits++;xp+=5;}else mistakes++;typed[typed_len++]=(char)c;typed[typed_len]=0;}
 }}
}
int main(void){
 u16 w=0,h=0;padInfo pi;padData pd;unsigned last=0;int buf=0,run=1;
 if(fb_init(&w,&h)!=0)return 1;sw=w;sh=h;(void)ioPadInit(1);init_kb();draw(buf);
 while(run){memset(&pi,0,sizeof(pi));if(ioPadGetInfo(&pi)==0&&pi.status[0]){
  memset(&pd,0,sizeof(pd));if(ioPadGetData(0,&pd)==0&&pd.len>0){unsigned now=0;
   if(pd.BTN_UP)now|=1;if(pd.BTN_DOWN)now|=2;if(pd.BTN_CROSS)now|=4;if(pd.BTN_CIRCLE)now|=8;if(pd.BTN_START)now|=16;
   if((now&1)&&!(last&1)&&page==0&&selected>0)selected--;
   if((now&2)&&!(last&2)&&page==0&&selected<3)selected++;
   if((now&4)&&!(last&4)&&page==0){page=selected+1;typed_len=0;typed[0]=0;}
   if((now&8)&&!(last&8)&&page)page=0;if((now&16)&&!(last&16))run=0;last=now;
  }}
  poll_kb();sysUtilCheckCallback();buf^=1;draw(buf);usleep(16000);
 }
 if(keyboard_ok)(void)ioKbEnd();(void)ioPadEnd();fb_shutdown();return 0;
}
