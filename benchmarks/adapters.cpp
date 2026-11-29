#include "adapters.hpp"
#include "MurmurHash3.h"
#include <bit>
#include <cstring>
#include <stdexcept>
#include <string_view>
#include <limits>
#if defined(_M_X64) || defined(_M_IX86) || defined(__x86_64__) || defined(__i386__)
#define MSH_X86 1
#include <nmmintrin.h>
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <cpuid.h>
#endif
#endif
#if defined(MSH_XX)
#define XXH_INLINE_ALL
#include "xxhash.h"
static_assert(XXH_VERSION_NUMBER == 803);
#endif
#if defined(MSH_RAPID)
#include "rapidhash.h"
#endif
#if defined(MSH_B3)
#include "blake3.h"
#endif
#if defined(MSH_PICO)
#include "picosha2.h"
#endif
#if defined(MSH_SHANI)
extern "C" void sha256_process_x86(std::uint32_t state[8], const std::uint8_t data[], std::uint32_t length);
#endif
#if defined(MSH_OPENSSL)
#include <openssl/sha.h>
#include <openssl/crypto.h>
#include <openssl/opensslv.h>
#endif

namespace mshbench {
namespace {
constexpr bool little=std::endian::native==std::endian::little;
constexpr auto murmur_rev="07bb4de10a63e8cc2e1724865454eba635742383";
constexpr auto xx_rev="e626a72bc2321cd320e953a0ccf1584cad60f363";
constexpr auto rapid_rev="1ae7842f59f25929a338e5a76e3fa350673e48e1";
constexpr auto blake_rev="df610ddc3b93841ffc59a87e3da659a15910eb46";
constexpr auto pico_rev="161cb3fc4170fa7a3eca9e582cebd27cc4d1fe29";
constexpr auto shani_rev="d03795497f3e4576083fc2cd8fe0b924f24d0bb2";
constexpr auto ssl_rev="636dfadc70ce26f2473870570bfd9ec352806b1d";
constexpr auto missing_dep="optional pinned dependency not enabled";
template<class T> void put(Digest& d, std::size_t at, T n) {
    for(std::size_t i=0;i<sizeof(T);++i) d[at+i]=static_cast<Byte>(n>>(8*i));
}
Digest control(const Byte* p,std::size_t n) {
    Digest d{}; put(d,0,std::uint64_t(reinterpret_cast<std::uintptr_t>(p)) ^ std::uint64_t(n)); return d;
}
Digest m32(const Byte* p,std::size_t n) {
    std::uint32_t h=0; MurmurHash3_x86_32(p,static_cast<int>(n),0,&h);
    Digest d{}; put(d,0,h); return d;
}
Digest m86(const Byte* p,std::size_t n) {
    alignas(16) std::uint32_t h[4]{}; MurmurHash3_x86_128(p,static_cast<int>(n),0,h);
    Digest d{}; for(unsigned i=0;i<4;++i) put(d,4*i,h[i]); return d;
}
Digest m64(const Byte* p,std::size_t n) {
    alignas(16) std::uint64_t h[2]{}; MurmurHash3_x64_128(p,static_cast<int>(n),0,h);
    Digest d{}; put(d,0,h[0]); put(d,8,h[1]); return d;
}
template<std::uint64_t Basis> Digest fnv_bytes(const Byte* p,std::size_t n) {
    std::uint64_t h=Basis;
    for(std::size_t i=0;i<n;++i) {h^=p[i]; h*=1099511628211ull;}
    Digest d{}; put(d,0,h); return d;
}
Digest fnv(const Byte* p,std::size_t n) {return fnv_bytes<14695981039346656037ull>(p,n);}
Digest cybersand_fnv(const Byte* p,std::size_t n) {return fnv_bytes<1469598103934665603ull>(p,n);}
constexpr auto crc_table() {
    std::array<std::uint32_t,256> t{};
    for(unsigned i=0;i<256;++i) {
        std::uint32_t v=i;
        for(int j=0;j<8;++j) v=(v>>1)^((v&1)?0x82f63b78u:0u);
        t[i]=v;
    }
    return t;
}
constexpr auto table=crc_table();
Digest crc_sw(const Byte* p,std::size_t n) {
    std::uint32_t c=0xffffffffu;
    for(std::size_t i=0;i<n;++i) c=(c>>8)^table[(c^p[i])&255u];
    Digest d{}; put(d,0,c^0xffffffffu); return d;
}
#if MSH_X86
#if defined(__GNUC__) && !defined(_MSC_VER)
__attribute__((target("sse4.2"),noinline))
#elif defined(_MSC_VER)
__declspec(noinline)
#endif
Digest crc_hw(const Byte* p,std::size_t n) {
    std::uint32_t c=0xffffffffu;
#if defined(_M_X64) || defined(__x86_64__)
    while(n>=8) {
        std::uint64_t v; std::memcpy(&v,p,8);
        c=static_cast<std::uint32_t>(_mm_crc32_u64(c,v)); p+=8; n-=8;
    }
#else
    while(n>=4) {
        std::uint32_t v; std::memcpy(&v,p,4);
        c=_mm_crc32_u32(c,v); p+=4; n-=4;
    }
#endif
    while(n--) c=_mm_crc32_u8(c,*p++);
    Digest d{}; put(d,0,c^0xffffffffu); return d;
}
#endif
#if MSH_XX
Digest xx64(const Byte* p,std::size_t n) {
    Digest d{}; put(d,0,XXH3_64bits(p,n)); return d;
}
Digest xx128(const Byte* p,std::size_t n) {
    auto h=XXH3_128bits(p,n); Digest d{}; put(d,0,h.low64); put(d,8,h.high64); return d;
}
const char* xx_dispatch() {
#if XXH_VECTOR == XXH_AVX512
    return "compile-time-avx512";
#elif XXH_VECTOR == XXH_AVX2
    return "compile-time-avx2";
#elif XXH_VECTOR == XXH_SSE2
    return "compile-time-sse2";
#elif XXH_VECTOR == XXH_NEON
    return "compile-time-neon";
#else
    return "compile-time-other-or-scalar";
#endif
}
#endif
#if MSH_RAPID
Digest rapid(const Byte* p,std::size_t n) {
    Digest d{}; put(d,0,rapidhash_withSeed(p,n,0)); return d;
}
#endif
#if MSH_B3
Digest blake(const Byte* p,std::size_t n) {
    Digest d{}; blake3_hasher h; blake3_hasher_init(&h);
    blake3_hasher_update(&h,p,n); blake3_hasher_finalize(&h,d.data(),d.size()); return d;
}
#endif
#if MSH_PICO
Digest pico(const Byte* p,std::size_t n) {
    Digest d{}; picosha2::hash256(p,p+n,d.begin(),d.end()); return d;
}
#endif
#if MSH_SHANI
// Benchmark-only one-shot adapter around the pinned public source compression routine.
// The function is selected only after SHA, SSSE3 and SSE4.1 CPUID checks.
Digest sha_ni(const Byte* p,std::size_t n) {
    if(n>std::numeric_limits<std::uint32_t>::max()-128u)
        throw std::runtime_error("SHA-NI benchmark length exceeds adapter bound");
    std::uint32_t state[8]={0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,
                            0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
    const auto full=static_cast<std::uint32_t>(n/64*64);
    if(full) sha256_process_x86(state,p,full);
    const auto rem=n-full;
    Byte tail[128]{};
    std::memcpy(tail,p+full,rem);
    tail[rem]=0x80;
    const std::uint32_t padded=rem<56?64u:128u;
    const auto bits=static_cast<std::uint64_t>(n)*8;
    for(unsigned i=0;i<8;++i) tail[padded-1-i]=static_cast<Byte>(bits>>(8*i));
    // Always at least one block; all calls therefore execute SHA compression.
    sha256_process_x86(state,tail,padded);
    Digest d{};
    for(unsigned i=0;i<8;++i)
        for(unsigned j=0;j<4;++j) d[i*4+j]=static_cast<Byte>(state[i]>>(24-8*j));
    return d;
}
#endif
#if MSH_OPENSSL
Digest ssl(const Byte* p,std::size_t n) {
    Digest d{}; if(!SHA256(p,n,d.data())) throw std::runtime_error("OpenSSL SHA256 failed"); return d;
}
#endif
}
Cpu cpu_features() {
    Cpu c; c.brand="unknown";
#if MSH_X86
    c.x86=true;
    auto cpuid=[](unsigned leaf,unsigned sub,std::array<unsigned,4>& v) {
#if defined(_MSC_VER)
        int x[4]; __cpuidex(x,static_cast<int>(leaf),static_cast<int>(sub));
        for(unsigned i=0;i<4;++i) v[i]=static_cast<unsigned>(x[i]); return true;
#else
        return __get_cpuid_count(leaf,sub,&v[0],&v[1],&v[2],&v[3])!=0;
#endif
    };
    std::array<unsigned,4> v{};
    cpuid(0,0,v); auto max=v[0];
    if(max>=1 && cpuid(1,0,v)) {
        c.sse42=(v[2]&(1u<<20))!=0; c.aes=(v[2]&(1u<<25))!=0;
        c.pclmul=(v[2]&(1u<<1))!=0; c.avx=(v[2]&(1u<<28))!=0;
        c.osxsave=(v[2]&(1u<<27))!=0;
        c.ssse3=(v[2]&(1u<<9))!=0; c.sse41=(v[2]&(1u<<19))!=0;
    }
    if(max>=7 && cpuid(7,0,v)) {
        c.avx2=(v[1]&(1u<<5))!=0; c.avx512f=(v[1]&(1u<<16))!=0; c.sha=(v[1]&(1u<<29))!=0;
    }
    if(cpuid(0x80000000u,0,v) && v[0]>=0x80000004u) {
        char name[49]{};
        for(unsigned i=0;i<3;++i) {cpuid(0x80000002u+i,0,v); std::memcpy(name+16*i,v.data(),16);}
        c.brand=name;
    }
#endif
    return c;
}
std::vector<Algorithm> registry(const Cpu& cpu) {
    const bool shani_ok=cpu.x86 && cpu.sha && cpu.ssse3 && cpu.sse41;
    std::vector<Algorithm> a{
        {"harness-control",0,"baseline-001","none","pointer-only; not a hash","",1,control},
        {"murmur3-x86-32",32,murmur_rev,"u32=0","legacy scalar",little?"":"non-little-endian",16,little?m32:nullptr},
        {"murmur3-x86-128",128,murmur_rev,"u32=0","legacy scalar",little?"":"non-little-endian",16,little?m86:nullptr},
        {"murmur3-x64-128",128,murmur_rev,"u32=0","legacy scalar",little?"":"non-little-endian",16,little?m64:nullptr},
        {"fnv1a-64",64,"standard-14695981039346656037","fixed offset basis","scalar bytewise","",1,fnv},
        {"cybersand-fnv-style",64,"2e8d81dd9510657e537e52a6e9e493e9576bf89c","fixed engine basis 1469598103934665603","scalar bytewise; equivalent byte stream only","",1,cybersand_fnv},
        {"crc32c-table",32,"castagnoli-reflected-82f63b78","init/final xor ffffffff","scalar 256-entry table; checksum","",1,crc_sw},
#if MSH_X86
        {"crc32c-sse42",32,"castagnoli-reflected-82f63b78","init/final xor ffffffff","CPUID-gated SSE4.2 CRC instruction; checksum",cpu.sse42?"":"CPUID SSE4.2 absent",1,cpu.sse42?crc_hw:nullptr},
#else
        {"crc32c-sse42",32,"castagnoli-reflected-82f63b78","init/final xor ffffffff","none","not x86",1,nullptr},
#endif
#if MSH_XX
        {"xxh3-64",64,xx_rev,"default secret; unseeded",xx_dispatch(),"",1,xx64},
        {"xxh3-128",128,xx_rev,"default secret; unseeded",xx_dispatch(),"",1,xx128},
#else
        {"xxh3-64",64,xx_rev,"default secret; unseeded","none",missing_dep,1,nullptr},
        {"xxh3-128",128,xx_rev,"default secret; unseeded","none",missing_dep,1,nullptr},
#endif
#if MSH_RAPID
        {"rapidhash-64-fast",64,rapid_rev,"u64=0; default secret","scalar integer multiply FAST","",1,rapid},
#else
        {"rapidhash-64-fast",64,rapid_rev,"u64=0; default secret","none",missing_dep,1,nullptr},
#endif
#if MSH_B3
        {"blake3-256",256,blake_rev,"unkeyed","upstream build/runtime auto; instruction path unverified","",1,blake},
#else
        {"blake3-256",256,blake_rev,"unkeyed","none",missing_dep,1,nullptr},
#endif
#if MSH_PICO
        {"sha256-picosha2",256,pico_rev,"unkeyed","portable C++; includes one-shot buffer/setup","",1,pico},
#else
        {"sha256-picosha2",256,pico_rev,"unkeyed","none",missing_dep,1,nullptr},
#endif
#if MSH_OPENSSL
        {"sha256-openssl-3.5.0",256,ssl_rev,"unkeyed","library dispatch unverified","",1,ssl},
#else
        {"sha256-openssl-3.5.0",256,ssl_rev,"unkeyed","none","external pinned OpenSSL build not enabled",1,nullptr},
#endif
#if MSH_SHANI
        {"sha256-sha-ni-direct",256,shani_rev,"unkeyed","direct pinned SHA-NI block routine; CPUID SHA+SSSE3+SSE4.1",shani_ok?"":"required SHA/SSSE3/SSE4.1 CPUID bits absent",1,shani_ok?sha_ni:nullptr}
#else
        {"sha256-sha-ni-direct",256,shani_rev,"unkeyed","none","optional SHA-Intrinsics source absent or unsupported compiler/architecture",1,nullptr}
#endif
    };
    return a;
}
std::string hex(const Digest& d,unsigned bits) {
    constexpr char digits[]="0123456789abcdef"; std::string s;
    for(unsigned i=0;i<bits/8;++i) {s+=digits[d[i]>>4];s+=digits[d[i]&15];} return s;
}
void check_known_answers(const std::vector<Algorithm>& a) {
    // Expected values fixed independently of the measured adapters. Integer digests use LE bytes.
    struct Kat {const char* id; const char* key; const char* expected;};
    constexpr Kat k[]={
        {"murmur3-x86-32","","00000000"},{"murmur3-x86-32","hello","47fa8b24"},
        {"murmur3-x86-128","","00000000000000000000000000000000"},
        {"murmur3-x86-128","hello","a044242bf7de91dbb631db9ab631db9a"},
        {"murmur3-x64-128","","00000000000000000000000000000000"},
        {"murmur3-x64-128","hello","029bbd41b3a7d8cb191dae486a901e5b"},
        {"fnv1a-64","","25232284e49cf2cb"},{"fnv1a-64","hello","0bbdaa8046d830a4"},
        {"cybersand-fnv-style","","83039d73b00f6514"},{"cybersand-fnv-style","hello","a1c71e13150d5a00"},
        {"crc32c-table","","00000000"},{"crc32c-table","123456789","839206e3"},
        {"crc32c-sse42","","00000000"},{"crc32c-sse42","123456789","839206e3"},
        {"xxh3-64","","c294d3380580062d"},{"xxh3-64","hello","fddc625c55e85595"},
        {"xxh3-128","","7f498d4624c30160d8984701d306aa99"},
        {"xxh3-128","hello","1838525eaacf79c77f3e1b07adc1e9b5"},
        {"rapidhash-64-fast","","aecdcee24bdc3803"},
        {"rapidhash-64-fast","hello","46795fb451762d2e"},
        {"blake3-256","","af1349b9f5f9a1a6a0404dea36dcc9499bcb25c9adc112b7cc9a93cae41f3262"},
        {"blake3-256","abc","6437b3ac38465133ffb63b75273a8db548c558465d79db03fd359c6cd5bd9d85"},
        {"sha256-sha-ni-direct","","e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
        {"sha256-sha-ni-direct","abc","ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
        {"sha256-sha-ni-direct","abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq","248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"},
        {"sha256-picosha2","","e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
        {"sha256-picosha2","abc","ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
        {"sha256-openssl-3.5.0","","e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
        {"sha256-openssl-3.5.0","abc","ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"}
    };
#if MSH_OPENSSL
    if(OPENSSL_version_major()!=3 || OPENSSL_version_minor()!=5 || OPENSSL_version_patch()!=0)
        throw std::runtime_error("Unexpected loaded OpenSSL version");
#endif
    for(const auto& alg:a) {
        if(!alg.hash || alg.bits==0) continue;
        unsigned count=0;
        for(const auto& v:k) if(std::string_view(alg.id)==v.id) {
            alignas(64) Byte input[64]{};
            const auto n=std::strlen(v.key); std::memcpy(input,v.key,n);
            auto got=hex(alg.hash(input,n),alg.bits);
            if(got!=v.expected) throw std::runtime_error(std::string(alg.id)+" KAT "+v.key+": "+got+" != "+v.expected);
            ++count;
        }
        if(count<2) throw std::runtime_error(std::string(alg.id)+" missing KATs");
    }
    // Engine hash_integer emits least-significant bytes first at the declared integer width.
    constexpr Byte encoded[]={0x78,0x56,0x34,0x12,0xff,0x00,0x00};
    if(hex(cybersand_fnv(encoded,sizeof(encoded)),64)!="04d34ab9431b75ef")
        throw std::runtime_error("CyberSand byte-stream encoding KAT mismatch");
    // Check SHA multi-block and two-block-padding vectors against independent SHA-256 known answers.
    alignas(64) Byte repeated[1024]; std::memset(repeated,'a',sizeof(repeated));
    for(const auto& alg:a) if(alg.hash && std::string_view(alg.id).starts_with("sha256-")) {
        if(hex(alg.hash(repeated,64),256)!="ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb" ||
           hex(alg.hash(repeated,1000),256)!="41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3")
            throw std::runtime_error(std::string(alg.id)+" SHA multi-block KAT mismatch");
    }
    // Cross-check supported offsets and CRC dispatch over deterministic nontrivial tails.
    alignas(64) Byte data[512]{}, offset[576]{};
    for(unsigned i=0;i<sizeof(data);++i) data[i]=static_cast<Byte>(i*197u+73u);
    for(unsigned off:{1u,7u,15u,16u}) {
        std::memcpy(offset+off,data,sizeof(data));
        for(const auto& alg:a) if(alg.hash && alg.bits && off%alg.alignment==0)
            for(std::size_t n:{0u,1u,3u,4u,7u,8u,15u,16u,17u,31u,32u,33u,63u,64u,65u,127u,255u,511u})
                if(alg.hash(data,n)!=alg.hash(offset+off,n))
                    throw std::runtime_error(std::string(alg.id)+" offset mismatch");
#if MSH_SHANI && MSH_PICO
        for(const auto& alg:a) if(alg.hash==sha_ni)
            for(std::size_t n=0;n<=sizeof(data);++n)
                if(pico(data,n)!=sha_ni(offset+off,n)) throw std::runtime_error("SHA-NI/portable parity mismatch");
#endif
#if MSH_X86
        for(const auto& alg:a) if(alg.hash==crc_hw)
            for(std::size_t n=0;n<=sizeof(data);++n)
                if(crc_sw(data,n)!=crc_hw(offset+off,n)) throw std::runtime_error("CRC dispatch parity mismatch");
#endif
    }
}
}
