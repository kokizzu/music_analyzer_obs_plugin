// Measurement only. No candidates are inserted into the native engine.
#define main native_note_reference_main
#include "analyzer_real_note_samples.cpp"
#undef main
#include "basic_pitch_onnx_decoder.hpp"
#include "basic_pitch_pcm_history.hpp"
#include "basic_pitch_low_guitar_fusion.hpp"
#include <set>
#include <iomanip>

bool low_guitar_present(const mao::NoteGrid &grid, int midi)
{
	for (const auto &row : grid.rows)
		for (const auto &cell : row)
			if (cell.active && cell.midi == midi) return true;
	return false;
}

int main(int argc, char **argv)
{
	if (argc != 7) return 2;
	std::vector<SampleRow> rows;
	if (!read_manifest(join_path(argv[1], "manifest.tsv"), rows)) return 1;
	std::set<std::string> wanted;
	std::ifstream ids(argv[4]);
	for (std::string line; std::getline(ids, line);) if (!line.empty()) wanted.insert(line);
	if (wanted.empty()) return 1;
	const std::string mode = argv[6];
	const bool short_notes = mode == "short-notes" || mode == "short-notes-defaults";
	const bool defaults = mode == "defaults" || mode == "short-notes-defaults";
	if (!short_notes && !defaults && mode != "original") return 2;
	mao::BasicPitchOnnxRuntime runtime;
	if (!runtime.load(argv[2], argv[3])) return 1;
	std::ofstream out(argv[5]);
	if (!out) return 1;
	out << std::setprecision(9);
	out << "sample_id\tfamily\texpected_midi\tsample_rate\tend_sample\tmidi\tnative_present\tmodel_confidence\tmodel_end_sample\tmodel_age_ms\tproposal\tcentroid\tslope\tnoise\tpartial2\tpartial3\tpartial4\tpartial5\n";
	int completed = 0, eligible_clips = 0, proposals = 0;
	for (const auto &row : rows) {
		if (!wanted.count(row.id)) continue;
		std::vector<float> pcm;
		uint32_t rate = 0;
		std::string error;
		if (!read_wav_mono(join_path(argv[1], row.path), pcm, rate, error) || !rate || pcm.empty()) return 1;
		if (short_notes) {
			pcm.insert(pcm.begin(), rate * 2, 0.f);
			pcm.resize(std::max<std::size_t>(pcm.size(), rate * 3), 0.f);
		} else if (pcm.size() < rate * 3) return 1;
		mao::AnalysisSettings settings;
		settings.sample_rate = rate;
		settings.analysis_window_samples = 0;
		settings.analysis_window_seconds = .10f;
		settings.input_mode = mao::AnalysisInputMode::FullMix;
		settings.enable_vocal_detection = settings.enable_other_detection = true;
		if (defaults) {
			settings.input_mode = mao::AnalysisInputMode::Auto;
			settings.enable_other_detection = false;
		}
		const auto hop = std::max<std::size_t>(1, std::lround(rate * .05));
		settings.analysis_interval_seconds = static_cast<float>(hop) / rate;
		auto engine = std::make_unique<mao::AnalysisEngine>();
		std::vector<float> window(mao::resolve_analysis_window_samples(settings), 0.f);
		struct Candidate { mao::FullMixDebugCandidate evidence; bool visible; };
		std::vector<std::vector<Candidate>> frames;
		bool eligible = false;
		for (std::size_t offset = 0; offset + hop <= rate * 3; offset += hop) {
			std::move(window.begin() + hop, window.end(), window.begin());
			std::copy(pcm.begin() + offset, pcm.begin() + offset + hop, window.end() - hop);
			const auto snapshot = engine->analyze(window.data(), window.size(), settings, "Speaker Monitor", 0);
			frames.emplace_back();
			for (std::size_t i = 0; i < std::min(snapshot.full_mix_debug_candidate_count, snapshot.full_mix_debug_candidates.size()); ++i) {
				const auto &c = snapshot.full_mix_debug_candidates[i];
				if (!mao::basic_pitch_low_guitar_native_supported(c, defaults)) continue;
				const bool visible = low_guitar_present(snapshot.guitar_notes, c.midi);
				frames.back().push_back({c, visible});
				eligible |= !visible;
			}
		}
		if (frames.size() != 60) return 1;
		if (eligible) {
			++eligible_clips;
			mao::BasicPitchPcmHistory history;
			mao::BasicPitchOnnxDecoder decoder;
			std::array<float, mao::BasicPitchOnnxRuntime::kInputSamples> waveform = {};
			mao::BasicPitchCausalNotes latest = {}, pending = {};
			uint64_t latest_end = 0, pending_end = 0, ready_end = 0;
			std::size_t frame = 0;
			for (std::size_t offset = 0; offset + hop <= rate * 3; offset += hop, ++frame) {
				const uint64_t end = offset + hop;
				if (ready_end && end >= ready_end) {
					latest = pending; latest_end = pending_end; ready_end = 0;
				}
				const double age = latest_end ? (end - latest_end) * 1000. / rate : -1;
				for (const auto &candidate : frames[frame]) {
					const auto &c = candidate.evidence;
					const float confidence = latest_end ? latest.confidence[c.midi - mao::BasicPitchOnnxDecoder::kMidiOffset] : 0.f;
					const bool proposal = !candidate.visible && age >= 0 && age <= 500 && confidence >= .85f;
					proposals += proposal;
					out << row.id << '\t' << row.family << '\t' << row.midi << '\t' << rate << '\t' << end << '\t' << c.midi << '\t'
					    << candidate.visible << '\t' << confidence << '\t' << latest_end << '\t' << age << '\t' << proposal << '\t'
					    << c.spectral_centroid << '\t' << c.spectral_slope << '\t' << c.local_noise_level << '\t'
					    << c.harmonic_ratios[1] << '\t' << c.harmonic_ratios[2] << '\t' << c.harmonic_ratios[3] << '\t' << c.harmonic_ratios[4] << '\n';
				}
				if (history.push(pcm.data() + offset, hop, rate, waveform)) {
					mao::BasicPitchOnnxOutput tensor;
					if (!runtime.infer(waveform.data(), waveform.size(), tensor)) return 1;
					pending = decoder.decode(tensor); pending_end = end;
					ready_end = end + static_cast<uint64_t>(std::lround(rate * .10));
				}
			}
		}
		++completed;
		out.flush();
		if (completed % 20 == 0) std::fprintf(stderr, "low_guitar_screen: completed=%d/%zu eligible_clips=%d proposals=%d\n", completed, wanted.size(), eligible_clips, proposals);
	}
	std::printf("low_guitar_screen: completed=%d/%zu eligible_clips=%d proposals=%d\n", completed, wanted.size(), eligible_clips, proposals);
	return completed == static_cast<int>(wanted.size()) && out ? 0 : 1;
}
