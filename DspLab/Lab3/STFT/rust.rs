use std::sync::Arc;
use rustfft::num_complex::Complex32 as C;
use realfft::{ComplexToReal,RealFftPlanner,RealToComplex};
struct Pair {
    f: Arc<dyn RealToComplex<f32>>,
    i: Arc<dyn ComplexToReal<f32>>,
    tmp: Vec<C>,
    n: usize
}
#[no_mangle]
pub extern "C" fn make_pair(n:usize) -> *mut std::ffi::c_void {
    let mut planner = RealFftPlanner::<f32>::new();
    let f=planner.plan_fft_forward(n);
    let i=planner.plan_fft_inverse(n);
    let tmp=vec![C::default();f.get_scratch_len().max(i.get_scratch_len())];
    Box::into_raw(Box::new(Pair{f,i,tmp,n})).cast()
}
#[no_mangle]
pub unsafe extern "C" fn run_pair(p:*mut std::ffi::c_void, time:*mut f32, spectrum:*mut C, inverse:i32){
    let pair=&mut *p.cast::<Pair>();
    let x=std::slice::from_raw_parts_mut(time,pair.n);
    let y=std::slice::from_raw_parts_mut(spectrum,pair.n/2+1);
    if inverse==0 {
        pair.f.process_with_scratch(x,y,&mut pair.tmp).unwrap();
    } else {
        pair.i.process_with_scratch(y,x,&mut pair.tmp).unwrap();
    }
}
#[no_mangle]
pub unsafe extern "C" fn destroy_pair(p:*mut std::ffi::c_void){
    drop(Box::from_raw(p.cast::<Pair>()));
}
