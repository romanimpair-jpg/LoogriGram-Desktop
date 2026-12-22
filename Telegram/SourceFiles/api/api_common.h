/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "data/data_drafts.h"

class History;
class PhotoData;

namespace Data {
class Thread;
} // namespace Data

namespace Api {

inline constexpr auto kScheduledUntilOnlineTimestamp = TimeId(0x7FFFFFFE);

[[nodiscard]] MTPSuggestedPost SuggestToMTP(SuggestOptions suggest);

struct SendOptions {
	PeerData *sendAs = nullptr;
	TimeId scheduled = 0;
	TimeId scheduleRepeatPeriod = 0;
	// LoogriGram: effectId chose a message effect to send with; the picker
	// and the effects themselves are gone (2026-10-04).
	bool silent = false;
	bool handleSupportSwitch = false;
	bool invertCaption = false;
	bool hideViaBot = false;
	bool mediaSpoiler = false;
	bool welcomeTemplate = false;

	// LoogriGram: a file sent as a private reply to a bot in a group, so a
	// reply that vanished mid-upload drops it (upstream 223a15d0ce); set
	// when a group file was confirmed, whether its caption was one of a
	// bot's private commands then, so upload end routes it the same way
	// (upstream 868af03bdb); ported 2026-12-22.
	bool groupEphemeralFileReply = false;
	std::optional<bool> groupEphemeralFileCommand;
	crl::time ttlSeconds = 0;
	SuggestOptions suggest;

	friend inline bool operator==(
		const SendOptions &,
		const SendOptions &) = default;
};
[[nodiscard]] SendOptions DefaultSendWhenOnlineOptions();

enum class SendType {
	Normal,
	Scheduled,
	ScheduledToUser, // For "Send when online".
};

struct SendAction {
	explicit SendAction(
		not_null<Data::Thread*> thread,
		SendOptions options = SendOptions());

	not_null<History*> history;
	SendOptions options;
	FullReplyTo replyTo;
	bool clearDraft = true;
	bool generateLocal = true;
	MsgId replaceMediaOf = 0;

	[[nodiscard]] MTPInputReplyTo mtpReplyTo() const;

	friend inline bool operator==(
		const SendAction &,
		const SendAction &) = default;
};

struct MessageToSend {
	explicit MessageToSend(SendAction action) : action(action) {
	}

	SendAction action;
	TextWithTags textWithTags;
	Data::WebPageDraft webPage;
};

struct RemoteFileInfo {
	MTPInputFile file;
	std::optional<MTPInputFile> thumb;
	std::optional<MTPInputPhoto> videoCover;
	std::vector<MTPInputDocument> attachedStickers;
	bool forceFile = false;

};

struct VideoCoverEdit {
	PhotoData *photo = nullptr;
	bool cleared = false;
	Fn<void(Fn<void(PhotoData*)> done)> refresh;

	[[nodiscard]] explicit operator bool() const {
		return (photo != nullptr) || cleared;
	}
};

} // namespace Api
