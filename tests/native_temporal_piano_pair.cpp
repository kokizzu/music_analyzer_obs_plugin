#include "analyzer.hpp"
#include "temporal_piano_routing.hpp"
#include "note_grid_comparison.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <type_traits>
#include <vector>

namespace mao { unsigned replay_piano_route(AnalysisSnapshot &,const routing::PianoRouteConsensus::Mask &,unsigned &); }
static std::set<int> notes(const mao::NoteGrid &grid) {
    std::set<int> result;
    for(const auto &row:grid.rows) for(const auto &cell:row)
        if(cell.active && cell.midi>=0 && (cell.visual_level<0?cell.level:cell.visual_level)>0) result.insert(cell.midi);
    return result;
}
static std::string text(const std::set<int> &values) {
    std::string result;for(int value:values) result+=(result.empty()?"":",")+std::to_string(value);return result;
}
static std::set<int> all(const mao::AnalysisSnapshot &s) {
    std::set<int> result;for(const auto *grid:{&s.bass_notes,&s.guitar_notes,&s.keyboard_notes,&s.vocal_notes,&s.other_notes,&s.ambiguous_notes}) {
        const auto values=notes(*grid);result.insert(values.begin(),values.end());
    }return result;
}
static bool survivors(mao::NoteGrid before,mao::NoteGrid after) {
    for(auto *grid:{&before,&after}) for(auto &row:grid->rows) for(auto &cell:row)
        if(!cell.active || (cell.visual_level<0?cell.level:cell.visual_level)<=0) cell={};
    return mao_test::surviving_grid_cells_changed(before,after);
}
int main(int argc,char **argv) {
    if(argc!=5) return 2;
    const unsigned rate=std::stoul(argv[2]);if(rate<8000||rate>192000) return 2;
    std::ifstream raw(argv[1],std::ios::binary),evidence(argv[4]);std::ofstream out(argv[3]);if(!raw||!evidence||!out)return 3;
    using Mask=mao::routing::PianoRouteConsensus::Mask;std::map<uint64_t,std::pair<Mask,Mask>> frames;
    std::string line;
    while(std::getline(evidence,line)) {
        std::istringstream row(line);std::string end,seed,body,identity;
        std::getline(row,end,'\t');std::getline(row,seed,'\t');std::getline(row,body,'\t');std::getline(row,identity,'\t');
        const auto parse=[](const std::string &s) {Mask mask{};std::istringstream values(s);std::string value;
            while(std::getline(values,value,',')) if(!value.empty()){int m=std::stoi(value);if(m<21||m>108)throw std::out_of_range("MIDI");mask[m-21]=true;}return mask;};
        frames.emplace(std::stoull(end),std::make_pair(parse(seed),parse(identity)));
    }
    mao::AnalysisSettings settings;settings.sample_rate=rate;settings.analysis_window_seconds=.1f;settings.analysis_interval_seconds=.05f;
    settings.input_mode=mao::AnalysisInputMode::FullMix;
    auto engine=std::make_unique<mao::AnalysisEngine>();mao::routing::PianoRouteEpisode gate;
    const auto hop=std::size_t(std::lround(rate*.05));std::vector<float> fresh(hop),window(mao::resolve_analysis_window_samples(settings),0);
    out<<"end_sample\tbass\tguitar\tkeys\tvoice\tother\tambiguous\tchord\tbpm\tconfidence\tdrums\tafter_keys\tafter_guitar\tafter_voice\tany_lost\tany_added\tunrelated_changed\tsurvivor_changed\tmoved\trefused\tprojection_us\n"<<std::setprecision(6);
    uint64_t end=0;
    while(raw.read(reinterpret_cast<char*>(fresh.data()),fresh.size()*sizeof(float))) {
        for(float value:fresh) if(!std::isfinite(value))return 4;
        end+=hop;std::move(window.begin()+hop,window.end(),window.begin());std::copy(fresh.begin(),fresh.end(),window.end()-hop);
        const auto before=engine->analyze(window.data(),window.size(),settings,"sustained benchmark",0);
        static_assert(std::is_trivially_copyable<mao::AnalysisSnapshot>::value,"Exact untouched-byte comparison needs a value snapshot");
        mao::AnalysisSnapshot after;std::memcpy(&after,&before,sizeof(before));
        const auto start=std::chrono::steady_clock::now();Mask admitted{};
        if(rate==16000||rate==44100||rate==48000) admitted=gate.step(end,hop,frames[end].first,frames[end].second);else gate.reset();
        unsigned refused=0;const auto moved=mao::replay_piano_route(after,admitted,refused);
        const auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
        mao::AnalysisSnapshot comparable;std::memcpy(&comparable,&after,sizeof(after));
        std::memcpy(&comparable.keyboard_notes,&before.keyboard_notes,sizeof(before.keyboard_notes));
        std::memcpy(&comparable.guitar_notes,&before.guitar_notes,sizeof(before.guitar_notes));
        std::memcpy(&comparable.vocal_notes,&before.vocal_notes,sizeof(before.vocal_notes));
        std::memcpy(&comparable.keyboard,&before.keyboard,sizeof(before.keyboard));
        std::memcpy(&comparable.guitar,&before.guitar,sizeof(before.guitar));
        std::memcpy(&comparable.vocal,&before.vocal,sizeof(before.vocal));
        const bool unrelated=std::memcmp(&comparable,&before,sizeof(before))!=0;
        const bool changed=survivors(before.keyboard_notes,after.keyboard_notes)||survivors(before.guitar_notes,after.guitar_notes)||survivors(before.vocal_notes,after.vocal_notes);
        const auto a=all(before),b=all(after);std::set<int> lost,added;
        std::set_difference(a.begin(),a.end(),b.begin(),b.end(),std::inserter(lost,lost.end()));
        std::set_difference(b.begin(),b.end(),a.begin(),a.end(),std::inserter(added,added.end()));
        std::string drums;for(const auto &d:before.drums)if(d.active)drums+=(drums.empty()?"":",")+std::string(d.label);
        out<<end<<'\t'<<text(notes(before.bass_notes))<<'\t'<<text(notes(before.guitar_notes))<<'\t'<<text(notes(before.keyboard_notes))<<'\t'
            <<text(notes(before.vocal_notes))<<'\t'<<text(notes(before.other_notes))<<'\t'<<text(notes(before.ambiguous_notes))<<'\t'
            <<before.global_chord.label<<'\t'<<before.estimated_bpm<<'\t'<<before.bpm_confidence<<'\t'<<drums<<'\t'
            <<text(notes(after.keyboard_notes))<<'\t'<<text(notes(after.guitar_notes))<<'\t'<<text(notes(after.vocal_notes))<<'\t'
            <<text(lost)<<'\t'<<text(added)<<'\t'<<unrelated<<'\t'<<changed<<'\t'<<moved<<'\t'<<refused<<'\t'<<us<<'\n';
    }
    return raw.eof()&&end?0:5;
}
