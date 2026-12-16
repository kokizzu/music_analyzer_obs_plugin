#include "basic_pitch_onnx_runtime.hpp"

#include <cstdint>
#include <cstdio>
#include <vector>
#include <string>
#if defined(_WIN32)
#include <windows.h>
#endif

int run_test(int argc, char **argv)
{
	const int64_t note_shape[] = {1, 172, 88};
	const int64_t onset_shape[] = {1, 172, 88};
	const int64_t contour_shape[] = {1, 172, 264};
	const int64_t wrong_batch[] = {2, 172, 88};
	const int64_t wrong_frames[] = {1, 171, 88};
	const int64_t wrong_bins[] = {1, 172, 87};
	if (!mao::basic_pitch_onnx_output_shape_matches(note_shape, 3, mao::BasicPitchOnnxOutputKind::Notes) ||
	    !mao::basic_pitch_onnx_output_shape_matches(onset_shape, 3, mao::BasicPitchOnnxOutputKind::Onsets) ||
	    !mao::basic_pitch_onnx_output_shape_matches(contour_shape, 3, mao::BasicPitchOnnxOutputKind::Contours) ||
	    mao::basic_pitch_onnx_output_shape_matches(wrong_batch, 3, mao::BasicPitchOnnxOutputKind::Notes) ||
	    mao::basic_pitch_onnx_output_shape_matches(wrong_frames, 3, mao::BasicPitchOnnxOutputKind::Notes) ||
	    mao::basic_pitch_onnx_output_shape_matches(wrong_bins, 3, mao::BasicPitchOnnxOutputKind::Notes) ||
	    mao::basic_pitch_onnx_output_shape_matches(note_shape, 2, mao::BasicPitchOnnxOutputKind::Notes) ||
	    mao::basic_pitch_onnx_output_shape_matches(nullptr, 3, mao::BasicPitchOnnxOutputKind::Notes) ||
	    mao::basic_pitch_onnx_output_shape_matches(note_shape, 3,
							   static_cast<mao::BasicPitchOnnxOutputKind>(99))) {
		std::fprintf(stderr, "invalid ONNX output tensor shape was accepted\n");
		return 1;
	}
	if (argc != 3) {
		std::fprintf(stderr, "usage: basic_pitch_onnx_runtime_tests ONNXRUNTIME_LIBRARY BASIC_PITCH_MODEL\n");
		return 2;
	}
	mao::BasicPitchOnnxRuntime runtime;
	if (runtime.load("", argv[2]) || runtime.ready() || runtime.last_error().empty() ||
	    runtime.load("missing-basic-pitch-runtime.dll", argv[2]) || runtime.ready() ||
	    runtime.last_error().empty()) {
		std::fprintf(stderr, "invalid runtime path did not fail closed\n");
		return 1;
	}
	if (runtime.load(argv[1], "missing-basic-pitch-model.onnx") || runtime.ready() ||
	    runtime.last_error().empty()) {
		std::fprintf(stderr, "invalid model path did not fail closed\n");
		return 1;
	}
	if (!runtime.load(argv[1], argv[2])) {
		std::fprintf(stderr, "load failed: %s\n", runtime.last_error().c_str());
		return 1;
	}
	std::vector<float> waveform(mao::BasicPitchOnnxRuntime::kInputSamples, 0.0f);
	mao::BasicPitchOnnxOutput output;
	output.note.assign(1, 0.5f);
	output.onset.assign(1, 0.5f);
	output.contour.assign(1, 0.5f);
	if (runtime.infer(waveform.data(), waveform.size() - 1, output)) {
		std::fprintf(stderr, "invalid waveform size was accepted\n");
		return 1;
	}
	if (!output.note.empty() || !output.onset.empty() || !output.contour.empty()) {
		std::fprintf(stderr, "failed inference retained stale output tensors\n");
		return 1;
	}
	if (!runtime.infer(waveform.data(), waveform.size(), output)) {
		std::fprintf(stderr, "infer failed: %s\n", runtime.last_error().c_str());
		return 1;
	}
	if (output.note.size() != mao::BasicPitchOnnxOutput::kFrames * mao::BasicPitchOnnxOutput::kNoteBins ||
	    output.onset.size() != output.note.size() ||
	    output.contour.size() != mao::BasicPitchOnnxOutput::kFrames * mao::BasicPitchOnnxOutput::kContourBins) {
		std::fprintf(stderr, "unexpected ONNX output shape\n");
		return 1;
	}
	std::printf("basic_pitch_onnx_runtime: note=%zu onset=%zu contour=%zu\n", output.note.size(),
		    output.onset.size(), output.contour.size());
	return 0;
}

#if defined(_WIN32)
int wmain(int argc, wchar_t **wide_argv)
{
	std::vector<std::string> strings;
	for (int i = 0; i < argc; ++i) {
		const int size = WideCharToMultiByte(CP_UTF8, 0, wide_argv[i], -1, nullptr, 0, nullptr, nullptr);
		std::string value(static_cast<std::size_t>(size), '\0');
		WideCharToMultiByte(CP_UTF8, 0, wide_argv[i], -1, value.data(), size, nullptr, nullptr);
		strings.push_back(std::move(value));
	}
	std::vector<char *> args;
	for (auto &value : strings) args.push_back(value.data());
	return run_test(argc, args.data());
}
#else
int main(int argc, char **argv) { return run_test(argc, argv); }
#endif
