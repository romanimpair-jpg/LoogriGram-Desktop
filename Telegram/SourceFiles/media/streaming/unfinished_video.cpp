// LoogriGram: see unfinished_video.h. Both clients have this file, change the
// two together.
#include "unfinished_video.h"

extern "C" {
#include <libavcodec/avcodec.h>
} // extern "C"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <utility>

namespace UnfinishedVideo {
namespace {

constexpr auto kDataOffset = kDataHeaderOffset + kDataHeaderSize;
constexpr auto kMaxAudioFrame = 2048;
constexpr auto kAudioFrameSamples = 1024;
constexpr auto kMaxSamples = 250 * 1000;
constexpr auto kHeaderPictures = 240;
constexpr auto kTestPictures = 45;
constexpr auto kTestKeys = 4;
constexpr auto kSliceStartBytes = 48;
constexpr auto kDefaultQp = 26;
constexpr auto kMaxQp = 51;

// What encoders start from, see Solver::chooseQp().
constexpr int kUsualQps[] = { kDefaultQp, 20, 23, 28 };

// Longer files are not worth reading whole for this.
constexpr auto kMaxSize = int64_t(256 * 1024 * 1024);

// Of the sampling rates that share their band tables only one is tried, the
// decoder can't tell them apart. See ChooseRate().
constexpr int kRates[] = {
	96000, 88200, 64000, 48000, 44100, 32000,
	24000, 22050, 16000, 12000, 11025, 8000,
};
constexpr int kRateGroups[][3] = {
	{ 3, 4, -1 },
	{ 7, 6, -1 },
	{ 5, -1, -1 },
	{ 8, 9, 10 },
	{ 0, 1, -1 },
	{ 2, -1, -1 },
	{ 11, -1, -1 },
};
constexpr int kUsualBitrates[] = {
	32, 48, 64, 96, 128, 160, 192, 256, 320,
};

using Bytes = std::vector<uint8_t>;

struct ContextDeleter {
	void operator()(AVCodecContext *value) const {
		avcodec_free_context(&value);
	}
};
struct FrameDeleter {
	void operator()(AVFrame *value) const {
		av_frame_free(&value);
	}
};
struct PacketDeleter {
	void operator()(AVPacket *value) const {
		av_packet_free(&value);
	}
};
using ContextPointer = std::unique_ptr<AVCodecContext, ContextDeleter>;
using FramePointer = std::unique_ptr<AVFrame, FrameDeleter>;
using PacketPointer = std::unique_ptr<AVPacket, PacketDeleter>;

struct Sample {
	int64_t offset = 0;
	int size = 0;
	bool key = false;
};

struct Tracks {
	std::vector<Sample> video;
	std::vector<Sample> audio;
	int channels = 0;
	int rateGroup = 0;
};

// How the slice headers number the pictures.
struct Numbering {
	int frameBits = 0;
	int orderBits = 0; // Zero if the order is the decoding order.
};

struct Settings {
	Numbering numbering;
	int width = 0;
	int height = 0;
	int qp = kDefaultQp;
	int references = 1;
	bool arithmetic = false; // CABAC, otherwise CAVLC.
	bool deblocking = false;
	bool transform8x8 = false;
	bool constrainedIntra = false;
};

uint32_t ReadInt(const uint8_t *data) {
	return (uint32_t(data[0]) << 24)
		| (uint32_t(data[1]) << 16)
		| (uint32_t(data[2]) << 8)
		| uint32_t(data[3]);
}

class BitReader final {
public:
	// The bytes of a unit, the ones that only guard from false start codes
	// are skipped.
	BitReader(const uint8_t *data, int size);

	uint32_t bits(int count);
	uint32_t ue();
	int se();

	bool failed() const;
	int position() const;

private:
	Bytes _data;
	int _position = 0;
	bool _failed = false;

};

BitReader::BitReader(const uint8_t *data, int size) {
	auto zeros = 0;
	_data.reserve(size);
	for (auto i = 0; i != size; ++i) {
		if (zeros >= 2 && data[i] == 3) {
			zeros = 0;
			continue;
		}
		zeros = data[i] ? 0 : (zeros + 1);
		_data.push_back(data[i]);
	}
}

uint32_t BitReader::bits(int count) {
	auto result = uint32_t(0);
	for (auto i = 0; i != count; ++i, ++_position) {
		const auto index = size_t(_position / 8);
		if (index >= _data.size()) {
			_failed = true;
			return 0;
		}
		result = (result << 1)
			| ((_data[index] >> (7 - (_position % 8))) & 1);
	}
	return result;
}

uint32_t BitReader::ue() {
	auto zeros = 0;
	while (!bits(1)) {
		if (_failed || ++zeros > 16) {
			_failed = true;
			return 0;
		}
	}
	return (uint32_t(1) << zeros) - 1 + bits(zeros);
}

int BitReader::se() {
	const auto value = int(ue());
	return (value & 1) ? ((value + 1) / 2) : -(value / 2);
}

bool BitReader::failed() const {
	return _failed;
}

int BitReader::position() const {
	return _position;
}

class BitWriter final {
public:
	void bits(uint32_t value, int count);
	void ue(uint32_t value);
	void se(int value);

	Bytes finish();

private:
	Bytes _data;
	int _position = 0;

};

void BitWriter::bits(uint32_t value, int count) {
	for (auto i = count; i != 0; --i, ++_position) {
		if (!(_position % 8)) {
			_data.push_back(0);
		}
		_data.back() |= ((value >> (i - 1)) & 1) << (7 - (_position % 8));
	}
}

void BitWriter::ue(uint32_t value) {
	auto length = 1;
	while ((value + 1) >> length) {
		++length;
	}
	bits(0, length - 1);
	bits(value + 1, length);
}

void BitWriter::se(int value) {
	ue((value > 0) ? uint32_t(2 * value - 1) : uint32_t(-2 * value));
}

Bytes BitWriter::finish() {
	bits(1, 1);
	auto result = Bytes();
	auto zeros = 0;
	for (const auto byte : _data) {
		if (zeros >= 2 && byte <= 3) {
			result.push_back(3);
			zeros = 0;
		}
		zeros = byte ? 0 : (zeros + 1);
		result.push_back(byte);
	}
	return result;
}

// Whether a picture starts here: its length in four bytes, then a slice that
// begins with the first block.
bool IsPicture(const uint8_t *data, int64_t left) {
	if (left < 8) {
		return false;
	}
	const auto length = int64_t(ReadInt(data));
	const auto header = data[4];
	const auto type = (header & 0x1F);
	if (length < 4 || length > left - 4 || (header & 0x80)) {
		return false;
	} else if (type != 1 && (type != 5 || !(header & 0x60))) {
		return false;
	}
	auto reader = BitReader(
		data + 5,
		int(std::min(length - 1, int64_t(kSliceStartBytes))));
	const auto block = reader.ue();
	const auto slice = reader.ue();
	const auto settings = reader.ue();
	return !reader.failed()
		&& !block
		&& !settings
		&& (slice == 2 || slice == 7 || (type == 1 && slice < 10));
}

// The slice type for both the "this slice" and "the whole picture" values.
uint32_t ReadSliceStart(BitReader &reader) {
	reader.ue();
	const auto result = reader.ue() % 5;
	reader.ue();
	return result;
}

BitReader SliceReader(const uint8_t *data, const Sample &sample) {
	return BitReader(
		data + sample.offset + 5,
		std::min(sample.size - 5, kSliceStartBytes));
}

bool IsReference(const uint8_t *data, const Sample &sample) {
	return (data[sample.offset + 4] & 0x60) != 0;
}

ContextPointer MakeContext(AVCodecID id) {
	const auto codec = avcodec_find_decoder(id);
	auto result = ContextPointer(
		codec ? avcodec_alloc_context3(codec) : nullptr);
	if (result) {
		// Most of what is tried fails, that is not worth a log line each.
		result->log_level_offset = AV_LOG_TRACE;
		result->thread_count = 1;
	}
	return result;
}

// Frames of raw AAC are not marked in any way. The shortest piece of data
// that the decoder takes as a whole frame is one.
class AudioFrames final {
public:
	AudioFrames(int rateIndex, int channels);

	int sizeAt(const uint8_t *data, int64_t left);

private:
	bool decodes(const uint8_t *data, int size);

	ContextPointer _context;
	FramePointer _frame;
	PacketPointer _packet;

};

Bytes AudioConfig(int rateIndex, int channels) {
	constexpr auto kLowComplexity = 2;
	auto writer = BitWriter();
	writer.bits(kLowComplexity, 5);
	writer.bits(rateIndex, 4);
	writer.bits(channels, 4);
	auto result = writer.finish();
	result[1] &= 0xF8;
	return result;
}

AudioFrames::AudioFrames(int rateIndex, int channels)
: _context(MakeContext(AV_CODEC_ID_AAC))
, _frame(av_frame_alloc())
, _packet(av_packet_alloc()) {
	if (!_context) {
		return;
	}
	const auto config = AudioConfig(rateIndex, channels);
	_context->extradata = static_cast<uint8_t*>(
		av_mallocz(config.size() + AV_INPUT_BUFFER_PADDING_SIZE));
	if (_context->extradata) {
		std::memcpy(_context->extradata, config.data(), config.size());
		_context->extradata_size = int(config.size());
	}
	if (!_context->extradata
		|| avcodec_open2(_context.get(), _context->codec, nullptr) < 0) {
		_context = nullptr;
	}
}

bool AudioFrames::decodes(const uint8_t *data, int size) {
	avcodec_flush_buffers(_context.get());
	_packet->data = const_cast<uint8_t*>(data);
	_packet->size = size;
	const auto result = !avcodec_send_packet(_context.get(), _packet.get())
		&& !avcodec_receive_frame(_context.get(), _frame.get());
	av_frame_unref(_frame.get());
	return result;
}

int AudioFrames::sizeAt(const uint8_t *data, int64_t left) {
	if (!_context || !_frame || !_packet || left <= 0) {
		return 0;
	}
	auto good = int(std::min(left, int64_t(kMaxAudioFrame)));
	if (!decodes(data, good)) {
		return 0;
	}
	auto bad = 0;
	while (good - bad > 1) {
		const auto middle = (good + bad) / 2;
		(decodes(data, middle) ? good : bad) = middle;
	}
	return good;
}

// The data is sound and pictures one after another with nothing in between,
// so what is not the one has to be the other. It ends where neither is.
class Walker final {
public:
	Walker(
		const uint8_t *data,
		int64_t size,
		const std::function<bool()> &cancelled);

	bool walk(Tracks &result);

private:
	bool pictureAt(int64_t offset) const;
	int pictureSize(int64_t offset) const;
	bool onlySoundTillPicture(AudioFrames &audio, int64_t offset) const;
	bool collect(AudioFrames *audio, Tracks &result) const;

	const uint8_t *_data = nullptr;
	const int64_t _size = 0;
	const std::function<bool()> &_cancelled;

};

Walker::Walker(
	const uint8_t *data,
	int64_t size,
	const std::function<bool()> &cancelled)
: _data(data)
, _size(size)
, _cancelled(cancelled) {
}

bool Walker::pictureAt(int64_t offset) const {
	return IsPicture(_data + offset, _size - offset);
}

int Walker::pictureSize(int64_t offset) const {
	return int(ReadInt(_data + offset)) + 4;
}

bool Walker::onlySoundTillPicture(AudioFrames &audio, int64_t offset) const {
	while (offset < _size && !pictureAt(offset)) {
		const auto size = (_cancelled && _cancelled())
			? 0
			: audio.sizeAt(_data + offset, _size - offset);
		if (!size) {
			return false;
		}
		offset += size;
	}
	return true;
}

bool Walker::collect(AudioFrames *audio, Tracks &result) const {
	auto offset = int64_t(kDataOffset);
	while (offset < _size
		&& int(result.video.size() + result.audio.size()) < kMaxSamples) {
		if (_cancelled && _cancelled()) {
			return false;
		}
		auto sample = Sample();
		sample.offset = offset;
		if (pictureAt(offset)) {
			sample.size = pictureSize(offset);
			sample.key = (_data[offset + 4] & 0x1F) == 5;
			result.video.push_back(sample);
		} else {
			sample.size = audio
				? audio->sizeAt(_data + offset, _size - offset)
				: 0;
			if (!sample.size) {
				break;
			}
			result.audio.push_back(sample);
		}
		offset += sample.size;
	}

	// If most of it makes no sense this is not what it looked like.
	return (offset > _size / 2);
}

bool Walker::walk(Tracks &result) {
	auto offset = int64_t(kDataOffset);
	while (offset < _size && pictureAt(offset)) {
		offset += pictureSize(offset);
	}
	if (offset < _size) {
		// The first three bits are the kind of the first element in a frame
		// of sound: one channel or a pair of them.
		result.channels = (_data[offset] >> 5) + 1;
		for (const auto &group : kRateGroups) {
			if (result.channels > 2) {
				break;
			}
			auto audio = AudioFrames(group[0], result.channels);
			if (onlySoundTillPicture(audio, offset)) {
				result.rateGroup = int(&group - &kRateGroups[0]);
				return collect(&audio, result);
			} else if (_cancelled && _cancelled()) {
				return false;
			}
		}
	}
	return collect(nullptr, result);
}

// Every picture is a reference for the next one and they are numbered from
// zero at each key frame. That tells how many bits the numbers take, which
// is the part of the settings all the slice headers depend on.
std::vector<Numbering> FindNumberings(
		const uint8_t *data,
		const std::vector<Sample> &video) {
	struct Picture {
		BitReader reader;
		uint32_t number = 0;
		uint32_t order = 0;
	};
	auto pictures = std::vector<Picture>();
	auto reference = uint32_t(0);
	auto order = uint32_t(0);
	const auto count = std::min(int(video.size()), kHeaderPictures);
	for (auto i = 0; i != count; ++i) {
		const auto &sample = video[i];
		if (sample.key) {
			reference = order = 0;
			continue;
		}
		auto reader = SliceReader(data, sample);
		ReadSliceStart(reader);
		pictures.push_back({ reader, reference + 1, ++order });
		if (IsReference(data, sample)) {
			++reference;
		}
	}
	const auto matches = [](
			BitReader &reader,
			int bits,
			uint32_t expected) {
		return reader.bits(bits) == (expected & ((1U << bits) - 1))
			&& !reader.failed();
	};
	auto result = std::vector<Numbering>();
	if (pictures.size() < 2) {
		// Any numbering fits then.
		return result;
	}
	for (auto frameBits = 4; frameBits <= 16; ++frameBits) {
		const auto check = [&](int orderBits, uint32_t step) {
			for (const auto &picture : pictures) {
				auto reader = picture.reader;
				if (!matches(reader, frameBits, picture.number)
					|| (orderBits
						&& !matches(
							reader,
							orderBits,
							picture.order * step))) {
					return false;
				}
			}
			return true;
		};
		if (!check(0, 0)) {
			continue;
		}
		for (const auto step : { 2, 1 }) {
			for (auto orderBits = 4; orderBits <= 16; ++orderBits) {
				if (check(orderBits, step)) {
					result.push_back({ frameBits, orderBits });
				}
			}
		}
		result.push_back({ frameBits, 0 });
	}
	return result;
}

// Reads the whole header of a picture the way the settings say it is written.
// Returns false if it can't be written that way: a value is out of its range,
// or what fills the last byte before the data is not ones.
bool ReadHeader(
		const uint8_t *data,
		const Sample &sample,
		const Settings &settings,
		int &qpDelta) {
	auto reader = SliceReader(data, sample);
	const auto predicted = (ReadSliceStart(reader) != 2);
	reader.bits(settings.numbering.frameBits);
	if (sample.key) {
		reader.ue();
	}
	reader.bits(settings.numbering.orderBits);
	if (predicted) {
		if (reader.bits(1) && reader.ue() > 31) {
			return false;
		}
		if (reader.bits(1)) {
			while (true) {
				const auto change = reader.ue();
				if (change == 3) {
					break;
				} else if (change > 3 || reader.failed()) {
					return false;
				}
				reader.ue();
			}
		}
	}
	if (sample.key) {
		reader.bits(2);
	} else if (IsReference(data, sample) && reader.bits(1)) {
		while (const auto operation = reader.ue()) {
			if (operation > 6 || reader.failed()) {
				return false;
			} else if (operation != 5) {
				reader.ue();
			}
			if (operation == 3) {
				reader.ue();
			}
		}
	}
	if (settings.arithmetic && predicted && reader.ue() > 2) {
		return false;
	}
	qpDelta = reader.se();
	if (settings.deblocking) {
		const auto mode = reader.ue();
		if (mode > 2) {
			return false;
		} else if (mode != 1) {
			if (std::abs(reader.se()) > 6 || std::abs(reader.se()) > 6) {
				return false;
			}
		}
	}
	if (settings.arithmetic) {
		while (reader.position() % 8) {
			if (!reader.bits(1)) {
				return false;
			}
		}
	}
	return !reader.failed();
}

Bytes SequenceSettings(const Settings &settings) {
	// Generous on purpose, the encoder's own value does not matter.
	constexpr auto kReferences = 4;

	const auto columns = (settings.width + 15) / 16;
	const auto rows = (settings.height + 15) / 16;
	auto writer = BitWriter();
	writer.bits(0x67, 8);
	if (settings.transform8x8) {
		writer.bits(0x6400, 16);
	} else {
		writer.bits(settings.arithmetic ? 0x4D40 : 0x42C0, 16);
	}
	writer.bits((columns * rows > 8192) ? 51 : 41, 8);
	writer.ue(0);
	if (settings.transform8x8) {
		writer.ue(1); // 4:2:0
		writer.ue(0);
		writer.ue(0);
		writer.bits(0, 2);
	}
	writer.ue(settings.numbering.frameBits - 4);
	if (settings.numbering.orderBits) {
		writer.ue(0);
		writer.ue(settings.numbering.orderBits - 4);
	} else {
		writer.ue(2);
	}
	writer.ue(kReferences);
	writer.bits(0, 1);
	writer.ue(columns - 1);
	writer.ue(rows - 1);
	writer.bits(3, 2); // Whole frames, direct 8x8 inference.
	const auto right = (columns * 16 - settings.width) / 2;
	const auto bottom = (rows * 16 - settings.height) / 2;
	writer.bits((right || bottom) ? 1 : 0, 1);
	if (right || bottom) {
		writer.ue(0);
		writer.ue(right);
		writer.ue(0);
		writer.ue(bottom);
	}

	// The colors: BT.709 for HD and BT.601 otherwise, as encoders do it.
	const auto hd = std::min(settings.width, settings.height) >= 720;
	writer.bits(1, 1);
	writer.bits(0, 2);
	writer.bits(1, 1);
	writer.bits(5, 3);
	writer.bits(1, 2); // Limited range, the three values follow.
	for (auto i = 0; i != 3; ++i) {
		writer.bits(hd ? 1 : 6, 8);
	}
	writer.bits(0, 6);
	return writer.finish();
}

Bytes PictureSettings(const Settings &settings) {
	auto writer = BitWriter();
	writer.bits(0x68, 8);
	writer.ue(0);
	writer.ue(0);
	writer.bits(settings.arithmetic ? 1 : 0, 1);
	writer.bits(0, 1);
	writer.ue(0);
	writer.ue(settings.references - 1);
	writer.ue(0);
	writer.bits(0, 3);
	writer.se(settings.qp - kDefaultQp);
	writer.se(0);
	writer.se(0);
	writer.bits(settings.deblocking ? 1 : 0, 1);
	writer.bits(settings.constrainedIntra ? 1 : 0, 1);
	writer.bits(0, 1);
	if (settings.transform8x8) {
		writer.bits(1, 1);
		writer.bits(0, 1);
		writer.se(0);
	}
	return writer.finish();
}

// How much more the pixels differ across the edges of the blocks than inside
// of them.
double TornEdges(const AVFrame *frame) {
	constexpr auto kBlock = 16;
	constexpr auto kPart = 4;

	auto edges = int64_t(0);
	auto edgesCount = int64_t(0);
	auto inside = int64_t(0);
	auto insideCount = int64_t(1);
	const auto add = [&](int position, int difference) {
		if (!(position % kBlock)) {
			edges += std::abs(difference);
			++edgesCount;
		} else if (position % kPart) {
			inside += std::abs(difference);
			++insideCount;
		}
	};
	const auto stride = frame->linesize[0];
	for (auto y = 1; y < frame->height; ++y) {
		const auto line = frame->data[0] + int64_t(y) * stride;
		for (auto x = 1; x < frame->width; ++x) {
			add(x, line[x] - line[x - 1]);
			add(y, line[x] - line[x - stride]);
		}
	}
	return edgesCount
		? ((double(edges) / edgesCount) / (double(inside) / insideCount + 0.01))
		: 0.;
}

// With the wrong settings the decoder loses its way in the data, usually
// within the first rows of a picture.
bool Decodes(
		const uint8_t *data,
		const Sample *pictures,
		int count,
		const Settings &settings,
		double *tornEdges = nullptr) {
	const auto context = MakeContext(AV_CODEC_ID_H264);
	const auto frame = FramePointer(av_frame_alloc());
	const auto packet = PacketPointer(av_packet_alloc());
	if (!context || !frame || !packet) {
		return false;
	}
	context->err_recognition = AV_EF_EXPLODE;
	context->flags |= AV_CODEC_FLAG_LOW_DELAY;
	context->skip_loop_filter = AVDISCARD_ALL;
	if (avcodec_open2(context.get(), context->codec, nullptr) < 0) {
		return false;
	}
	auto shown = 0;
	const auto receive = [&] {
		while (!avcodec_receive_frame(context.get(), frame.get())) {
			const auto whole = !frame->decode_error_flags
				&& !(frame->flags & AV_FRAME_FLAG_CORRUPT);
			if (whole && tornEdges) {
				*tornEdges += TornEdges(frame.get());
			}
			av_frame_unref(frame.get());
			if (!whole) {
				return false;
			}
			++shown;
		}
		return true;
	};
	auto bytes = Bytes();
	const auto append = [&](const uint8_t *unit, size_t size) {
		constexpr uint8_t kStartCode[] = { 0, 0, 0, 1 };
		bytes.insert(bytes.end(), kStartCode, kStartCode + 4);
		bytes.insert(bytes.end(), unit, unit + size);
	};
	for (auto i = 0; i != count; ++i) {
		bytes.clear();
		if (!i) {
			const auto sequence = SequenceSettings(settings);
			const auto picture = PictureSettings(settings);
			append(sequence.data(), sequence.size());
			append(picture.data(), picture.size());
		}
		append(data + pictures[i].offset + 4, pictures[i].size - 4);
		packet->data = bytes.data();
		packet->size = int(bytes.size());
		if (avcodec_send_packet(context.get(), packet.get()) < 0
			|| !receive()) {
			return false;
		}
	}
	return !avcodec_send_packet(context.get(), nullptr)
		&& receive()
		&& (shown == count);
}

class Solver final {
public:
	Solver(
		const uint8_t *data,
		const std::vector<Sample> &video,
		const std::function<bool()> &cancelled);

	bool solve(int width, int height, Settings &result);

private:
	// The settings that the headers allow, and the starting QPs they do.
	struct Option {
		Settings settings;
		std::vector<int> qps;
	};

	std::vector<Option> options() const;
	bool solveFor(Option option, Settings &result) const;
	bool solveRest(Settings settings, Settings &result) const;
	void chooseQp(Option &option) const;
	bool stop() const;

	const uint8_t *_data = nullptr;
	const std::vector<Sample> &_video;
	const std::function<bool()> &_cancelled;

};

Solver::Solver(
	const uint8_t *data,
	const std::vector<Sample> &video,
	const std::function<bool()> &cancelled)
: _data(data)
, _video(video)
, _cancelled(cancelled) {
}

bool Solver::stop() const {
	return _cancelled && _cancelled();
}

std::vector<Solver::Option> Solver::options() const {
	auto result = std::vector<Option>();
	for (const auto &numbering : FindNumberings(_data, _video)) {
		for (const auto flags : { 0, 1, 2, 3 }) {
			auto option = Option();
			option.settings.numbering = numbering;
			option.settings.arithmetic = !(flags & 2);
			option.settings.deblocking = !(flags & 1);
			auto least = 0;
			auto most = 0;
			const auto count = std::min(int(_video.size()), kHeaderPictures);
			const auto till = begin(_video) + count;
			const auto fits = std::all_of(begin(_video), till, [&](
					const Sample &sample) {
				auto delta = 0;
				if (!ReadHeader(_data, sample, option.settings, delta)) {
					return false;
				}
				least = std::min(least, delta);
				most = std::max(most, delta);
				return true;
			});
			if (!fits) {
				continue;
			}
			for (auto qp = -least; qp <= kMaxQp - most; ++qp) {
				option.qps.push_back(qp);
			}

			// By how likely they are, any other order works as well.
			std::stable_sort(
				begin(option.qps),
				end(option.qps),
				[](int a, int b) {
					return std::abs(a - kDefaultQp) < std::abs(b - kDefaultQp);
				});
			result.push_back(option);
		}
	}
	return result;
}

// Without CABAC the data is read the same with any starting QP, a wrong one
// just restores the blocks with a wrong contrast. That is seen at their edges,
// each block continues the ones before it only if those are restored right.
void Solver::chooseQp(Option &option) const {
	auto keys = std::vector<Sample>();
	for (const auto &sample : _video) {
		if (sample.key && int(keys.size()) < kTestKeys) {
			keys.push_back(sample);
		}
	}
	auto best = -1.;
	auto chosen = std::vector<int>();
	for (const auto qp : kUsualQps) {
		if (std::find(begin(option.qps), end(option.qps), qp)
			== end(option.qps)) {
			continue;
		}
		auto settings = option.settings;
		settings.qp = qp;
		auto torn = 0.;
		for (const auto &key : keys) {
			if (stop() || !Decodes(_data, &key, 1, settings, &torn)) {
				option.qps.clear();
				return;
			}
		}
		if (best < 0. || best > torn) {
			best = torn;
			chosen = { qp };
		}
	}
	option.qps = chosen;
}

bool Solver::solveRest(Settings settings, Settings &result) const {
	const auto count = std::min(int(_video.size()), kTestPictures);
	for (const auto constrained : { false, true }) {
		for (auto references = 1; references != 5; ++references) {
			settings.constrainedIntra = constrained;
			settings.references = references;
			if (stop()) {
				return false;
			} else if (Decodes(_data, _video.data(), count, settings)) {
				result = settings;
				return true;
			}
		}
	}
	return false;
}

bool Solver::solveFor(Option option, Settings &result) const {
	if (!option.settings.arithmetic) {
		chooseQp(option);
	}
	for (const auto qp : option.qps) {
		option.settings.qp = qp;
		if (stop()) {
			return false;
		} else if (Decodes(_data, _video.data(), 1, option.settings)
			&& solveRest(option.settings, result)) {
			return true;
		}
	}
	return false;
}

bool Solver::solve(int width, int height, Settings &result) {
	// Some encoders want whole blocks, the converter rounds the size then.
	const auto rounded = [](int value) {
		return std::max((value + 8) / 16, 1) * 16;
	};
	const auto blocks = [](const std::pair<int, int> &size) {
		return std::make_pair((size.first + 15) / 16, (size.second + 15) / 16);
	};
	const auto sizes = std::vector<std::pair<int, int>>{
		{ width, height },
		{ rounded(width), rounded(height) },
		{ height, width },
		{ rounded(height), rounded(width) },
	};
	const auto options = this->options();
	for (auto i = begin(sizes); i != end(sizes); ++i) {
		if (std::any_of(begin(sizes), i, [&](const std::pair<int, int> &was) {
			return blocks(was) == blocks(*i);
		})) {
			continue;
		}
		for (auto option : options) {
			option.settings.width = i->first;
			option.settings.height = i->second;
			for (const auto transform8x8 : { true, false }) {
				option.settings.transform8x8 = transform8x8;
				if (solveFor(option, result)) {
					return true;
				}
			}
		}
	}
	return false;
}

// The converter asks for a key frame each second, so the distance between
// them is the frame rate with its fraction dropped.
void ChooseFrameRate(
		const std::vector<Sample> &video,
		int &timescale,
		int &duration) {
	auto distances = std::map<int, int>();
	auto last = -1;
	for (auto i = 0; i != int(video.size()); ++i) {
		if (video[i].key) {
			if (last >= 0) {
				++distances[i - last];
			}
			last = i;
		}
	}
	auto rate = 30;
	if (!distances.empty()) {
		rate = std::max_element(
			begin(distances),
			end(distances),
			[](const std::pair<const int, int> &a, const std::pair<const int, int> &b) {
				return a.second < b.second;
			})->first;
	}
	rate = std::min(std::max(rate, 5), 120);
	const auto fraction = (rate == 23 || rate == 29 || rate == 59);
	timescale = (fraction ? (rate + 1) : rate) * 1000;
	duration = fraction ? 1001 : 1000;
}

// The rates in a group decode the same, just at another speed. Encoders are
// given round bitrates, so the rate that makes the bitrate round is right. If
// that does not tell, the sound has to be as long as the video, or a bit more
// because the converter writes it ahead.
int ChooseRate(const Tracks &tracks, double videoSeconds) {
	constexpr auto kSameBitrate = 0.02;
	constexpr auto kMaxBehind = 0.3;
	constexpr auto kMaxAhead = 2.;

	auto bytes = int64_t(0);
	for (const auto &sample : tracks.audio) {
		bytes += sample.size;
	}
	const auto samples = double(tracks.audio.size()) * kAudioFrameSamples;
	auto round = std::vector<int>();
	auto fitting = std::vector<int>();
	for (const auto index : kRateGroups[tracks.rateGroup]) {
		if (index < 0) {
			break;
		}
		const auto seconds = samples / kRates[index];
		const auto bitrate = bytes * 8 / (seconds * 1000);
		const auto ahead = seconds - videoSeconds;
		if (std::any_of(
				std::begin(kUsualBitrates),
				std::end(kUsualBitrates),
				[&](int usual) {
					return std::abs(bitrate / usual - 1.) < kSameBitrate;
				})) {
			round.push_back(index);
		}
		if (ahead > -kMaxBehind && ahead < kMaxAhead) {
			fitting.push_back(index);
		}
	}
	return (round.size() == 1)
		? round.front()
		: !fitting.empty()
		? fitting.front()
		: kRateGroups[tracks.rateGroup][0];
}

class BoxWriter final {
public:
	void open(const char (&type)[5]);
	void openFull(const char (&type)[5], uint32_t flags = 0);
	void close();

	void put8(uint32_t value);
	void put16(uint32_t value);
	void put32(uint32_t value);
	void zeros(int count);
	void raw(const Bytes &value);

	Bytes take();

private:
	Bytes _data;
	std::vector<size_t> _opened;

};

void BoxWriter::open(const char (&type)[5]) {
	_opened.push_back(_data.size());
	put32(0);
	for (auto i = 0; i != 4; ++i) {
		put8(uint8_t(type[i]));
	}
}

void BoxWriter::openFull(const char (&type)[5], uint32_t flags) {
	open(type);
	put32(flags);
}

void BoxWriter::close() {
	const auto from = _opened.back();
	const auto size = uint32_t(_data.size() - from);
	for (auto i = 0; i != 4; ++i) {
		_data[from + i] = uint8_t(size >> (24 - 8 * i));
	}
	_opened.pop_back();
}

void BoxWriter::put8(uint32_t value) {
	_data.push_back(uint8_t(value));
}

void BoxWriter::put16(uint32_t value) {
	put8(value >> 8);
	put8(value);
}

void BoxWriter::put32(uint32_t value) {
	put16(value >> 16);
	put16(value);
}

void BoxWriter::zeros(int count) {
	_data.insert(_data.end(), count, 0);
}

void BoxWriter::raw(const Bytes &value) {
	_data.insert(_data.end(), value.begin(), value.end());
}

Bytes BoxWriter::take() {
	return std::move(_data);
}

struct Track {
	const std::vector<Sample> *samples = nullptr;
	int id = 0;
	int timescale = 0;
	int duration = 0; // Of each sample.
	int width = 0;
	int height = 0;

	uint32_t total(int inTimescale) const {
		return uint32_t(
			int64_t(samples->size()) * duration * inTimescale / timescale);
	}
};

void WriteMatrix(BoxWriter &writer) {
	for (const auto value : {
		0x10000, 0, 0,
		0, 0x10000, 0,
		0, 0, 0x40000000,
	}) {
		writer.put32(value);
	}
}

void WriteVideoEntry(BoxWriter &writer, const Settings &settings) {
	const auto sequence = SequenceSettings(settings);
	const auto picture = PictureSettings(settings);
	writer.open("avc1");
	writer.zeros(6);
	writer.put16(1);
	writer.zeros(16);
	writer.put16(settings.width);
	writer.put16(settings.height);
	writer.put32(0x480000); // 72 dpi
	writer.put32(0x480000);
	writer.zeros(4);
	writer.put16(1);
	writer.zeros(32);
	writer.put16(24);
	writer.put16(0xFFFF);
	writer.open("avcC");
	writer.put8(1);
	writer.put8(sequence[1]);
	writer.put8(sequence[2]);
	writer.put8(sequence[3]);
	writer.put8(0xFF); // Lengths take four bytes.
	writer.put8(0xE1);
	writer.put16(uint32_t(sequence.size()));
	writer.raw(sequence);
	writer.put8(1);
	writer.put16(uint32_t(picture.size()));
	writer.raw(picture);
	if (settings.transform8x8) {
		writer.put32(0xFDF8F800); // 4:2:0, 8 bits, 8 bits, no extensions.
	}
	writer.close();
	writer.close();
}

void WriteAudioEntry(BoxWriter &writer, int rateIndex, int channels) {
	const auto config = AudioConfig(rateIndex, channels);
	const auto size = uint32_t(config.size());
	writer.open("mp4a");
	writer.zeros(6);
	writer.put16(1);
	writer.zeros(8);
	writer.put16(channels);
	writer.put16(16);
	writer.zeros(4);
	writer.put32(uint32_t(kRates[rateIndex]) << 16);
	writer.openFull("esds");
	writer.put8(3);
	writer.put8(23 + size);
	writer.zeros(3);
	writer.put8(4);
	writer.put8(15 + size);
	writer.put8(0x40); // AAC
	writer.put8(0x15);
	writer.zeros(11);
	writer.put8(5);
	writer.put8(size);
	writer.raw(config);
	writer.put8(6);
	writer.put8(1);
	writer.put8(2);
	writer.close();
	writer.close();
}

template <typename WriteEntry>
void WriteTrack(
		BoxWriter &writer,
		const Track &track,
		int movieTimescale,
		WriteEntry &&writeEntry) {
	const auto &samples = *track.samples;
	const auto count = uint32_t(samples.size());
	const auto video = (track.width > 0);

	writer.open("trak");
	writer.openFull("tkhd", 7);
	writer.zeros(8);
	writer.put32(track.id);
	writer.zeros(4);
	writer.put32(track.total(movieTimescale));
	writer.zeros(12);
	writer.put16(video ? 0 : 0x100);
	writer.zeros(2);
	WriteMatrix(writer);
	writer.put32(uint32_t(track.width) << 16);
	writer.put32(uint32_t(track.height) << 16);
	writer.close();

	writer.open("mdia");
	writer.openFull("mdhd");
	writer.zeros(8);
	writer.put32(track.timescale);
	writer.put32(track.total(track.timescale));
	writer.put16(0x55C4); // "und"
	writer.zeros(2);
	writer.close();
	writer.openFull("hdlr");
	writer.zeros(4);
	writer.put32(video ? 0x76696465 : 0x736F756E); // "vide" or "soun"
	writer.zeros(13);
	writer.close();

	writer.open("minf");
	if (video) {
		writer.openFull("vmhd", 1);
		writer.zeros(8);
	} else {
		writer.openFull("smhd");
		writer.zeros(4);
	}
	writer.close();
	writer.open("dinf");
	writer.openFull("dref");
	writer.put32(1);
	writer.openFull("url ", 1);
	writer.close();
	writer.close();
	writer.close();

	writer.open("stbl");
	writer.openFull("stsd");
	writer.put32(1);
	writeEntry();
	writer.close();
	writer.openFull("stts");
	writer.put32(1);
	writer.put32(count);
	writer.put32(track.duration);
	writer.close();
	if (video) {
		writer.openFull("stss");
		writer.put32(uint32_t(std::count_if(
			begin(samples),
			end(samples),
			[](const Sample &sample) { return sample.key; })));
		for (auto i = uint32_t(0); i != count; ++i) {
			if (samples[i].key) {
				writer.put32(i + 1);
			}
		}
		writer.close();
	}
	writer.openFull("stsc");
	writer.put32(1);
	writer.put32(1);
	writer.put32(1);
	writer.put32(1);
	writer.close();
	writer.openFull("stsz");
	writer.put32(0);
	writer.put32(count);
	for (const auto &sample : samples) {
		writer.put32(sample.size);
	}
	writer.close();
	writer.openFull("stco");
	writer.put32(count);
	for (const auto &sample : samples) {
		writer.put32(uint32_t(sample.offset));
	}
	writer.close();
	writer.close();

	writer.close();
	writer.close();
	writer.close();
}

Bytes MakeIndex(const Tracks &tracks, const Settings &settings) {
	constexpr auto kMovieTimescale = 1000;

	auto video = Track();
	video.samples = &tracks.video;
	video.id = 1;
	video.width = settings.width;
	video.height = settings.height;
	ChooseFrameRate(tracks.video, video.timescale, video.duration);

	const auto rateIndex = ChooseRate(
		tracks,
		video.total(kMovieTimescale) / double(kMovieTimescale));
	auto sound = Track();
	sound.samples = &tracks.audio;
	sound.id = 2;
	sound.timescale = kRates[rateIndex];
	sound.duration = kAudioFrameSamples;

	auto writer = BoxWriter();
	writer.open("moov");
	writer.openFull("mvhd");
	writer.zeros(8);
	writer.put32(kMovieTimescale);
	writer.put32(std::max(
		video.total(kMovieTimescale),
		sound.total(kMovieTimescale)));
	writer.put32(0x10000);
	writer.put16(0x100);
	writer.zeros(10);
	WriteMatrix(writer);
	writer.zeros(24);
	writer.put32(3);
	writer.close();
	WriteTrack(writer, video, kMovieTimescale, [&] {
		WriteVideoEntry(writer, settings);
	});
	if (!tracks.audio.empty()) {
		WriteTrack(writer, sound, kMovieTimescale, [&] {
			WriteAudioEntry(writer, rateIndex, tracks.channels);
		});
	}
	writer.close();
	return writer.take();
}

// If only the header was sent unfinished, the index is right at the end.
int64_t FindIndex(const uint8_t *data, int64_t size) {
	constexpr uint8_t kType[] = { 'm', 'o', 'o', 'v' };
	constexpr uint8_t kFirst[] = { 'm', 'v', 'h', 'd' };
	for (auto offset = size - 16; offset >= kDataOffset; --offset) {
		if (data[offset + 4] == 'm'
			&& !std::memcmp(data + offset + 4, kType, 4)
			&& !std::memcmp(data + offset + 12, kFirst, 4)
			&& ReadInt(data + offset) == size - offset) {
			return offset;
		}
	}
	return 0;
}

} // namespace

bool Recognize(const uint8_t *head, int64_t size) {
	constexpr uint8_t kHead[] = {
		0, 0, 0, 0x20, 'f', 't', 'y', 'p',
		'i', 's', 'o', 'm', 0, 0, 2, 0,
		'i', 's', 'o', 'm', 'i', 's', 'o', '2',
		0, 'v', 'c', '1', 'm', 'p', '4', '1',
		0, 0, 0, 0x10, 'm', 'd', 'a', 't',
		0, 0, 0, 0, 0, 0, 0, 0,
	};
	constexpr auto kCodec = 24; // "avc1" or "hvc1"
	static_assert(sizeof(kHead) == kHeadSize, "Wrong kHeadSize.");
	return (size > kHeadSize)
		&& (size <= kMaxSize)
		&& (head[kCodec] == 'a' || head[kCodec] == 'h')
		&& !std::memcmp(head, kHead, kCodec)
		&& !std::memcmp(
			head + kCodec + 1,
			kHead + kCodec + 1,
			kHeadSize - kCodec - 1);
}

bool Finish(
		const uint8_t *data,
		int64_t size,
		int width,
		int height,
		const std::function<bool()> &cancelled,
		Ending &result) {
	if (size <= kHeadSize || !Recognize(data, size)) {
		return false;
	}
	auto dataTill = FindIndex(data, size);
	if (!dataTill) {
		auto tracks = Tracks();
		auto settings = Settings();
		if (width < 16
			|| height < 16
			|| width > 8192
			|| height > 8192
			|| !Walker(data, size, cancelled).walk(tracks)
			|| tracks.video.empty()
			|| !tracks.video[0].key
			|| !Solver(data, tracks.video, cancelled).solve(
				width,
				height,
				settings)) {
			return false;
		}
		result.index = MakeIndex(tracks, settings);
		dataTill = size;
	}
	const auto length = uint32_t(dataTill - kDataHeaderOffset);
	std::memcpy(result.dataHeader, data + kDataHeaderOffset, kDataHeaderSize);
	for (auto i = 0; i != 4; ++i) {
		result.dataHeader[i] = uint8_t(length >> (24 - 8 * i));
	}
	return true;
}

} // namespace UnfinishedVideo
