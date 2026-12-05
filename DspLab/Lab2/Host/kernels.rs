// State in floats, zero-initialized: [0, 0, 16, 0, 128, 32769, 32].
// Hamming-windowed low pass, fc = 0.2 cycles/sample, normalized at DC.
const TAPS: [f32; 32] = [
    7.680210415e-4, 5.042330757e-4, -5.646279879e-4, -1.065713423e-3,
    0.0, 1.552188422e-3, 1.172185235e-3, -1.431258454e-3,
    -2.815756533e-3, 0.0, 4.085025616e-3, 3.009916210e-3,
    -3.564905105e-3, -6.790510771e-3, 0.0, 9.266965709e-3,
    6.649588290e-3, -7.697619916e-3, -1.438924993e-2, 0.0,
    1.917510631e-2, 1.370589724e-2, -1.590648900e-2, -3.004072264e-2,
    0.0, 4.218274342e-2, 3.168827700e-2, -3.964101332e-2,
    -8.400544502e-2, 0.0, 2.005697105e-1, 3.735834540e-1,
];

#[inline]
fn clean(x: f32) -> f32 {
    if x.abs() < 1e-25 { 0.0 } else { x }
}

fn eq(x: &mut [f32], state: &mut [f32; 8]) {
    // Four identical RBJ low-pass sections, 6 kHz at 48 kHz, Q = sqrt(0.5).
    for k in (0..8).step_by(2) {
        let (mut z1, mut z2) = (state[k], state[k + 1]);
        for sample in x.iter_mut() {
            let a = *sample * 0.097631073;
            let y = a + z1;
            z1 = clean((a + a + 0.94280904 * y) + z2);
            z2 = clean(a - 0.33333333 * y);
            *sample = y;
        }
        state[k] = z1;
        state[k + 1] = z2;
    }
}

fn fir(x: &mut [f32], z: &mut [f32; 64]) {
    for sample in x {
        z.copy_within(0..63, 1);
        z[0] = *sample;
        let mut y = 0.0;
        for j in 0..32 {
            y += (z[j] + z[63 - j]) * TAPS[j];
        }
        *sample = y;
    }
}

// AVX2 build. The 64 history values precede up to 512 new samples.
unsafe fn fastfir(x: &mut [f32], history: &mut [f32;64]) {
    use std::arch::x86_64::*;
    let mut a=[0.0f32;576];
    a[..64].copy_from_slice(history);
    for chunk in x.chunks_mut(512) {
        let n=chunk.len();
        a[64..64+n].copy_from_slice(chunk);
        let mut i=0;
        while i+8<=n {
            let mut y=_mm256_setzero_ps();
            for j in 0..32 {
                let pair=_mm256_add_ps(_mm256_loadu_ps(a.as_ptr().add(i+64-j)),
                                      _mm256_loadu_ps(a.as_ptr().add(i+1+j)));
                y=_mm256_add_ps(y,_mm256_mul_ps(pair,_mm256_set1_ps(TAPS[j])));
            }
            _mm256_storeu_ps(chunk.as_mut_ptr().add(i),y);
            i+=8;
        }
        for t in i..n {
            let mut y=0.0;
            for j in 0..32 { y+=(a[t+64-j]+a[t+1+j])*TAPS[j]; }
            chunk[t]=y;
        }
        a.copy_within(n..n+64,0);
    }
    history.copy_from_slice(&a[..64]);
}

/// # Safety
/// For n > 0, l/r point to disjoint writable arrays of n finite audio samples.
/// For stateful kinds, state is a disjoint writable array of the indicated size,
/// zeroed on first use. The caller retains ownership of all three arrays.
#[no_mangle]
pub unsafe extern "C" fn rust_process(
    kind: u32, l: *mut f32, r: *mut f32, n: u32, state: *mut f32,
) {
    if n == 0 || (!(1..=6).contains(&kind) && kind!=8) { return; }
    let l = std::slice::from_raw_parts_mut(l, n as usize);
    let r = std::slice::from_raw_parts_mut(r, n as usize);
    match kind {
        8 => {
            fastfir(l, &mut *state.cast::<[f32;64]>());
            fastfir(r, &mut *state.add(64).cast::<[f32;64]>());
        }
        1 => {
            for (a, b) in l.iter_mut().zip(r) {
                *a *= 0.875;
                *b *= 0.875;
            }
        }
        2 => {
            eq(l, &mut *state.cast::<[f32; 8]>());
            eq(r, &mut *state.add(8).cast::<[f32; 8]>());
        }
        3 => {
            for x in [l, r] {
                for sample in x {
                    let v = (*sample * 2.5).clamp(-3.0, 3.0);
                    let t = v * v;
                    *sample = v * (27.0 + t) / (27.0 + 9.0 * t);
                }
            }
        }
        4 => {
            fir(l, &mut *state.cast::<[f32; 64]>());
            fir(r, &mut *state.add(64).cast::<[f32; 64]>());
        }
        5 => {
            let s = &mut *state.cast::<[f32; 32769]>();
            let mut p = s[32768] as usize & 16383;
            for (left, right) in l.iter_mut().zip(r) {
                let (a, b) = (s[p], s[16384 + p]);
                s[p] = clean(*left + 0.55 * a);
                s[16384 + p] = clean(*right + 0.55 * b);
                *left = 0.7 * *left + 0.3 * a;
                *right = 0.7 * *right + 0.3 * b;
                p = (p + 1) & 16383;
            }
            s[32768] = p as f32;
        }
        6 => {
            // Synthetic workload: 16 saws, one-pole smoothing, alternating pan.
            let s = &mut *state.cast::<[f32; 32]>();
            for (left, right) in l.iter_mut().zip(r) {
                let (mut a, mut b) = (0.0, 0.0);
                for j in 0..16 {
                    let mut p = s[j] + (110.0 + 13.0 * j as f32) / 48000.0;
                    if p >= 1.0 { p -= 1.0; }
                    s[j] = p;
                    let z = s[16 + j];
                    let y = z + 0.2 * (2.0 * p - 1.0 - z);
                    s[16 + j] = y;
                    if j & 1 != 0 { b += y; } else { a += y; }
                }
                *left = 0.125 * a;
                *right = 0.125 * b;
            }
        }
        _ => {}
    }
}
