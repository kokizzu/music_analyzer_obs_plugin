#include "native_piano_route_cells.hpp"
#include "native_route_comparison.hpp"
#include <cassert>
#include <cstring>

static mao::NoteCell cell(int midi,float level)
{
    mao::NoteCell value{};value.active=true;value.midi=midi;value.level=level;value.visual_level=level;
    std::strcpy(value.label,"test");return value;
}

int main()
{
    mao::NoteGrid keys{},guitar{},voice{};
    keys.rows[0][0]=cell(72,.4f);keys.cells[0]=keys.rows[0][0];
    guitar.rows[0][0]=cell(60,.2f);guitar.cells[0]=guitar.rows[0][0];
    guitar.rows[1][0]=cell(84,.15f);guitar.rows[0][4]=cell(64,.2f);guitar.cells[4]=guitar.rows[0][4];
    voice.rows[0][0]=cell(60,.3f);voice.cells[0]=voice.rows[0][0];
    const auto preserved=keys.rows[0][0],unrelated=guitar.rows[0][4],donor=voice.rows[0][0];
    assert(mao::routing::transfer_piano_pitch(keys,guitar,voice,60));
    assert(mao_test::same_cell(keys.rows[0][0],preserved));
    assert(mao_test::same_cell(guitar.rows[0][4],unrelated));
    assert(mao_test::same_cell(keys.rows[1][0],donor));
    assert(guitar.cells[0].midi==84 && !voice.cells[0].active);
    assert(!guitar.rows[0][0].active && !voice.rows[0][0].active);
    assert(!mao::routing::transfer_piano_pitch(keys,guitar,voice,60));
    assert(!mao::routing::transfer_piano_pitch(keys,guitar,voice,-1));
    keys={};guitar={};voice={};guitar.rows[0][0]=cell(60,.2f);
    constexpr int occupied[]={24,36,48,72,84,96,108};
    assert(keys.rows.size()<=7);
    for(std::size_t row=0;row<keys.rows.size();++row) keys.rows[row][0]=cell(occupied[row],.2f);
    const auto full=keys,original=guitar;
    assert(!mao::routing::transfer_piano_pitch(keys,guitar,voice,60));
    assert(mao_test::same_grid(keys,full) && mao_test::same_grid(guitar,original));
    guitar={};assert(!mao::routing::transfer_piano_pitch(keys,guitar,voice,60));
}
