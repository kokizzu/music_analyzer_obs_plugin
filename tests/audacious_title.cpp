#include "audacious_poll_schedule.hpp"
#include "audacious_title.hpp"
#include "audacious_title_state.hpp"

#include <cassert>
#include <iostream>
#include <string>

int main(int argc, char **argv)
{
	if (argc == 2 && std::string(argv[1]) == "--live") {
		const auto playing = mao::read_audacious_now_playing();
		std::cout << "Main window title: " << playing.window_title << '\n'
		          << "Overlay title: " << playing.song_title << '\n';
		return playing.window_title.empty() ? 1 : 0;
	}
	mao::AudaciousTitleState state;
	mao::AudaciousNowPlaying song;
	song.running = true;
	song.song_title = "Song A";
	assert(!state.update(song));
	assert(state.update(song));
	mao::AudaciousNowPlaying gap;
	gap.running = true;
	assert(!state.update(gap));
	assert(!state.update(song));
	assert(state.current.song_title == "Song A");
	song.song_title = "Transient metadata";
	assert(!state.update(song));
	assert(state.current.song_title == "Song A");
	song.song_title = "Song B";
	assert(!state.update(song));
	assert(state.update(song));
	assert(!state.update(song)); // stable title must not restart scrolling
	assert(!state.update(gap));
	assert(!state.update(gap));
	assert(state.update(gap)); // genuinely unavailable eventually clears
	assert(state.current.song_title.empty());
	using mao::clean_audacious_title;
	using mao::audacious_title_poll_wait;
	using mao::extract_audacious_song_title;
	using mao::find_audacious_main_window_title;
	using mao::make_scrolling_title;

	const std::string wmctrl_output =
		"0x03a00007  0 audacious.Audacious host Artist - Album - Song title\n"
		"0x03a00008  0 audacious.Audacious host Audacious Preferences\n";
	const auto properties = [](const std::string &id) {
		return id == "0x03a00007" ? "WM_WINDOW_ROLE(STRING) = \"mainwindow\"\n" :
			"WM_WINDOW_ROLE(STRING) = \"preferences\"\n";
	};
	assert(find_audacious_main_window_title(wmctrl_output, properties) == "Artist - Album - Song title");
	const std::string auxiliary_first =
		"0x03a00008 0 audacious.Audacious host Very Long - Auxiliary - Window Title That Must Never Win\n";
	assert(find_audacious_main_window_title(auxiliary_first + wmctrl_output, properties) == "Artist - Album - Song title");
	assert(find_audacious_main_window_title(auxiliary_first, properties).empty());
	assert(find_audacious_main_window_title(wmctrl_output, [](const std::string &) { return std::string{}; }).empty());
	assert(find_audacious_main_window_title(wmctrl_output, [](const std::string &) {
		return "WM_WINDOW_ROLE(STRING) = \"mainwindow\"\n";
	}).empty()); // multiple main windows must not be guessed
	assert(find_audacious_main_window_title("0xBAD;cmd 0 audacious.Audacious host Bad\n", properties).empty());

	assert(extract_audacious_song_title("Artist - Album - Song title") == "Song title");
	assert(extract_audacious_song_title("Videos - AI - AmbassadorsOfChrist1 (03:36) - Audacious") == "AmbassadorsOfChrist1");
	assert(extract_audacious_song_title("Artist - Album - Song - Part Two (Live) (04:12) - Audacious") == "Song - Part Two");
	assert(extract_audacious_song_title("Artist - Album - Song (Official Music Video) [abc123] (03:36) - Audacious") == "Song [abc123]");
	assert(extract_audacious_song_title("Artist - Album - Song (Pop-Punk Cover) (12:05) - Audacious") == "Song (Pop-Punk Cover)");
	assert(extract_audacious_song_title("Artist - Album - Song (123:45) - Audacious") == "Song");
	assert(extract_audacious_song_title("Artist - Album - Song (12:99) - Audacious") == "Song (12:99)");
	assert(extract_audacious_song_title("Artist - Album - Song - Live - Audacious") == "Song - Live");
	assert(extract_audacious_song_title("Artist - filename.flac") == "filename.flac");
	assert(extract_audacious_song_title("Audacious - filename.mp3") == "filename.mp3");
	assert(extract_audacious_song_title("filename.ogg [Audacious]") == "filename.ogg");
	assert(extract_audacious_song_title("Artist - Album - Tést") == "Tést");

	// Exact window-title rule: remove Artist and Album, keep only the Title
	// field and YouTube ID, then strip recognized presentation-only tags.
	assert(extract_audacious_song_title(
		       "music-yt - flac_output - GMS Live - Sambut Sang Raja "
		       "(Official Music Video) [drKw4ogAqsAJ]") ==
	       "GMS Live - Sambut Sang Raja [drKw4ogAqsAJ]");

	assert(clean_audacious_title("GMS Live - Sambut Sang Raja (Official Video...)") ==
	       "GMS Live - Sambut Sang Raja");
	assert(clean_audacious_title("GMS Live - Sambut Sang Raja (Official Music Video)") ==
	       "GMS Live - Sambut Sang Raja");
	assert(clean_audacious_title("GMS Live - Sambut Sang Raja (Official Lyric Video)") ==
	       "GMS Live - Sambut Sang Raja");
	assert(clean_audacious_title("GMS Live - Sambut Sang Raja (Official Lyrics Video)") ==
	       "GMS Live - Sambut Sang Raja");
	assert(clean_audacious_title("GMS Live - Sambut Sang Raja (Official Video Music)") ==
	       "GMS Live - Sambut Sang Raja");
	assert(clean_audacious_title("GMS Live - Sambut Sang Raja (Live)") ==
	       "GMS Live - Sambut Sang Raja");
	assert(clean_audacious_title("GMS Live - Sambut Sang Raja (Live at Jakarta)") ==
	       "GMS Live - Sambut Sang Raja (Live at Jakarta)");

	assert(clean_audacious_title("OCEANS (Pop-Punk Cover) [OVvN_YzWEgc]") ==
	       "OCEANS (Pop-Punk Cover) [OVvN_YzWEgc]");
	assert(clean_audacious_title("OCEANS (Official Music Video) [OVvN_YzWEgc]") ==
	       "OCEANS [OVvN_YzWEgc]");
	assert(clean_audacious_title("OCEANS (Official Video Music) [OVvN_YzWEgc] music-yt") ==
	       "OCEANS [OVvN_YzWEgc]");
	assert(clean_audacious_title("OCEANS (Official Video Music) [OVvN_YzWEgc].music-yt") ==
	       "OCEANS [OVvN_YzWEgc]");
	assert(clean_audacious_title("愛昧ショコラーテ -PandaBoYremix- [0qomiyjPNDc]") ==
	       "愛昧ショコラーテ -PandaBoYremix- [0qomiyjPNDc]");

	assert(make_scrolling_title("Short", 12, 100) == "Short");
	assert(make_scrolling_title("ABCDEFGHIJ", 5, 0) == "ABCDE");
	assert(make_scrolling_title("ABCDEFGHIJ", 5, 8) == "IJ   ");
	assert(make_scrolling_title("ABCDEFGHIJ", 5, 10) == "   --");
	assert(make_scrolling_title("愛昧ショコラーテ", 4, 0) == "愛昧ショ");
	assert(make_scrolling_title("ABCDEFGHIJ", 0, 0).empty());

	using namespace std::chrono_literals;
	assert(audacious_title_poll_wait(0ms) == 1000ms);
	assert(audacious_title_poll_wait(50ms) == 950ms);
	assert(audacious_title_poll_wait(999ms) == 1ms);
	assert(audacious_title_poll_wait(1000ms) == 0ms);
	assert(audacious_title_poll_wait(1750ms) == 0ms);

	std::cout << "audacious title tests passed\n";
	return 0;
}
