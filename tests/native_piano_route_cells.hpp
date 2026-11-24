#pragma once
#include "joint_grace_restore.hpp"

namespace mao::routing {
// Test-only projection. Copy a currently retained source cell before clearing
// either source. Refuse a full target column without changing any grid.
inline bool transfer_piano_pitch(NoteGrid &keys,NoteGrid &guitar,NoteGrid &voice,int midi)
{
    if(midi<kFirstAnalyzedMidi || midi>kLastAnalyzedMidi) return false;
    const std::size_t pc=static_cast<std::size_t>(midi%12);
    const NoteCell *best=nullptr;
    for(const auto *grid:{&guitar,&voice}) for(const auto &row:grid->rows)
        if(row[pc].midi==midi && joint::visible_level(row[pc])>0 &&
            (!best || joint::visible_level(row[pc])>joint::visible_level(*best))) best=&row[pc];
    if(!best) return false;
    NoteGrid source{};source.rows[0][pc]=*best;
    if(!joint::restore_erased_note(keys,source,midi)) return false;
    for(auto *grid:{&guitar,&voice}) {
        for(auto &row:grid->rows) if(row[pc].midi==midi) row[pc]={};
        grid->cells[pc]={};
        for(const auto &row:grid->rows)
            if(row[pc].active && (!grid->cells[pc].active || row[pc].level>grid->cells[pc].level)) grid->cells[pc]=row[pc];
    }
    return true;
}
}
