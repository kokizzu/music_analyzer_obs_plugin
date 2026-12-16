#include "basic_pitch_onnx_decoder.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

namespace {

bool all_zero(const mao::BasicPitchCausalNotes &notes)
{
	for (float confidence : notes.confidence) {
		if (confidence != 0.0f)
			return false;
	}
	return true;
}

} // namespace

namespace {

bool near(float actual, float expected)
{
	return std::abs(actual - expected) < 1.0e-5f;
}

} // namespace

int main()
{
	mao::BasicPitchOnnxOutput output;
	output.note.assign(mao::BasicPitchOnnxOutput::kFrames * mao::BasicPitchOnnxOutput::kNoteBins, 0.0f);
	const std::size_t stable_note = 48; // MIDI 69 (A4)
	for (std::size_t frame = mao::BasicPitchOnnxDecoder::kCausalFrame - 3;
	     frame <= mao::BasicPitchOnnxDecoder::kCausalFrame + 3; ++frame)
		output.note[frame * mao::BasicPitchOnnxOutput::kNoteBins + stable_note] = 0.80f;
	const std::size_t spike_note = 51;
	output.note[mao::BasicPitchOnnxDecoder::kCausalFrame * mao::BasicPitchOnnxOutput::kNoteBins + spike_note] =
		0.95f;

	mao::BasicPitchOnnxDecoder decoder;
	const mao::BasicPitchCausalNotes decoded = decoder.decode(output);
	if (!near(decoded.confidence[stable_note], 0.80f) || decoded.confidence[spike_note] != 0.0f) {
		std::fprintf(stderr, "basic_pitch_onnx_decoder: stability gate failed\n");
		return 1;
	}

	mao::BasicPitchOnnxOutput malformed = output;
	malformed.note.pop_back();
	if (!all_zero(decoder.decode(malformed))) {
		std::fprintf(stderr, "basic_pitch_onnx_decoder: accepted a short note tensor\n");
		return 1;
	}
	malformed = output;
	malformed.note.push_back(0.95f);
	if (!all_zero(decoder.decode(malformed))) {
		std::fprintf(stderr, "basic_pitch_onnx_decoder: accepted an oversized note tensor\n");
		return 1;
	}

	mao::BasicPitchOnnxOutput non_finite;
	non_finite.note.assign(mao::BasicPitchOnnxOutput::kFrames * mao::BasicPitchOnnxOutput::kNoteBins, 0.0f);
	const auto set_stable = [&](std::size_t note) {
		for (std::size_t frame = mao::BasicPitchOnnxDecoder::kCausalFrame - 3;
		     frame <= mao::BasicPitchOnnxDecoder::kCausalFrame + 3; ++frame)
			non_finite.note[frame * mao::BasicPitchOnnxOutput::kNoteBins + note] = 0.80f;
	};
	const std::size_t nan_note = 52;
	const std::size_t positive_inf_note = 53;
	const std::size_t negative_inf_note = 54;
	set_stable(nan_note);
	set_stable(positive_inf_note);
	set_stable(negative_inf_note);
	non_finite.note[mao::BasicPitchOnnxDecoder::kCausalFrame * mao::BasicPitchOnnxOutput::kNoteBins + nan_note] =
		std::numeric_limits<float>::quiet_NaN();
	non_finite.note[(mao::BasicPitchOnnxDecoder::kCausalFrame - 3) * mao::BasicPitchOnnxOutput::kNoteBins +
			positive_inf_note] = std::numeric_limits<float>::infinity();
	non_finite.note[mao::BasicPitchOnnxDecoder::kCausalFrame * mao::BasicPitchOnnxOutput::kNoteBins +
			negative_inf_note] = -std::numeric_limits<float>::infinity();
	const mao::BasicPitchCausalNotes sanitized = decoder.decode(non_finite);
	for (float confidence : sanitized.confidence) {
		if (!std::isfinite(confidence) || confidence < 0.0f || confidence > 1.0f) {
			std::fprintf(stderr, "basic_pitch_onnx_decoder: emitted invalid confidence\n");
			return 1;
		}
	}
	if (sanitized.confidence[nan_note] != 0.0f || sanitized.confidence[positive_inf_note] != 0.0f ||
	    sanitized.confidence[negative_inf_note] != 0.0f) {
		std::fprintf(stderr, "basic_pitch_onnx_decoder: non-finite probabilities created notes\n");
		return 1;
	}

	mao::BasicPitchOnnxOutput boundary;
	boundary.note.assign(mao::BasicPitchOnnxOutput::kFrames * mao::BasicPitchOnnxOutput::kNoteBins, 0.0f);
	const std::size_t left_boundary_note = 55;
	for (std::size_t frame = 0; frame <= mao::BasicPitchOnnxDecoder::kCausalFrame; ++frame)
		boundary.note[frame * mao::BasicPitchOnnxOutput::kNoteBins + left_boundary_note] = 0.80f;
	if (!near(decoder.decode(boundary).confidence[left_boundary_note], 0.48f)) {
		std::fprintf(stderr, "basic_pitch_onnx_decoder: failed at the first frame boundary\n");
		return 1;
	}
	boundary.note.assign(mao::BasicPitchOnnxOutput::kFrames * mao::BasicPitchOnnxOutput::kNoteBins, 0.0f);
	const std::size_t right_boundary_note = 56;
	for (std::size_t frame = mao::BasicPitchOnnxDecoder::kCausalFrame;
	     frame < mao::BasicPitchOnnxOutput::kFrames; ++frame)
		boundary.note[frame * mao::BasicPitchOnnxOutput::kNoteBins + right_boundary_note] = 0.80f;
	if (!near(decoder.decode(boundary).confidence[right_boundary_note], 0.48f)) {
		std::fprintf(stderr, "basic_pitch_onnx_decoder: failed at the last frame boundary\n");
		return 1;
	}
	boundary.note.assign(mao::BasicPitchOnnxOutput::kFrames * mao::BasicPitchOnnxOutput::kNoteBins, 0.0f);
	boundary.note[left_boundary_note] = 0.95f;
	boundary.note[(mao::BasicPitchOnnxOutput::kFrames - 1) * mao::BasicPitchOnnxOutput::kNoteBins +
		      left_boundary_note] = 0.95f;
	if (!all_zero(decoder.decode(boundary))) {
		std::fprintf(stderr, "basic_pitch_onnx_decoder: decoded a note outside the causal frame\n");
		return 1;
	}
	std::printf("basic_pitch_onnx_decoder: midi=%d confidence=%.2f\n",
		    mao::BasicPitchOnnxDecoder::kMidiOffset + static_cast<int>(stable_note), decoded.confidence[stable_note]);
	return 0;
}
