/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

// LoogriGram: base/unique_qptr.h served only the context menu and
// ui/text/custom_emoji_helper.h only the badges, both deleted (see below).
#include "ui/effects/animations.h"
#include "ui/round_rect.h"

struct TextWithTags;

namespace ChatHelpers {
class Show;
class TabbedPanel;
} // namespace ChatHelpers

namespace Data {
struct ReactionId;
} // namespace Data

namespace Ui {
class ElasticScroll;
class EmojiButton;
class InputField;
class SendButton;
class RpWidget;
} // namespace Ui

namespace Calls::Group {

struct Message;
struct MessageIdUpdate;

// LoogriGram: MessagesMode is deleted. Its VideoStream mode was the media
// viewer's live video stream, gone with the story viewer; the group call
// panel, the one MessagesUi left, always made it in GroupCall mode. With
// the mode go what only the stream used: a host's canManageValue, the
// hiddenShowRequested(), deleteRequests() and lifetime() it subscribed
// to, its context menu (date, copy, delete with report, delete all and
// ban), the admin name line with its live and admin badges, and the
// highlight of a pinned paid comment.
class MessagesUi final {
public:
	MessagesUi(
		not_null<QWidget*> parent,
		std::shared_ptr<ChatHelpers::Show> show,
		rpl::producer<std::vector<Message>> messages,
		rpl::producer<MessageIdUpdate> idUpdates,
		rpl::producer<bool> shown,
		Fn<bool(QPoint)> inputReserved = nullptr);
	~MessagesUi();

	void move(int left, int bottom, int width, int availableHeight);
	void raise();

private:
	struct MessageView;

	void setupList(
		rpl::producer<std::vector<Message>> messages,
		rpl::producer<bool> shown);
	void showList(const std::vector<Message> &list);
	void handleIdUpdates(rpl::producer<MessageIdUpdate> idUpdates);
	void toggleMessage(MessageView &entry, bool shown);
	void setContentFailed(MessageView &entry);
	void setContent(MessageView &entry);
	void updateMessageSize(MessageView &entry);
	bool updateMessageHeight(MessageView &entry);
	void animateMessageSent(MessageView &entry);
	void repaintMessage(MsgId id);
	void recountHeights(std::vector<MessageView>::iterator i, int top);
	void appendMessage(const Message &data);
	// LoogriGram: a message made of a single reaction emoji burst over the
	// video chat (checkReactionContent, startReactionAnimation); no big
	// animations (2026-10-04).
	void setupMessagesWidget();

	void applyGeometry();
	void updateGeometries();

	void updateTopFade();
	void updateBottomFade();

	// LoogriGram: receiveAllMouseEvents() and showContextMenu() are deleted
	// - every click goes through receiveSomeMouseEvents(), as it always did
	// outside the VideoStream mode.
	void receiveSomeMouseEvents();
	void handleClick(const MessageView &entry, QPoint point);

	[[nodiscard]] TextWithEntities nameText(not_null<PeerData*> peer);

	// LoogriGram: no _mode, and no _menu, _canManage, _hiddenShowRequested
	// or _deleteRequests (see above); no _hidden either - it kept the
	// hidden list for a pinned comment's click to bring back. The
	// highlight's ids and animation, and the _liveBadge and _adminBadge
	// texts, went with what used them.
	const not_null<QWidget*> _parent;
	const std::shared_ptr<ChatHelpers::Show> _show;
	const Fn<bool(QPoint)> _inputReserved;
	std::unique_ptr<Ui::ElasticScroll> _scroll;
	Ui::Animations::Simple _scrollToAnimation;
	Ui::RpWidget *_messages = nullptr;
	QImage _canvas;

	std::vector<MessageView> _views;
	style::complex_color _messageBg;
	Ui::RoundRect _messageBgRect;

	//Ui::Animations::Simple _topFadeAnimation;
	//Ui::Animations::Simple _bottomFadeAnimation;
	int _fadeHeight = 0;
	bool _topFadeShown = false;
	bool _bottomFadeShown = false;

	int _left = 0;
	int _bottom = 0;
	int _width = 0;
	int _availableHeight = 0;

	MsgId _revealedSpoilerId = 0;

	rpl::lifetime _lifetime;

};

} // namespace Calls::Group
