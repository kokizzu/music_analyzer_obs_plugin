#include "temporal_piano_routing.hpp"
#include <cassert>
#include <fstream>
#include <sstream>
#include <string>

int main(int argc,char **argv)
{
    mao::routing::PianoRouteConsensus gate;
    mao::routing::PianoRouteConsensus::Mask evidence{};evidence[60-21]=true;
    assert(!gate.step(50,50,evidence)[60-21]);
    assert(gate.step(100,50,evidence)[60-21]);
    assert(!gate.step(150,50,{})[60-21]);
    assert(!gate.step(200,50,evidence)[60-21]);
    assert(!gate.step(300,50,evidence)[60-21]); // source-clock gap
    assert(!gate.step(300,50,evidence)[60-21]); // duplicate is not a new hop
    gate.reset();assert(!gate.step(350,50,evidence)[60-21]);
    assert(!gate.step(400,0,evidence)[60-21]);
    mao::routing::PianoRouteEpisode episode;
    assert(!episode.step(50,50,evidence,evidence)[60-21]);
    assert(episode.step(100,50,evidence,evidence)[60-21]);
    assert(episode.step(150,50,{},evidence)[60-21]);
    assert(!episode.step(200,50,{}, {})[60-21]);
    assert(!episode.step(250,50,{},evidence)[60-21]); // no resurrection
    assert(!episode.step(300,50,evidence,evidence)[60-21]);
    assert(episode.step(350,50,evidence,evidence)[60-21]);
    assert(!episode.step(450,50,evidence,evidence)[60-21]); // discontinuity
    episode.reset();assert(!episode.step(500,50,{},evidence)[60-21]);
    if(argc==1) return 0;
    if(argc!=4 && argc!=5) return 2;
    const bool identity=argc==5 && std::string(argv[4])=="identity";
    const bool use_episode=identity || (argc==5 && std::string(argv[4])=="episode");
    if(argc==5 && !use_episode) return 2;
    const auto hop=std::stoull(argv[3]);std::ifstream input(argv[1]);std::ofstream output(argv[2]);
    if(!input||!output) return 3;
    gate.reset();episode.reset();std::string line;
    while(std::getline(input,line)) {
        std::istringstream row(line);std::string endpoint,pitches,body,identity_body;
        if(!std::getline(row,endpoint,'\t')) return 4;
        const uint64_t end=std::stoull(endpoint);
        std::getline(row,pitches,'\t');std::getline(row,body,'\t');std::getline(row,identity_body,'\t');
        const auto parse=[](const std::string &text) {
            mao::routing::PianoRouteConsensus::Mask result{};std::istringstream values(text);std::string value;
            while(std::getline(values,value,',')) if(!value.empty()) {
                const int midi=std::stoi(value);if(midi<21||midi>108) throw std::out_of_range("MIDI");
                result[midi-21]=true;
            }
            return result;
        };
        const auto candidates=parse(pitches),continuing=parse(identity?identity_body:body);
        const auto admitted=use_episode?episode.step(end,hop,candidates,continuing):gate.step(end,hop,candidates);
        output<<end<<'\t';bool comma=false;
        for(int i=0;i<88;++i) if(admitted[i]) {if(comma)output<<',';output<<i+21;comma=true;}
        output<<'\n';
    }
    return input.eof()?0:6;
}
