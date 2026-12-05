// State in floats, zero-initialized: {0, 0, 16, 0, 128, 32769, 32}.
// Input, output L/R and state must be disjoint. Normalized finite audio.
// Hamming-windowed low pass, fc = 0.2 cycles/sample, normalized at DC.
#include <cstring>
#include <cmath>
#include <immintrin.h>

namespace {
constexpr float taps[32] = {
    7.680210415e-4f, 5.042330757e-4f, -5.646279879e-4f, -1.065713423e-3f,
    0.0f, 1.552188422e-3f, 1.172185235e-3f, -1.431258454e-3f,
    -2.815756533e-3f, 0.0f, 4.085025616e-3f, 3.009916210e-3f,
    -3.564905105e-3f, -6.790510771e-3f, 0.0f, 9.266965709e-3f,
    6.649588290e-3f, -7.697619916e-3f, -1.438924993e-2f, 0.0f,
    1.917510631e-2f, 1.370589724e-2f, -1.590648900e-2f, -3.004072264e-2f,
    0.0f, 4.218274342e-2f, 3.168827700e-2f, -3.964101332e-2f,
    -8.400544502e-2f, 0.0f, 2.005697105e-1f, 3.735834540e-1f,
};

// Oldest sample first. Each SIMD lane produces a successive output.
void fastfir(float* x, unsigned n, float* history) {
    float a[64 + 512];
    std::memcpy(a, history, 256);
    while(n) {
        unsigned len=n<512?n:512;
        std::memcpy(a+64,x,len*sizeof(float));
        unsigned i=0;
        for(;i+8<=len;i+=8) {
            auto y=_mm256_setzero_ps();
            for(unsigned j=0;j<32;++j) {
                auto pair=_mm256_add_ps(_mm256_loadu_ps(a+i+64-j),_mm256_loadu_ps(a+i+1+j));
                y=_mm256_add_ps(y,_mm256_mul_ps(pair,_mm256_set1_ps(taps[j])));
            }
            _mm256_storeu_ps(x+i,y);
        }
        for(;i<len;++i){
            float y=0;
            for(unsigned j=0;j<32;++j)y+=(a[i+64-j]+a[i+1+j])*taps[j];
            x[i]=y;
        }
        std::memmove(a,a+len,256);
        x+=len;n-=len;
    }
    std::memcpy(history,a,256);
}
inline float clean(float x) { return std::fabs(x) < 1e-25f ? 0.f : x; }
void eq(float* __restrict x, unsigned n, float* __restrict state) {
    // Four identical RBJ low-pass sections, 6 kHz at 48 kHz, Q = sqrt(0.5).
    for (unsigned k = 0; k < 8; k += 2) {
        float z1 = state[k], z2 = state[k + 1];
        for (unsigned i = 0; i < n; ++i) {
            const float a = x[i] * 0.097631073f;
            const float y = a + z1;
            z1 = clean((a + a + 0.94280904f * y) + z2);
            z2 = clean(a - 0.33333333f * y);
            x[i] = y;
        }
        state[k] = z1;
        state[k + 1] = z2;
    }
}

void fir(float* __restrict x, unsigned n, float* __restrict z) {
    for (unsigned i = 0; i < n; ++i) {
        std::memmove(z + 1, z, 63 * sizeof(float));
        z[0] = x[i];
        float y = 0.f;
        for (unsigned j = 0; j < 32; ++j)
            y += (z[j] + z[63 - j]) * taps[j];
        x[i] = y;
    }
}
}

extern "C" void cpp_process(unsigned kind, float* __restrict l, float* __restrict r,
                            unsigned n, float* __restrict s) {
    if (!n) return;
    switch (kind) {
    case 8: fastfir(l,n,s); fastfir(r,n,s+64); break;
    case 1:
        for (unsigned i = 0; i < n; ++i) {
            l[i] *= 0.875f;
            r[i] *= 0.875f;
        }
        break;
    case 2:
        eq(l, n, s);
        eq(r, n, s + 8);
        break;
    case 3:
        for (unsigned c = 0; c < 2; ++c) {
            float* x = c ? r : l;
            for (unsigned i = 0; i < n; ++i) {
                float v = x[i] * 2.5f;
                v = v < -3.f ? -3.f : (v > 3.f ? 3.f : v);
                const float t = v * v;
                x[i] = v * (27.f + t) / (27.f + 9.f * t);
            }
        }
        break;
    case 4:
        fir(l, n, s);
        fir(r, n, s + 64);
        break;
    case 5: {
        unsigned p = static_cast<unsigned>(s[32768]) & 16383u;
        for (unsigned i = 0; i < n; ++i) {
            const float a = s[p], b = s[16384 + p];
            s[p] = clean(l[i] + 0.55f * a);
            s[16384 + p] = clean(r[i] + 0.55f * b);
            l[i] = 0.7f * l[i] + 0.3f * a;
            r[i] = 0.7f * r[i] + 0.3f * b;
            p = (p + 1) & 16383u;
        }
        s[32768] = static_cast<float>(p);
        break;
    }
    case 6:
        // Synthetic workload: 16 saws, one-pole smoothing, alternating pan.
        for (unsigned i = 0; i < n; ++i) {
            float a = 0.f, b = 0.f;
            for (unsigned j = 0; j < 16; ++j) {
                float p = s[j] + (110.f + 13.f * j) / 48000.f;
                if (p >= 1.f) p -= 1.f;
                s[j] = p;
                const float z = s[16 + j];
                const float y = z + 0.2f * (2.f * p - 1.f - z);
                s[16 + j] = y;
                if (j & 1) b += y;
                else a += y;
            }
            l[i] = 0.125f * a;
            r[i] = 0.125f * b;
        }
        break;
    default: break;
    }
}
