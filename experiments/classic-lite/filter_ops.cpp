#include "candidate.hpp"
using namespace msh_classic;
extern "C" bool cl_filter(const Digest& a,const Digest& b,const Byte* x,const Byte* y,std::size_t n) {
    return verify_precomputed_hit(a,b,x,n,y,n);
}
extern "C" bool cl_equal(const Digest&,const Digest&,const Byte* x,const Byte* y,std::size_t n) {
    return n==0 || std::memcmp(x,y,n)==0;
}
