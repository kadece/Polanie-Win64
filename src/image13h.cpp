/////////////////////////////////////////////////////////////////////
//   image13h.cpp
//    kompilowac w modelu Large
////////////////////////////////////////////////////////////////////
#include <dos.h>
#include <stdio.h>
#include <conio.h>
#include <malloc.h>
#include <dos.h>
#include <mem.h>
#include <string.h>
#include "image13h.h"
#include "mouse.h"

// story/briefing text: a key or click shows the rest at once, Esc aborts
int textFast=0, textAbort=0;
//////////////////////////////////////////////////////////////////
// Zmienne srodowiskowe
//////////////////////////////////////////////////////////////////
FILE *palettefile,*graphicfile;
char  *VirtualScreen;
char  *RealVirtualScreen;
int myFadeSpeed = 8;

char  *rgb=NULL,*Buffer330=NULL,*Rgb=NULL;
int length[91]={5,3,5,7,7,7,7,7,5,5,7,7,3,5,3,7,7,6,7,7,7,7,7,7,7,7,3,3,9,7,9,7,8,
        9,8,8,8,7,7,9,8,3,6,8,7,9,8,9,7,9,8,8,7,8,9,12,8,9,8,8,8,8,7,8,
        5,7,7,7,7,7,5,7,7,3,3,6,3,9,7,7,7,7,5,7,4,7,7,11,7,7,7};
char * myIndex[91];
int lineLength=320;   // screen width in pixels (port: >320 for the wide mission view)
int panelX=0;         // port: shift of the right-hand panel in the wide mission view (lineLength-320)
int viewW=16;         // port: map view width in tiles (16 in the original)
extern char drive[4];
int ClipX1=0,ClipX2=319,ClipY1=0,ClipY2=199;
///////////////////////////////////////////////////////////////////////
// inicjowanie ekranu virtualnego
///////////////////////////////////////////////////////////////////////
int InitVirtualScreen(void)
{
RealVirtualScreen=(char  *)malloc(SCR_MAXW*200);
if(RealVirtualScreen==NULL)return 0;
memset(RealVirtualScreen,0,SCR_MAXW*200);
return 1;
}
///////////////////////////////////////////////////////////////////////
//
///////////////////////////////////////////////////////////////////////
void ClearScreen13h()
{
    memset(VirtualScreen,0,lineLength*200);

}
//////////////////////////////////////////////////////////////////////
//kopiowanie virtualnego obrazu na ekran
//////////////////////////////////////////////////////////////////////
void ShowVirtualScreen(void)
{
if(RealVirtualScreen==NULL)return;
memcpy((void*)get_DOS_memory(0xA000),(void*)RealVirtualScreen,lineLength*200);

}
///////////////////////////////////////////////////////////////////////////
// Zwalnianie pamieci zajmowanej przez ekran
//////////////////////////////////////////////////////////////////////
void FreeVirtualScreen(void)
{
if(RealVirtualScreen==NULL)return;
free(RealVirtualScreen);
RealVirtualScreen=NULL;
}
////////////////////////////////////////////////////////////////////////////
// ustawienie aktualnego ekranu dla funkcji graficznych
//   0-rzeczywisty       1-wirtualny
//////////////////////////////////////////////////////////////////////////
void SetScreen(int Screen)
{
if((Screen)&&(RealVirtualScreen!=NULL))VirtualScreen=RealVirtualScreen;
     else VirtualScreen=(char *)get_DOS_memory(0xA000);
}
///////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Init13h(void)
{
    union REGS r;
    
    r.h.ah = 0x0;
    r.h.al = 0x13;
    int386(0x10, &r, &r);
    SetScreen(0);
printLog("before memset; %p\n", (void*)get_DOS_memory(0xA000));
    memset((void*)get_DOS_memory(0xA000),0,lineLength*200);             
printLog("after memset\n");
   
}
///////////////////////////////////////////////////////////
int InitBuffers13h()
{
    if((rgb=(char*)malloc(768))==NULL)return 1;
    if((Rgb=(char*)malloc(768))==NULL)return 1;
    if((Buffer330=(char  *)malloc(330))==NULL)return 1;
    return 0;
}
//////////////
void FreeBuffers13h()
{
    if(rgb!=NULL)free(rgb);
    if(Rgb!=NULL)free(Rgb);
    if(Buffer330!=NULL)free(Buffer330);
}

/////////////////////////////////////////////////////////////////
//END13H
///////////////////////////////////////////////////////////////
void Close13h(void)
{
    union REGS r;
    r.h.ah = 0x0;
    r.h.al = 0x03;
    int386(0x10, &r, &r);
}
///////////////////////////////////////////////////////////
//
//   SetClippingArea
//
///////////////////////////////////////////////////////////
void SetClippingArea13h(int x1, int y1, int x2,int y2)
{
    ClipX1=x1;
    ClipX2=x2;
    ClipY1=y1;
    ClipY2=y2;
}

///////////////////////////////////////////////////////////////////////
//  rysowanie punktu
///////////////////////////////////////////////////////////////////////
void PutPixel13h(int x,int y,int color)
{
    VirtualScreen[x+y*lineLength]=(unsigned char )color;
}


//////////////////////////////////////////////////////////////////
// Load image from file "name" to picture
//////////////////////////////////////////////////////////////////

char* LoadImage13h(char*name)
{//return adres do obrazka lub NULL w przypadku wystapienia bledu
    FILE *file;
    char *picture;
    short int sizex,sizey;
    
    file=myFopen(name,"rb");
    if(file==NULL)return NULL;
    fread(&sizex,2,1,file);
    fread(&sizey,2,1,file);
    picture=(char*)malloc(GetImageSize13h(0,0,sizex,sizey));
    if(picture==NULL){myFclose(file);return NULL;}
    fseek(file,0,0);
    fread(picture,1,GetImageSize13h(0,0,sizex-1,sizey-1),file);
    myFclose(file);
    return picture;    
}
      
////////////////////////////////////////////////////////////////////
int LoadToScreen13h(int offset,int line)
{
    int i=0,j=1;
    int Offset=offset*33000;
    short size;

    if(graphicfile==NULL)return 1;
         
    fseek(graphicfile,Offset,0);
    fread(&size,2,1,graphicfile);
    fread(&size,2,1,graphicfile);
    fread(&size,2,1,graphicfile);
    if(line)j=0;
    for(i=0;i<99+j;i++)
    {
        size=fread((void*)(VirtualScreen+(line*lineLength)+(i*lineLength)),1,319,graphicfile);
        if(size!=319)j=2;
    }    
    
    return j;
}

////////////////////////////////////////////////////////////////////////////
// Save picture image to file "name"
//////////////////////////////////////////////////////////////////////////
int SaveImage256(char*name,char*picture)
{//return 0 if OK
    FILE *file;
    
    short int sizex,sizey,*buf=(short int*)picture;
    file=myFopen(name,"wb");
    if(file==NULL)return 1;
    sizex=buf[0];
    sizey=buf[1];
    fwrite(picture,1,GetImageSize13h(0,0,sizex-1,sizey-1),file);
    myFclose(file);
    return 0;
}

//////////////////////////////////////////////////////////////////
//  laduje bitmape pod adres map
//////////////////////////////////////////////////////////////////
void GetImage13h(int x1,int y1,int x2,int y2,char* picture)
{
    int i,j;
    short int *Buf=(short*)picture;
    
    
    Buf[0]=(short)(x2-x1);
    Buf[1]=(short)(y2-y1);    
    picture[4]=1;
    picture[5]=0;
    for(j=0;j<y2-y1;j++)
    {
       for(i=0;i<x2-x1;i++)picture[6+i+j*(x2-x1)]=VirtualScreen[i+x1+(j+y1)*lineLength];
    }
}
////////////////////////////////////////////////////////////////////////
//
//       GetImageSize256
//
////////////////////////////////////////////////////////////////////////
int GetImageSize13h(int x1,int y1,int x2,int y2)
{
    return (x2-x1+1)*(y2-y1+1)+6;
}
//////////////////////////////////////////////////////////////////
//  wyswietla bitmape
//////////////////////////////////////////////////////////////////
void PutImage13h(int x,int y,char *picture,int how)
{
    int length,height,j;
    short int *Buf=(short int *)picture;
    char color;
    char *myScreen;
    char *picturePos;
    if(x<0||y<0)return;
    
    if(!how)
    {
        length=Buf[0];
        height=Buf[1];
        if(x+length<ClipX1||y+height<ClipY1||x>ClipX2||y>ClipY2)return;
        if(y+height>199)height=199-y;
     
        myScreen=&VirtualScreen[(y*lineLength)+x];
        picturePos=picture+6;
        for(j=0;j<height;j++)
        {
                memcpy((void*)myScreen,(void*)picturePos,length);         
                picturePos+=length;
                myScreen+=lineLength;
        }
    }
    else
    {
        length=Buf[0];
        height=Buf[1];
        if(x+length<ClipX1||y+height<ClipY1||x>ClipX2||y>ClipY2)return;
   
        picturePos=picture+6;
        if(y+height>ClipY2)height=ClipY2-y;
        if(y<ClipY1)
        {
            picturePos+=length*(ClipY1-y);
            height-=(ClipY1-y);
            y=ClipY1;
        }
        int a=0;
        int b=0;
        int c=0;
        if(x<ClipX1)
        {
            a=ClipX1-x;
            picturePos+=a;
            x=ClipX1;
        
        }
        if(x+length>ClipX2)
        {
            b=x+length-ClipX2;
        }
   
        //line poczatek linii na ekranie
        myScreen=&VirtualScreen[(y*lineLength)+x];
        c=a+b;
        length-=c;
        for(j=0;j<height;j++)
        {
                for(int i=0;i<length;i++)
                {
                         color=*picturePos;
                         picturePos++;       
                         if(color)
                         {
                             *myScreen=color;
                         }
                         myScreen++;
                }
                picturePos+=c;
                myScreen+=(lineLength-length);
        }
    }    
}


//////////////////////////////////////////////////////////////////
//  wyswietla bitmape i zamienia kolor c1 na c2
//////////////////////////////////////////////////////////////////
void PutImageChange13h(int x,int y,char *picture,int how,char c1,char c2)
{
    int length,height,j;
    short int *Buf=(short int *)picture;
    char color;
    char *myScreen,*picturePos; 
    if(x>ClipX2)return;
    
    length=Buf[0];
    height=Buf[1];
    if(x+length<ClipX1||y+height<ClipY1||x>ClipX2||y>ClipY2)return;
    
    picturePos=picture+6;
    if(y+height>ClipY2)height=ClipY2-y;
    
    if(y<ClipY1)
    {
        picturePos+=length*(ClipY1-y);
        height-=(ClipY1-y);
        y=ClipY1;
    }
    int a=0;
    int b=0;
    int c=0;
    if(x<ClipX1)
    {
        a=ClipX1-x;
        picturePos+=a;
        x=ClipX1;
        
    }
    if(x+length>ClipX2)
    {
        b=x+length-ClipX2;
        
    }
    c=a+b;
    length-=c;
    myScreen=&VirtualScreen[(y*lineLength)+x];//line poczatek linii na ekranie
    for(j=0;j<height;j++)
    {
            for(int i=0;i<length;i++)
            {
                     color=*picturePos;
                     
                     if(color||!how)
                     {
                         if(color==c1)
                         {
                             *myScreen=c2;
                         }
                         else
                         {
                             *myScreen=color;
                         }
                     }
                     picturePos++;       
                     myScreen++;
            }
            myScreen+=lineLength-length;
            picturePos+=c;       
    }
    
}




//////////////////////////////////////////////////////////////////
//  wyswietla bitmape inwersyjnie i zamienia kolor c1 na c2
//////////////////////////////////////////////////////////////////
void PutImageChangeInverse13h(int x,int y,char  *picture,int how,char c1,char c2)
{
    int length,height,j;
    short int *Buf=(short int *)picture;
    char color;
    char *myScreen,*picturePos;
    
    length=Buf[0];
    height=Buf[1];
    if(x+length<ClipX1||y+height<ClipY1||x>ClipX2||y>ClipY2)return;

    if(y+height>ClipY2)height=ClipY2-y;
    picturePos=picture+6;
    if(y<ClipY1)
    {
        picturePos+=length*(ClipY1-y);
        height-=(ClipY1-y);
        y=ClipY1;
    }
    int a=0;
    int b=0;
    int c=0;
    if(x<ClipX1)
    {
        a=ClipX1-x;
        //picturePos+=a;
        x=ClipX1;
    }
    if(x+length>ClipX2)
    {
        b=x+length-ClipX2;
    }
    c=a+b;
    length-=c;
    myScreen=&VirtualScreen[(y*lineLength)+x];//line poczatek linii na ekranie
    picturePos+=length+b-1;
    for(j=0;j<height;j++)
    {
            for(int i=0;i<length;i++)
            {
                     color=*picturePos;
                     
                     if(color||!how)
                     {
                         if(color==c1)
                         {
                             *myScreen=c2;
                         }
                         else
                         {
                            *myScreen=color;
                         }
                     }
                     picturePos--;       
                     myScreen++;    
                     
            }
            myScreen+=lineLength-length;
            picturePos+=(length+length+c);        
    }
        
}

//////////////////////////////////////////////////////////////////
//  wyswietla kwadrat
//////////////////////////////////////////////////////////////////
void Rectangle13h(int x1,int y1,int x2,int y2, int color)
{
    int a;
    if(x1>x2)
    {
        a=x1;
        x1=x2;
        x2=a;
    }
    if(y1>y2)
    {
        a=y1;
        y1=y2;
        y2=a;
    } 
    int Y1=y1*lineLength;
    int Y2=y2*lineLength;
    int b=1,c=1,d=1; 
    a=1;
    

    if(x1>=ClipX2||x2<=ClipX1||y1>=ClipY2||y2<=ClipY1) return;
    

    
   
    if(x1<=ClipX1){x1=ClipX1+1;a=0;}
    if(x2>=ClipX2){x2=ClipX2-1;b=0;}
    if(y1<=ClipY1){y1=ClipY1+1;c=0;}
    if(y2>=ClipY2){y2=ClipY2-1;d=0;}

    //SetAreas(x1,y1,x2,y2);
    
    if(c)
    for(int i=x1; i<=x2; i++)
    {
        VirtualScreen[i+Y1]=(short)color;
     
    }
    
    if(d)
    for(int i=x1; i<=x2; i++)
    {
        VirtualScreen[i+Y2]=(short)color;
    }
    
    Y1=y1*lineLength+x1;
    Y2=y1*lineLength+x2;
    
    if(a)
    for(int i=y2-y1; i>0; i--)
    {
        VirtualScreen[Y1+=lineLength]=(short)color;
    }
    
    if(b)
    for(int i=y2-y1; i>0; i--)
    {
       VirtualScreen[Y2+=lineLength]=(short)color;
    }
}

//////////////////////////////////////////////////////////////////
//  wyswietla bar'a
//////////////////////////////////////////////////////////////////
void Bar13h(int x1,int y1,int x2,int y2, int color)
{
    int a;
    int length;
    if((x1==x2)||(y1==y2))return;
    if(x1>x2)
    {
        a=x1;
        x1=x2;
        x2=a;
    }
    if(y1>y2)
    {
        a=y1;
        y1=y2;
        y2=a;
    }
    if(x1>ClipX2||x2<ClipX1||y1>ClipY2||y2<ClipY1) return;
    if(x1<ClipX1)x1=ClipX1;
    if(x2>ClipX2)x2=ClipX2;
    if(y1<ClipY1)y1=ClipY1;
    if(y2>ClipY2)y2=ClipY2;
    if(x1>x2||y1>y2)return;
    if(x1>x2||y1>y2) return;
    
    length=x2-x1;
    for(int j=y1;j<y2;j++)
    {
        memset((void*)&VirtualScreen[x1+j*lineLength],color,length);
    }
}

//--------------------------------------------------------
//            InitText13h
//--------------------------------------------------------
int InitText13h()
{
unsigned int size;
int i,x1,x2;
char * literki;
char ss[50];
sprintf(ss,"%sfont.dat",drive);
literki=LoadImage13h(ss); //??????????
if (literki==NULL) return 1;
PutImage13h(0,0,literki,0);
free(literki);

x1 = 7; x2 = 11;
for(i=0;i<33;i++)
 {x2 = x1+length[i]-1;
  size = GetImageSize13h(x1,8,x2,20);
  myIndex[i] = (char*)malloc(size);
  if(myIndex[i]!=NULL)  GetImage13h(x1,8,x2,20,myIndex[i]);
     else return 1;
  x1 = x2;}

x1 = 8; x2 = 16;
for(i=33;i<64;i++)
 {x2 = x1+length[i]-1;
  size = GetImageSize13h(x1,32,x2,44);
  myIndex[i] =(char*) malloc(size);
  if(myIndex[i]!=NULL)  GetImage13h(x1,32,x2,44,myIndex[i]);
     else return 1;
  x1 = x2;}

x1 = 7; x2 = 11;
for(i=64;i<91;i++)
 {x2 = x1+length[i]-1;
  size = GetImageSize13h(x1,56,x2,78);
  myIndex[i] =(char*) malloc(size);
  if(myIndex[i]!=NULL)  GetImage13h(x1,56,x2,78,myIndex[i]);
     else return 1;
  x1 = x2;}

 return 0;
}

//------------------------------------------------------
//               Transform
//------------------------------------------------------
static bool umlaut = false;

// port: the font has 91 characters (from the space on), anything else is drawn as a space
static int GLYPH(int c){c=(c&255)-32;return c<0||c>90?0:c;}
char Transform13h(unsigned char znak)
{
umlaut = false;
switch(znak)
     {case 134 : return '#';  //a
      case 145 : return '$'; //e
      case 162 : return '%';  //o'
      case 166 : return '&'; //z'
      case 167 : return 39 ; //z
      case 158 : return '*'; //s
      case 141 : return '+'; //c
      case 164 : return 47;  //n
      case 143 : return '<';  //A
      case 144 : return '=';  //E
      case 163 : return '>';  //O
      case 160 : return '@';  //Z'
      case 161 : return '['; //Z
      case 149 : return '\\';  //C
      case 152 : return ']';   //S
      case 156 : return '^';    //L
      case 165 : return '_';   //N
      case 146 : return '`';   //l

      // v- German Umlaute (https://de.wikipedia.org/wiki/Codepage_850)
      case 0xE1: return 's'; // sharp s

      case 0x84: umlaut = true; return 'a';
      case 0x94: umlaut = true; return 'o';
      case 0x81: umlaut = true; return 'u';

      case 0x8E: umlaut = true; return 'A';
      case 0x99: umlaut = true; return 'O';
      case 0x9A: umlaut = true; return 'U';
      }
  return znak;
}

//--------------------------------------------------------
//             ClearText
//-------------------------------------------------------
void ClearText13h()
{
int i;

for(i=0;i<91;i++) if(myIndex[i]!=NULL) free(myIndex[i]);
}
//--------------------------------------------------------
//             OutTextDelay13h                wypisywanie liter
//-------------------------------------------------------
void OutTextDelay13h(int x,int y,char *text,int colour1,int colour2,int del)
{
char * letter;
unsigned char znak;

while(*text!=NULL)
     {znak=Transform13h(*text);
     if(znak<32||znak>32+91)return;
     if ( umlaut ) {
       letter=(char*)myIndex[GLYPH('"')];
       PutImageChange13h(x-1,y,letter,1,255,colour2);
       PutImageChange13h(x,y+1,letter,1,255,colour2);
       PutImageChange13h(x,y,letter,1,255,colour1);
     }
     letter=(char*)myIndex[GLYPH(znak)];
     if(letter!=NULL) {
       PutImageChange13h(x-1,y,letter,1,255,colour2);
       PutImageChange13h(x,y+1,letter,1,255,colour2);
       PutImageChange13h(x,y,letter,1,255,colour1);
     }
     x=x+length[GLYPH(znak)]-1;
     if(x>lineLength)return;
     if(!textFast)
     {
         if(kbhit())
         {
             int k=getch();
             if(!k)getch();
             if(k==27)textAbort=1;
             textFast=1;
         }
         else if(mouse.Ile(0)||mouse.Ile(1))textFast=1;
     }
     // skipped: keep revealing, ~10x faster, instead of jumping at once
     static int fastCount=0;
     if(!textFast)delay(del);
     else if(++fastCount%4==0)delay(3);
     text++;}
}
//--------------------------------------------------------
//             CenterText13h                wypisywanie liter
//-------------------------------------------------------
void CenterText13h(int xl,int yg,int xp,int yd,char *text,int colour)
{
int x,y,dl=0,wsk;
int i,ile=0;


wsk=strlen(text);
while(*text!=NULL)
{ile=ile+length[GLYPH(*text)]-1;
if(ile>(xp-xl-12))*text=NULL;
text++; }
for(i=0;i<wsk;i++) text--;

wsk=strlen(text);
while(*text!=NULL)
{dl=dl+length[GLYPH(*text)]-1;
text++;}
if(xp-xl<dl)return;
if(yd-yg<13)return;
y=(yd-yg+1)>>1;
y=yg+y-7;
x=(xp-xl-dl)>>1;
x=xl+x;
for(i=0;i<wsk;i++) text--;
OutText13h(x,y,text,colour);
}

//--------------------------------------------------------
//             OutText13h                wypisywanie liter
//-------------------------------------------------------
void OutText13h(int x,int y,char *text,int colour)
{
char * letter;
char znak;

while(*text!=NULL)
     {znak=Transform13h(*text);
     if ( umlaut ) {
       letter=myIndex[GLYPH('"')];
       PutImageChange13h(x,y,letter,1,255,colour);
     }
     letter=myIndex[GLYPH(znak)];
     PutImageChange13h(x,y,letter,1,255,colour);
     x=x+length[GLYPH(znak)]-1;
     text++;}
}
//--------------------------------------------------------
//             Write13h                wypisywanie liter
//-------------------------------------------------------

int Write13h(int x,int y, int maxx, int maxdl, char *txt, int tcolour,int bcolour)
{
  int cx=0,a,ll,xp,wsk=0,ile=0;
  char k,l;
  char str[2]={0,0};
wsk=strlen(txt);
while(*txt!=NULL)
{ile=ile+length[GLYPH(*txt)]-1;
if(ile>maxx-12)*txt=NULL;
txt++; }
for(int i=0;i<wsk;i++) txt--;
cx=strlen(txt);
  do
  {
  if(maxx==0)
     Bar13h(x,y,x+(maxdl+1)*11-1,y+14,bcolour);
     else Bar13h(x,y,x+maxx,y+14,bcolour);
    xp=x;
    for(a=0;a<strlen(txt);a++)
       {str[0]=txt[a];
       if(a==cx)
         {Bar13h(xp,y+11,xp+length[GLYPH(txt[a])],y+12,tcolour);
          OutText13h(xp,y,str,tcolour);}
       else
          {OutText13h(xp,y,str,tcolour);}
       xp+=length[GLYPH(txt[a])]-1;}

    if(cx==strlen(txt))
      {Bar13h(xp,y+11,xp+8,y+12,tcolour);}
    ll=strlen(txt);
    k=getch();
    if(!k)l=getch();
    if(!k)
      switch(l)
           {case  75:if(cx>0)cx--;break;
            case  77:if(cx<ll)cx++;break;
        case  71:cx=0;break;
        case  79:cx=ll;break;
        case  83:if(cx<ll)
           for(a=cx;a<ll;a++)txt[a]=txt[a+1];break;}
    else
      switch(k)
           {case   8:if(cx>0)
                {cx--;
             for(a=cx;a<ll;a++)txt[a]=txt[a+1];}break;
    default:if((k>31)&&(ll<maxdl)&&(xp<maxx+x-18))
{if((k==' ')||(k>='0')&&(k<='z')&&((k<';')||(k>'@'))&&((k<'[')||(k>='a')))
  {for(a=ll+1;a>cx;a--)txt[a]=txt[a-1];
      txt[cx]=k;
      cx++;}break;}
      }
  }
  while((k!=13)&&(k!=27));
  return(k);
}
/////////////////////////////////////////////////////////////////
//
///////////////////////////////////////////////////////////////
void OpenGraphicFile()
{
    char ss[50];
    sprintf(ss,"graf.dat");
    graphicfile=myFopen(ss,"rb");
}
/////////////////////////////////////////////////////////////////
//
///////////////////////////////////////////////////////////////
void CloseGraphicFile()
{
    myFclose(graphicfile);
}

/////////////////////////////////////////////////////////////////
//
///////////////////////////////////////////////////////////////
void OpenPaletteFile()
{
    char ss[50];
    sprintf(ss,"pal.dat");
    palettefile=myFopen(ss,"rb");
}
/////////////////////////////////////////////////////////////////
//
///////////////////////////////////////////////////////////////
void ClosePaletteFile()
{
    myFclose(palettefile);
}


/////////////////////////////////////////////////////////////////
//
///////////////////////////////////////////////////////////////
void LoadExtendedPalette(int pal)
{
        long whence=pal*768;
        if(rgb==NULL)return;
        if(palettefile==NULL)return;
        fseek(palettefile,whence,0);
        fread(rgb,768,1,palettefile);
}

void LoadPalette13h(char* name)
{
        FILE *f=myFopen(name,"rb");
        if(f==NULL)return;
        if(rgb==NULL)return;
        if(palettefile==NULL)return;
        fread(rgb,768,1,f);
        myFclose(f);
}

//////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////
void SetExtendedPalette()
{
if(rgb==NULL)return;
char* Palette=(char*)rgb;
/* This function sets the palette (will work on any VGA or SVGA card) by programming the card
        directly.  There IS a BIOS function to do it, but doing it directly is both quicker and - for protected
        mode programs - more straightforward   */

short int i;
char *p;//far

for (i=0; i<768; i++)
    Palette[i] = Palette[i] >> 2;

p = Palette;

outp(0x3c6, 0xff);
for (i=0; i<=255; i++)
    {
    outp(0x3c8, i);
    outp(0x3c9, *p++);
    outp(0x3c9, *p++);
    outp(0x3c9, *p++);
    }

return;

}
/////////////////////////////////////////////////////////////////
void DownPalette(int speed)
{
if(rgb==NULL){return;}
if(Rgb==NULL){SetExtendedPalette();return;}
// przepisanie rgb->Rgb i wyzerowanie rgb
for(int x=0;x<768;x++)Rgb[x]=rgb[x]<<2;
//  ---- zciemnienie palety
for(int i=1;i<128;i+=myFadeSpeed)
{
    for(int x=0;x<768;x++)
    {
        if(Rgb[x]>i)rgb[x]=Rgb[x]-i;
        else rgb[x]=0;
    }
    SetExtendedPalette();
    delay(speed);
}
BlackPalette();
}
//////////////////////////////////////////////////////////////////////
void BlackPalette(void)
{
    if(rgb==NULL)return;
    memset(rgb,0,768);
    SetExtendedPalette();
}
/////////////////////////////////////////////////////////////////
void RisePalette(int speed)
{

if(rgb==NULL){return;}
if(Rgb==NULL){SetExtendedPalette();return;}
// przepisanie rgb->Rgb i wyzerowanie rgb
int x;
for(x=0;x<768;x++)Rgb[x]=rgb[x];
//  ---- rozjasnienie palety
for(int i=128;i>0;i-=myFadeSpeed)
{
    for(int x=0;x<768;x++)
    {
        if(Rgb[x]>i)rgb[x]=Rgb[x]-i;
        else rgb[x]=0;
    }
    SetExtendedPalette();
    delay(speed);
}
for(x=0;x<768;x++)rgb[x]=Rgb[x];
SetExtendedPalette();
}
//////////////////////////////////////////////////////////////////////

//--------------------------------------------------------
// Tooltip overlay (port): drawn by the SDL2 backend into a copy of the
// screen just before it is shown, so it never touches the game picture.
//--------------------------------------------------------
extern const char *GetTooltip(int mx,int my);   // battle.cpp
extern int GetPortrait(void);                    // battle.cpp: 0-9 units, 10-15 buildings, -1 none

//--------------------------------------------------------
// Portraits (port): the floppy edition (1996) showed the selected unit's or
// building's face in the panel; the CD edition removed the frame and the
// pictures (face[16] stayed unused). They are taken from the floppy graf.dat
// (graf_fd.dat), remapped to the CD battle palette, and drawn in the top-right
// corner of the map view.
//--------------------------------------------------------
#define PORTRAIT_W 32
#define PORTRAIT_H 21
static unsigned char portraits[16][PORTRAIT_W*PORTRAIT_H];
static int portraitsLoaded=0;

static void LoadPortraits(void)
{
    portraitsLoaded=-1;
    FILE *g=myFopen("graf_fd.dat","rb");
    FILE *pf=myFopen("pal_fd.dat","rb");
    FILE *pc=myFopen("pal.dat","rb");
    if(!g||!pf||!pc){if(g)myFclose(g);if(pf)myFclose(pf);if(pc)myFclose(pc);return;}

    unsigned char fdPal[768],cdPal[768],remap[256];
    fseek(pf,3*768,0);fread(fdPal,768,1,pf);
    fseek(pc,3*768,0);fread(cdPal,768,1,pc);
    for(int i=0;i<256;i++)            // nearest colour of the CD battle palette
    {
        int best=0,bestD=1<<30;
        for(int j=1;j<256;j++)
        {
            int dr=fdPal[3*i]-cdPal[3*j],dg=fdPal[3*i+1]-cdPal[3*j+1],db=fdPal[3*i+2]-cdPal[3*j+2];
            int d=dr*dr*3+dg*dg*4+db*db*2;
            if(d<bestD){bestD=d;best=j;}
        }
        remap[i]=(unsigned char)best;
    }

    static unsigned char pic[319*100];
    for(int sheet=0;sheet<2;sheet++)  // picture 19: 10 faces, picture 20: 6 buildings
    {
        fseek(g,(19+sheet)*33000L+6,0);
        if(fread(pic,319*100,1,g)!=1)break;
        int count=sheet?6:10;
        for(int k=0;k<count;k++)
            for(int y=0;y<PORTRAIT_H;y++)
                for(int x=0;x<PORTRAIT_W;x++)
                {
                    int sx=k*PORTRAIT_W+x; if(sx>318)sx=318;
                    portraits[sheet*10+k][y*PORTRAIT_W+x]=remap[pic[(68+y)*319+sx]];
                }
    }
    myFclose(g);myFclose(pf);myFclose(pc);
    portraitsLoaded=1;
}

static void DrawPortrait(unsigned char *buf,int nr)
{
    if(!portraitsLoaded)LoadPortraits();
    if(portraitsLoaded<0||nr<0||nr>15)return;
    int x0=264+panelX-PORTRAIT_W,y0=10;   // top-right corner of the map view (11..266+panelX x 8..190)
    for(int y=-1;y<=PORTRAIT_H;y++)   // 1-pixel dark frame
        for(int x=-1;x<=PORTRAIT_W;x++)
        {
            unsigned char c;
            if(x<0||y<0||x==PORTRAIT_W||y==PORTRAIT_H)c=1;
            else c=portraits[nr][y*PORTRAIT_W+x];
            buf[(y0+y)*lineLength+x0+x]=c;
        }
}

void DrawTooltipOverlay(unsigned char *buf)
{
    DrawPortrait(buf,GetPortrait());
    const char *t=GetTooltip(mouse.X,mouse.Y);
    if(t==NULL||!*t)return;

    int w=0;
    for(const char *p=t;*p;p++)
    {
        unsigned char z=Transform13h((unsigned char)*p);
        if(z<32||z>32+90)continue;
        w+=length[z-32]-1;
    }

    char *saveScreen=VirtualScreen;
    int c1=ClipX1,c2=ClipX2,c3=ClipY1,c4=ClipY2;
    VirtualScreen=(char*)buf;
    ClipX1=0;ClipX2=lineLength-1;ClipY1=0;ClipY2=199;

    int x=mouse.X-w-10;            // panel is on the right: show to the left of the cursor
    if(x<3)x=mouse.X+12;
    if(x+w>lineLength-4)x=lineLength-4-w;
    int y=mouse.Y-4;
    if(y<3)y=3;
    if(y>186)y=186;
    // don't cover the portrait (264-32..264 x 10..31): go below it
    if(GetPortrait()>=0&&x+w+3>=264+panelX-PORTRAIT_W-1&&y-2<=PORTRAIT_H+11)y=PORTRAIT_H+14;

    Bar13h(x-3,y-2,x+w+3,y+11,1);
    Rectangle13h(x-3,y-2,x+w+3,y+11,255);
    OutText13h(x,y,(char*)t,255);

    VirtualScreen=saveScreen;
    ClipX1=c1;ClipX2=c2;ClipY1=c3;ClipY2=c4;
}

//==================================================================== port
// width in pixels of a text drawn with OutText13h
int TextWidth13h(const char *t)
{
    int w=0;
    for(;*t;t++)
    {
        unsigned char z=Transform13h((unsigned char)*t);
        if(z<32||z>32+90)continue;
        w+=length[z-32]-1;
    }
    return w;
}

// palette entry closest to r,g,b (0..255, like pal.dat) in the palette being loaded (rgb)
int NearestColor13h(int r,int g,int b)
{
    if(rgb==NULL)return 15;
    int best=0,bd=1<<30;
    for(int i=1;i<256;i++)
    {
        const unsigned char *q=(const unsigned char*)rgb+i*3;
        int dr=q[0]-r,dg=q[1]-g,db=q[2]-b;
        int d=dr*dr*3+dg*dg*4+db*db*2;
        if(d<bd){bd=d;best=i;}
    }
    return best;
}
