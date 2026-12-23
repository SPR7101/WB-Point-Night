typedef unsigned int Pixel;
static int near(int x,int y,int t){return x>=y-t && x<=y+t;}
static int pale(Pixel p){return (p&255)>200 && ((p>>8)&255)>200 && ((p>>16)&255)>200;}
static int veil(Pixel p){return near(p&255,141,5)&&near((p>>8)&255,132,5)&&near((p>>16)&255,129,5);}
static int finder(Pixel *p,int w,int x,int y,int size){
 for(int j=0;j<7;j++)for(int i=0;i<7;i++){
  int ring=i==0||j==0||i==6||j==6||(i>=2&&i<=4&&j>=2&&j<=4);
  if(pale(p[(y+(2*j+1)*size/14)*w+x+(2*i+1)*size/14])!=ring)return 0;
 }
 return 1;
}
static int filter(Pixel *p,Pixel *out,int w,int h){
 int flags=0;
 for(int i=0;i<w*h;i++)out[i]=0;
 // Find three inverted finder patterns. Preserve every module position.
 for(int y=1;y<h-60;y++)for(int x=1;x<w-60;x++){
  int k=y*w+x;
  if(!pale(p[k])||pale(p[k-1])||pale(p[k-w]))continue;
  int s=1;
  while(x+s<w&&pale(p[k+s]))s++;
  if(s<21||x+3*s-4>w||y+3*s-4>h||!finder(p,w,x,y,s))continue;
  for(int n=21;n<=177;n+=4){
   int d=(s*n+3)/7;
   if(x+d>w||y+d>h)break;
   if(!finder(p,w,x+d-s,y,s)||!finder(p,w,x,y+d-s,s))continue;
   int right=x+d-1, bottom=y+d-1;
   while(right+1<w&&right<x+d+s/3&&pale(p[(y+s/2)*w+right+1]))right++;
   while(bottom+1<h&&bottom<y+d+s/3&&pale(p[(bottom+1)*w+x+s/2]))bottom++;
   while(right>x+d-s/3&&!pale(p[(y+s/2)*w+right]))right--;
   while(bottom>y+d-s/3&&!pale(p[bottom*w+x+s/2]))bottom--;
   if(!near(right-x,bottom-y,3))continue;
   d=right-x+1;
   int edge=s/7;
   for(int j=-edge;j<d+edge;j++)for(int i=-edge;i<d+edge;i++){
    if(x+i<0||y+j<0||x+i>=w||y+j>=h)continue;
    int a=k+j*w+i;
    out[a]=i>=0&&j>=0&&i<d&&j<d&&((p[a]>>8)&255)>133?0xff000000:0xffffffff;
   }
   flags|=1;
   break;
  }
 }
 // Large uniform modal scrim to the right of the bag drawer.
 int r=w-1,b=h-1;
 while(r>w/2&&!veil(p[h*3/4*w+r]))r--;
 while(b>h/2&&!veil(p[b*w+r]))b--;
 int l=r,t=b;
 while(l>0&&veil(p[b*w+l-1]))l--;
 while(t>0&&veil(p[(t-1)*w+r]))t--;
 if(l>w/6&&r-l>w/3&&b-t>h/2&&r>w*9/10){
  for(int y=t;y<=b;y++)for(int x=l;x<=r;x++){
   int a=y*w+x;
   if(!out[a] && veil(p[a]))out[a]=0xd00c0c14;
  }
  flags|=2;
 }
 // Gold icon inside a small pale square.
 for(int y=2;y<h/3;y++)for(int x=2;x<w/2;x++){
  int k=y*w+x;
  if(!pale(p[k])||pale(p[k-1]))continue;
  int s=1;
  while(x+s<w&&pale(p[k+s])&&s<=80)s++;
  if(s<6||s>80||x+s>=w||pale(p[k-w+s/2]))continue;
  int m=x+s/2;
  int size=0;
  while(size<81&&y+size<h&&((p[(y+size)*w+m]>>16)&255)>165)size++;
  if(size<15||size>80||size>3*s||m<size||m+size>=w)continue;
  int z=(y+size/2)*w+m;
  Pixel c=p[z];
  if((c&255)>165||((c>>16)&255)<180||((c>>8)&255)<145)continue;
  if(!pale(p[z-size/3])||!pale(p[z+size/3])||!pale(p[(y+size-2)*w+m]))continue;
  for(int j=0;j<size;j++)for(int i=m-size/2-2;i<=m+size/2+2;i++){
   int a=(y+j)*w+i;
   if(!out[a]&&(pale(p[a])||((p[a]&255)>95&&near((p[a]>>16)&255,p[a]&255,24))))out[a]=0xff1e1e2a;
  }
  flags|=4;
 }
 return flags;
}
