#include <math.h>
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv){
 if(argc!=3)return 1;
 double fs=atof(argv[1]),g=tan(3.141592653589793*2200/fs),a=g/(1+g),z=0;
 int size=atoi(argv[2]); double b[1024];size_t n;
 if(size<1||size>1024)return 2;
 FILE *in=fopen("in.bin","rb"),*out=fopen("c.bin","wb");if(!in||!out)return 3;
 while((n=fread(b,sizeof(double),size,in))!=0){
  for(size_t i=0;i<n;++i){double v=(tanh(2.7*b[i]-.7*z)-z)*a; b[i]=z+v;z=b[i]+v;}
  fwrite(b,sizeof(double),n,out);
 }
 fclose(out);fclose(in);return 0;
}
