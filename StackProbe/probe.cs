using System;
using System.IO;
using System.Runtime.InteropServices;
double fs=int.Parse(args[0]),g=Math.Tan(Math.PI*2200/fs),a=g/(1+g),z=0;
int n=int.Parse(args[1]);
var file=File.ReadAllBytes("in.bin");
var b=MemoryMarshal.Cast<byte,double>(file);
for(int k=0;k<b.Length;k+=n)for(int i=k;i<Math.Min(k+n,b.Length);++i){
 double v=(Math.Tanh(2.7*b[i]-.7*z)-z)*a; b[i]=z+v;z=b[i]+v;
}
File.WriteAllBytes("cs.bin",file);
