// LoogriGram: plays videos that Telegram for Android never finished writing.
//
// Its converter writes "ftyp", an "mdat" header without a size, then the
// sound and the pictures as they leave the encoders. The size and the index
// ("moov": the decoder settings, where each frame is and when it is shown)
// come last. That app can upload the file before they do, for one when it
// converts the same video again while the first upload waits in its queue.
// No player opens such a file, although each frame that arrived is whole.
//
// Finish() makes the missing ending. The frames are found by walking the
// data, the H.264 settings by trying which ones decode without an error.
// What was never uploaded stays missing: the video is just shorter.
//
// Both clients have this file, LoogriGram-Desktop and LoogriGram-Android:
// change the two together. It needs only libavcodec, and it is C++14
// because Android's native code is.
#pragma once

#include <cstdint>
#include <functional>
#include <vector>

namespace UnfinishedVideo {

constexpr auto kHeadSize = 48;
constexpr auto kDataHeaderOffset = 32;
constexpr auto kDataHeaderSize = 16;

struct Ending {
	// Replaces the kDataHeaderSize bytes at kDataHeaderOffset.
	uint8_t dataHeader[kDataHeaderSize] = { 0 };

	// Follows the last byte. Empty when the file has its index already and
	// only the header was sent unfinished.
	std::vector<uint8_t> index;
};

// By the first kHeadSize bytes of a file.
bool Recognize(const uint8_t *head, int64_t size);

// Width and height are the message's: the file has them nowhere. It can take
// seconds, "cancelled" is asked all the way.
bool Finish(
	const uint8_t *data,
	int64_t size,
	int width,
	int height,
	const std::function<bool()> &cancelled,
	Ending &result);

} // namespace UnfinishedVideo
