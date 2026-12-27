#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <dlfcn.h>
using Rev = int64_t(*)(int64_t,int64_t);
Rev load(const char* file) {
    auto handle=dlopen(file,RTLD_LOCAL|RTLD_NOW);
    if(!handle){fprintf(stderr,"%s\n",dlerror());exit(2);}
    auto f=reinterpret_cast<Rev>(dlsym(handle,"wrap_bit_rev"));
    if(!f)exit(3);
    return f;
}
int main(int argc,char**argv) {
    auto orig=load(argv[1]), patched=load(argv[2]);
    for(int w=0; w<=62; ++w) {
        int64_t n=int64_t{1}<<w;
        for(int64_t k=0;k<(w<=24?n:4096);++k){
            int64_t i=w<=24?k:int64_t((uint64_t(k)*0x9e3779b97f4a7c15ULL)&(n-1));
            int64_t x=i, rev=0;
            for(int j=0;j<w;++j){rev=(rev<<1)|(x&1);x>>=1;}
            if(orig(i,n)!=rev || patched(i,n)!=rev){printf("mismatch w=%d i=%ld\n",w,i);return 1;}
        }
    }
    puts("PASS exhaustive 0..24 and 4096/width through 62");
}
