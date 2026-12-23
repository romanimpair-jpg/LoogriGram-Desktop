/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "base/timer.h"
#include "base/weak_ptr.h"

namespace Calls {
class GroupCall;
} // namespace Calls

namespace Data {
class GroupCall;
} // namespace Data

namespace Main {
class Session;
} // namespace Main

namespace MTP {
class Sender;
struct Response;
} // namespace MTP

namespace Calls::Group {

// LoogriGram: no admin or mine - the messages panel read them only in its
// deleted VideoStream mode, for an admin's name line and for who could
// delete a message.
struct Message {
	MsgId id = 0;
	TimeId date = 0;
	not_null<PeerData*> peer;
	TextWithEntities text;
	bool failed = false;
};

struct MessageIdUpdate {
	MsgId localId = 0;
	MsgId realId = 0;
};

// LoogriGram: MessageDeleteRequest went with deleteConfirmed() (below).

// LoogriGram: paying stars bought a live stream comment colour, a pin at
// the top and a place in a donor leaderboard. All of it is deleted, so the
// donor list, the running total and the price on a message go too.

class Messages final : public base::has_weak_ptr {
public:
	Messages(not_null<GroupCall*> call, not_null<MTP::Sender*> api);
	~Messages();

	void send(TextWithTags text);

	// LoogriGram: no setApplyingInitial() or _applyingInitial. They kept the
	// messages already in the call when we joined from adding to the live
	// video stream's paid comment totals, gone with paid comments.
	void received(const MTPDupdateGroupCallMessage &data);
	void received(const MTPDupdateGroupCallEncryptedMessage &data);
	void deleted(const MTPDupdateDeleteGroupCallMessages &data);
	void sent(const MTPDupdateMessageID &data);

	[[nodiscard]] rpl::producer<std::vector<Message>> listValue() const;
	[[nodiscard]] rpl::producer<MessageIdUpdate> idUpdates() const;

	// LoogriGram: requestHiddenShow(), hiddenShowRequested() and
	// deleteConfirmed() are deleted. The media viewer's live video stream,
	// gone with the story viewer, passed its messages panel's requests
	// through them - to show hidden comments, picked up by the story
	// viewer, and to delete a comment, all of a sender's, report spam or
	// ban - and nothing else called them.

private:
	struct Pending {
		TextWithTags text;
	};

	[[nodiscard]] bool ready() const;
	void sendPending();
	void pushChanges();
	void checkDestroying(bool afterChanges = false);

	// LoogriGram: no fromAdmin - it filled Message::admin.
	void received(
		MsgId id,
		const MTPPeer &from,
		const MTPTextWithEntities &message,
		TimeId date,
		bool checkCustomEmoji = false);
	void sent(uint64 randomId, const MTP::Response &response);
	void sent(uint64 randomId, MsgId realId);
	void failed(uint64 randomId, const MTP::Response &response);

	[[nodiscard]] bool skipMessage(const TextWithEntities &text) const;

	const not_null<GroupCall*> _call;
	const not_null<Main::Session*> _session;
	const not_null<MTP::Sender*> _api;

	MsgId _conferenceIdAutoIncrement = 0;
	base::flat_map<uint64, MsgId> _conferenceIdByRandomId;

	base::flat_map<uint64, MsgId> _sendingIdByRandomId;

	Data::GroupCall *_real = nullptr;

	std::vector<Pending> _pending;

	base::Timer _destroyTimer;
	std::vector<Message> _messages;
	base::flat_set<MsgId> _skippedIds;
	rpl::event_stream<std::vector<Message>> _changes;
	rpl::event_stream<MessageIdUpdate> _idUpdates;

	TimeId _ttl = 0;
	bool _changesScheduled = false;

	// LoogriGram: _hiddenShowRequests went with requestHiddenShow().

	rpl::lifetime _lifetime;

};

} // namespace Calls::Group
