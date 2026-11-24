#pragma once
#include <array>
#include <cstdint>

namespace mao::routing {
// Test-only all-pitch gate. The caller supplies current audio-only evidence
// and resets on source/format/drop changes. No lifetime is extended on loss.
class PianoRouteConsensus {
public:
    using Mask=std::array<bool,88>;
    void reset() { hits_={};previous_=0; }
    Mask step(uint64_t end,uint64_t hop,const Mask &evidence) {
        Mask admitted{};
        if(!end || !hop) {reset();return admitted;}
        if(previous_ && (end<=previous_ || end-previous_!=hop)) hits_={};
        previous_=end;
        for(std::size_t i=0;i<hits_.size();++i) {
            hits_[i]=evidence[i]?(hits_[i]<2?hits_[i]+1:2):0;
            admitted[i]=hits_[i]>=2;
        }
        return admitted;
    }
private:
    std::array<unsigned char,88> hits_{};
    uint64_t previous_=0;
};

// Ownership may persist after confirmation only while the current caller's
// native, spectral and fresh-neural continuation evidence all remain true.
// No note is synthesized and no unconditional release duration is added.
class PianoRouteEpisode {
public:
    using Mask=PianoRouteConsensus::Mask;
    void reset() { seed_.reset();active_={};previous_=0; }
    Mask step(uint64_t end,uint64_t hop,const Mask &evidence,const Mask &continuing) {
        if(!end || !hop) {reset();return {};}
        if(previous_ && (end<=previous_ || end-previous_!=hop)) reset();
        previous_=end;Mask qualified{};
        for(std::size_t i=0;i<qualified.size();++i) qualified[i]=evidence[i]&&continuing[i];
        const auto confirmed=seed_.step(end,hop,qualified);
        for(std::size_t i=0;i<active_.size();++i) active_[i]=(active_[i]||confirmed[i])&&continuing[i];
        return active_;
    }
private:
    PianoRouteConsensus seed_;
    Mask active_{};
    uint64_t previous_=0;
};
}
