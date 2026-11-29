
void run_fixture(const char* path,std::size_t width,std::size_t records,const std::vector<Algorithm>& a) {
    if(!width || width>4096 || !records || records>1048576 || (records&(records-1)))
        throw std::runtime_error("fixture width/count outside bounded power-of-two domain");
    const auto stride=(width+63)/64*64;
    const auto total=stride*records;
    auto owner=std::make_unique<Byte[]>(total+64);
    void* aligned=owner.get();auto space=total+64;
    if(!std::align(64,total,aligned,space))throw std::runtime_error("fixture alignment");
    auto data=static_cast<Byte*>(aligned);
    std::ifstream stream(path,std::ios::binary);
    if(!stream)throw std::runtime_error("cannot open verified fixture");
    for(std::size_t i=0;i<records;++i) {
        stream.read(reinterpret_cast<char*>(data+i*stride),static_cast<std::streamsize>(width));
        if(!stream)throw std::runtime_error("truncated fixture");
    }
    if(stream.peek()!=std::char_traits<char>::eof())throw std::runtime_error("trailing fixture bytes");
    const auto count=std::max<std::size_t>(32768,records);
    std::vector<Case> cases{
        {"fixture-dependent",width,0,stride,records,count,true},
        {"fixture-independent",width,0,stride,records,count,false}
    };
    struct Job {std::size_t alg,which;};std::vector<Job> jobs;
    for(std::size_t i=0;i<a.size();++i)for(std::size_t j=0;j<cases.size();++j)jobs.push_back({i,j});
    std::cout<<"profile,trial,order,algorithm,bits,mode,length,offset,stride,slots,working_set_bytes,calls,input_seed,order_seed,worker_count,warm_calls,status,elapsed_ns,witness\n";
    auto rng=order_seed;
    for(unsigned t=0;t<5;++t) {
        for(std::size_t j=jobs.size();j>1;--j)std::swap(jobs[j-1],jobs[next(rng)%j]);
        unsigned order=0;
        for(auto job:jobs) {
            const auto& x=a[job.alg];const auto& c=cases[job.which];
            std::cout<<"fixture,"<<t<<','<<order++<<','<<x.id<<','<<x.bits<<','<<c.mode<<','<<width<<",0,"
                <<stride<<','<<records<<','<<total<<','<<count<<",42,"<<order_seed<<",1,";
            if(!x.hash){std::cout<<"0,unavailable,,\n";continue;}
            const auto warm=std::min(count,std::max<std::size_t>(records,64));
            const auto w=measure(x,c,data,warm),result=measure(x,c,data,count);
            if(result.ns<=0)throw std::runtime_error("fixture timer resolution");
            std::cout<<warm<<",ok,"<<result.ns<<','<<(result.witness+3*w.witness)<<'\n';
        }
    }
}
