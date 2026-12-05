#include <kfr/dft.hpp>
#include <cstdio>
int main(){
    for (size_t n:{960,1024,2048,4096}){
        const kfr::dft_plan_real<float> p(n);
        printf("N=%zu scratch=%zu\n",n,p.temp_size);
        p.dump();
    }
}
