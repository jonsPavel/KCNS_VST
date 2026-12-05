use std::{env,fs};
fn main(){
 let args:Vec<_>=env::args().collect();
 let fs:f64=args[1].parse().unwrap();let n:usize=args[2].parse().unwrap();
 let g=(std::f64::consts::PI*2200.0/fs).tan();let a=g/(1.0+g);let mut z=0.0;
 let mut data=fs::read("in.bin").unwrap();
 for block in data.chunks_mut(8*n){for b in block.chunks_exact_mut(8){
 let x=f64::from_le_bytes((&*b).try_into().unwrap());
 let v=((2.7*x-0.7*z).tanh()-z)*a;let y=z+v; z=y+v;
 b.copy_from_slice(&y.to_le_bytes());
 }}
 fs::write("rs.bin",data).unwrap();
}
