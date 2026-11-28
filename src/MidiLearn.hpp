#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <cstddef>
namespace evasion {
// Fixed-size atomic mapping storage. UI arms a stable parameter index; audio thread consumes CCs.
// One mapping per parameter; multiple parameters may share a CC. No heap allocations or locks.
// Store and restore snapshot away from active processing for coherent whole-bank recall.
template<size_t N> class MidiLearn {
    static_assert(N>0 && N<65535);
    static_assert(std::atomic<uint64_t>::is_always_lock_free,"requires lock-free 64-bit atomics");
    static_assert(std::atomic<int>::is_always_lock_free,"requires lock-free int atomics");
    std::array<std::atomic<uint64_t>,N> entries_{};
    std::atomic<int> armed_{-1};
    static uint64_t pack(int ch,int cc,uint16_t lo,uint16_t hi,bool inv) noexcept {
        return 1ull | (uint64_t(ch-1)<<1) | (uint64_t(cc)<<5) | (uint64_t(lo)<<12) | (uint64_t(hi)<<28) | (uint64_t(inv)<<44);
    }
public:
    using Snapshot=std::array<uint64_t,N>;
    MidiLearn() noexcept {for(auto& e:entries_)e.store(0);}
    void arm(size_t index) noexcept{if(index<N)armed_.store(int(index));}
    void cancel() noexcept{armed_.store(-1);}
    void clear(size_t i) noexcept{if(i<N)entries_[i].store(0);}
    bool map(size_t i,int channel,int cc,float lo=0,float hi=1,bool invert=false) noexcept {
        if(i>=N||channel<1||channel>16||cc<0||cc>127||!std::isfinite(lo)||!std::isfinite(hi)||lo<0||hi>1||lo>hi)return false;
        entries_[i].store(pack(channel,cc,uint16_t(std::lround(lo*65535)),uint16_t(std::lround(hi*65535)),invert));return true;
    }
    template<class Apply> void onCC(int channel,int cc,int value,Apply&& apply) noexcept {
        if(channel<1||channel>16||cc<0||cc>127||value<0||value>127)return;
        const int a=armed_.exchange(-1);if(a>=0)map(size_t(a),channel,cc);
        for(size_t i=0;i<N;++i){const auto m=entries_[i].load();if(!(m&1)||int((m>>1)&15)+1!=channel||int((m>>5)&127)!=cc)continue;
            const float lo=float((m>>12)&65535)/65535,hi=float((m>>28)&65535)/65535;float t=float(value)/127;if((m>>44)&1)t=1-t;apply(i,lo+(hi-lo)*t);}
    }
    Snapshot snapshot()const noexcept{Snapshot s{};for(size_t i=0;i<N;++i)s[i]=entries_[i].load();return s;}
    bool restore(const Snapshot& s) noexcept {for(auto m:s){if(m==0)continue;if(!(m&1)||(m>>45)||((m>>12)&65535)>((m>>28)&65535))return false;}cancel();for(size_t i=0;i<N;++i)entries_[i].store(s[i]);return true;}
};
}
