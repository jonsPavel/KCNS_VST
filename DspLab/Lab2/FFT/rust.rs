use std::sync::Arc;
use rustfft::{Fft, FftPlanner, num_complex::Complex32 as C};
use realfft::{RealFftPlanner,RealToComplex};
enum Plan {
    Real(Arc<dyn RealToComplex<f32>>,Vec<C>),
    Full(Arc<dyn Fft<f32>>,Vec<C>,Vec<C>),
}
#[no_mangle]
pub extern "C" fn rs_plan(n:usize, full:bool)->*mut std::ffi::c_void {
    let p=if full {
        let fft=FftPlanner::<f32>::new().plan_fft_forward(n);
        let temp=vec![C::default();fft.get_inplace_scratch_len()];
        Plan::Full(fft,temp,vec![C::default();n])
    }else{
        let fft=RealFftPlanner::<f32>::new().plan_fft_forward(n);
        let temp=fft.make_scratch_vec();
        Plan::Real(fft,temp)
    };
    Box::into_raw(Box::new(p)).cast()
}
#[no_mangle]
pub unsafe extern "C" fn rs_fft(plan:*mut std::ffi::c_void,n:usize,input:*mut f32,output:*mut C) {
    let x=std::slice::from_raw_parts_mut(input,n);
    let y=std::slice::from_raw_parts_mut(output,n/2+1);
    match &mut *plan.cast::<Plan>() {
        Plan::Real(fft,temp)=>fft.process_with_scratch(x,y,temp).unwrap(),
        Plan::Full(fft,temp,buf)=>{
            for (a,b) in buf.iter_mut().zip(x) {*a=C::new(*b,0.0);}
            fft.process_with_scratch(buf,temp);
            y.copy_from_slice(&buf[..n/2+1]);
        }
    }
}
#[no_mangle]
pub unsafe extern "C" fn rs_free(plan:*mut std::ffi::c_void) {
    drop(Box::from_raw(plan.cast::<Plan>()));
}
