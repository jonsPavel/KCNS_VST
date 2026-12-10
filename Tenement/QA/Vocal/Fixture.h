#pragma once
struct VocalFixture {
    unsigned seed=51;
    home::Blade::Filter noise;
    home::Blade::Coeff band=home::Blade::design(2,48000);
    float sample(int i){
        int t=(i/1920)%25;
        seed=1664525u*seed+1013904223u;
        if(t<5)return .15f*noise.run(float(seed>>8)/8388608.f-1,band);
        return (t>=13?.18f:.044f)*std::sin(6.283185307*300*i/48000);
    }
};
