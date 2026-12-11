/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "history/view/history_view_contact_status.h"

#include "lang/lang_keys.h"
#include "ui/controls/userpic_button.h"
#include "ui/widgets/menu/menu_add_action_callback_factory.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/checkbox.h"
#include "ui/widgets/labels.h"
#include "ui/widgets/popup_menu.h"
#include "ui/widgets/tooltip.h"
#include "ui/wrap/padding_wrap.h"
#include "ui/layers/generic_box.h"
#include "ui/text/format_values.h" // Ui::FormatPhone
#include "ui/text/text_utilities.h"
#include "ui/layers/generic_box.h"
#include "ui/ui_utility.h"
#include "core/click_handler_types.h"
#include "core/ui_integration.h"
#include "history/history.h"
#include "data/data_emoji_statuses.h"
#include "data/data_peer.h"
#include "data/data_user.h"
#include "data/data_chat.h"
#include "data/data_channel.h"
#include "data/data_changes.h"
#include "data/data_document.h"
#include "data/data_session.h"
#include "data/data_forum_topic.h"
#include "data/stickers/data_custom_emoji.h"
#include "window/main_window.h"
#include "window/window_session_controller.h"
#include "apiwrap.h"
#include "main/main_session.h"
#include "base/timer.h"
#include "base/unixtime.h"
#include "styles/style_chat.h"
#include "styles/style_chat_helpers.h"
#include "styles/style_layers.h"
#include "styles/style_info.h"
#include "styles/style_widgets.h"

namespace HistoryView {
namespace {


[[nodiscard]] bool BarCurrentlyHidden(not_null<UserData*> user) {
	const auto settings = user->barSettings();
	if (!settings) {
		return false;
	} else if (!(*settings)) {
		return true;
	} else if (user->isBlocked()) {
		return true;
	} else if (user->isContact()
		&& !((*settings) & PeerBarSetting::ShareContact)) {
		return true;
	}
	// LoogriGram: a group's or channel's bar counted as hidden without a
	// spam flag - every user is new here since contacts went (the user,
	// 2026-12-10).
	return false;
}

void FinalizeSetBotPhotoFirstOpenState(not_null<PeerData*> peer) {
	using State = BotInfo::SetBotPhotoOpenState;

	const auto user = peer->asUser();
	const auto info = user ? user->botInfo.get() : nullptr;
	if (!info || (info->setBotPhotoOpenState != State::Unknown)) {
		return;
	}
	info->setBotPhotoOpenState = peer->owner().history(peer)->lastMessage()
		? State::OpenedWithHistory
		: State::OpenedEmpty;
}

// LoogriGram: PeerCustomStatus fed a line in the new-contact bar reading
// "This account uses X as a custom status next to its name. Such emoji
// statuses are available to all subscribers of Telegram Premium." The
// first half describes a badge this client does not draw and the second
// is an advertisement, so the line is gone and so is what fed it.

// LoogriGram: MakeIconButton() drew the narrow bar's UNARCHIVE and REPORT
// icons - every user is new here since contacts went (the user, 2026-12-10).

[[nodiscard]] object_ptr<Ui::RippleButton> SetupSetBotPhotoButton(
		object_ptr<Ui::RippleButton> button) {
	const auto raw = button.data();

	const auto icon = Ui::CreateChild<Ui::RpWidget>(raw);
	icon->setAttribute(Qt::WA_TransparentForMouseEvents);
	icon->paintRequest(
	) | rpl::on_next([=] {
		auto p = QPainter(icon);
		st::historySetBotPhotoIcon.paintInCenter(p, icon->rect());
	}, icon->lifetime());

	const auto label = Ui::CreateChild<Ui::FlatLabel>(
		raw,
		tr::lng_managed_bot_set_photo(tr::now),
		st::historySetBotPhotoLabel);
	label->setAttribute(Qt::WA_TransparentForMouseEvents);

	raw->sizeValue(
	) | rpl::on_next([=](QSize size) {
		const auto closeWidth = st::historyReplyCancel.width;
		const auto iconWidth = st::historySetBotPhotoIconSize;
		const auto margin = st::historySetBotPhotoLabelMarginRight;
		const auto available = size.width() - closeWidth - margin;
		const auto labelNatural = label->naturalWidth();
		const auto labelWidth = std::max(
			0,
			std::min(labelNatural, available - iconWidth));
		const auto totalContent = iconWidth + labelWidth;
		const auto contentLeft = std::max(0, (available - totalContent) / 2);
		icon->setGeometry(
			contentLeft,
			0,
			iconWidth,
			size.height());
		label->resizeToWidth(labelWidth);
		label->moveToLeft(
			contentLeft + iconWidth,
			(size.height() - label->height()) / 2,
			size.width());
		icon->raise();
		label->raise();
	}, raw->lifetime());

	return button;
}

} // namespace

class ContactStatus::BgButton final : public Ui::RippleButton {
public:
	BgButton(QWidget *parent, const style::FlatButton &st);

protected:
	void paintEvent(QPaintEvent *e) override;

	void onStateChanged(State was, StateChangeSource source) override;

private:
	const style::FlatButton &_st;

};

class ContactStatus::Bar final : public Ui::RpWidget {
public:
	Bar(QWidget *parent, const QString &name);

	void showState(State state);

	[[nodiscard]] rpl::producer<> closeClicks() const;
	[[nodiscard]] rpl::producer<> requestInfoClicks() const;
	[[nodiscard]] rpl::producer<> setBotPhotoClicks() const;

private:
	int resizeGetHeight(int newWidth) override;

	// LoogriGram: no contacts (2026-12-07). The bar offered ADD CONTACT
	// (with the name, and a tooltip when it was elided) and SHARE MY PHONE
	// NUMBER (contacts.acceptContact); see PeerState.
	// LoogriGram: UNARCHIVE, BLOCK and REPORT SPAM (AND LEAVE), with the
	// icons a narrow bar showed instead, went as well - every user is new
	// here since contacts went (the user, 2026-12-10).
	QString _name;
	object_ptr<Ui::IconButton> _close;
	object_ptr<BgButton> _requestChatBg;
	object_ptr<Ui::FlatLabel> _requestChatInfo;
	object_ptr<Ui::RippleButton> _setBotPhoto;

};

ContactStatus::BgButton::BgButton(
	QWidget *parent,
	const style::FlatButton &st)
: RippleButton(parent, st.ripple)
, _st(st) {
}

void ContactStatus::BgButton::onStateChanged(
		State was,
		StateChangeSource source) {
	RippleButton::onStateChanged(was, source);
	update();
}

void ContactStatus::BgButton::paintEvent(QPaintEvent *e) {
	QPainter p(this);

	p.fillRect(e->rect(), isOver() ? _st.overBgColor : _st.bgColor);
	paintRipple(p, 0, 0);
}

ContactStatus::Bar::Bar(QWidget *parent, const QString &name)
: RpWidget(parent)
, _name(name)
, _close(this, st::historyReplyCancel)
, _requestChatBg(this, st::historyContactStatusButton)
, _requestChatInfo(
	this,
	QString(),
	st::historyContactStatusLabel)
, _setBotPhoto(
	SetupSetBotPhotoButton(
		object_ptr<BgButton>(this, st::historyContactStatusButton))) {
	_close->setAccessibleName(tr::lng_cancel(tr::now));
	_requestChatInfo->setAttribute(Qt::WA_TransparentForMouseEvents);
}

void ContactStatus::Bar::showState(State state) {
	using Type = State::Type;
	const auto type = state.type;
	_close->setVisible(type == Type::SetBotPhoto);
	_requestChatInfo->setVisible(type == Type::RequestChatInfo);
	_requestChatBg->setVisible(type == Type::RequestChatInfo);
	_setBotPhoto->setVisible(type == Type::SetBotPhoto);
	_requestChatInfo->setMarkedText(
		(state.requestChatIsBroadcast
			? tr::lng_new_contact_from_request_channel
			: tr::lng_new_contact_from_request_group)(
			tr::now,
			lt_user,
			tr::bold(_name),
			lt_name,
			tr::bold(state.requestChatName),
			tr::marked));
	resizeToWidth(width());
}

rpl::producer<> ContactStatus::Bar::closeClicks() const {
	return _close->clicks() | rpl::to_empty;
}

rpl::producer<> ContactStatus::Bar::requestInfoClicks() const {
	return _requestChatBg->clicks() | rpl::to_empty;
}

rpl::producer<> ContactStatus::Bar::setBotPhotoClicks() const {
	return _setBotPhoto->clicks() | rpl::to_empty;
}

int ContactStatus::Bar::resizeGetHeight(int newWidth) {
	_close->moveToRight(0, 0, newWidth);

	if (!_setBotPhoto->isHidden()) {
		const auto closeHeight = _close->height();
		_setBotPhoto->setGeometry(0, 0, newWidth, closeHeight);
		_close->raise();
		return closeHeight;
	}

	// LoogriGram: the UNARCHIVE, BLOCK and REPORT buttons were laid out
	// here, as icons on a narrow bar - every user is new here since
	// contacts went (the user, 2026-12-10).
	const auto closeWidth = _close->width();
	const auto closeHeight = _close->height();
	const auto available = newWidth - closeWidth;
	const auto skip = st::historyContactStatusMinSkip;
	if (available <= 2 * skip) {
		return closeHeight;
	}
	if (_requestChatInfo->isHidden()) {
		return closeHeight;
	}
	const auto vskip = st::topBarArrowPadding.top();
	_requestChatInfo->resizeToWidth(available - 2 * skip);
	_requestChatInfo->move(skip, vskip);
	const auto newHeight = _requestChatInfo->height() + 2 * vskip;
	_requestChatBg->setGeometry(0, 0, newWidth, newHeight);
	return newHeight;
}

SlidingBar::SlidingBar(
	not_null<Ui::RpWidget*> parent,
	object_ptr<Ui::RpWidget> wrapped)
: _wrapped(parent, std::move(wrapped))
, _shadow(parent) {
	setup(parent);
	_wrapped.hide(anim::type::instant);
	_shadow.hide();
}

void SlidingBar::setup(not_null<Ui::RpWidget*> parent) {
	parent->widthValue(
	) | rpl::on_next([=](int width) {
		_wrapped.resizeToWidth(width);
	}, _wrapped.lifetime());

	_wrapped.geometryValue(
	) | rpl::on_next([=](QRect geometry) {
		_shadow.setGeometry(
			geometry.x(),
			geometry.y() + geometry.height(),
			geometry.width(),
			st::lineWidth);
	}, _shadow.lifetime());

	_shadow.showOn(rpl::combine(
		_wrapped.shownValue(),
		_wrapped.heightValue(),
		rpl::mappers::_1 && rpl::mappers::_2 > 0
	) | rpl::filter([=](bool shown) {
		return (shown == _shadow.isHidden());
	}));
}

void SlidingBar::toggleContent(bool visible) {
	_contentShown = visible;
	if (_shown) {
		_wrapped.toggle(visible, anim::type::normal);
	}
}

void SlidingBar::raise() {
	_wrapped.raise();
	_shadow.raise();
}

void SlidingBar::setVisible(bool visible) {
	_shown = visible;
	if (!_shown) {
		_wrapped.hide(anim::type::instant);
	} else if (_contentShown) {
		_wrapped.show(anim::type::instant);
	} else if (!_wrapped.isHidden() && !_wrapped.animating()) {
		_wrapped.hide(anim::type::instant);
	}
}

void SlidingBar::move(int x, int y) {
	_wrapped.move(x, y);
	_shadow.move(x, y + _wrapped.height());
}

int SlidingBar::height() const {
	return _wrapped.height();
}

rpl::producer<int> SlidingBar::heightValue() const {
	return _wrapped.heightValue();
}

ContactStatus::ContactStatus(
	not_null<Window::SessionController*> window,
	not_null<Ui::RpWidget*> parent,
	not_null<UserData*> user)
: _controller(window)
, _inner(Ui::CreateChild<Bar>(
	parent.get(),
	user->shortName()))
, _bar(parent, object_ptr<Bar>::fromRaw(_inner)) {
	FinalizeSetBotPhotoFirstOpenState(user);
	setupState(user);
	setupHandlers(user);
}

auto ContactStatus::PeerState(not_null<UserData*> user)
-> rpl::producer<State> {
	using SettingsChange = PeerData::BarSettings::Change;
	using Type = State::Type;
	using FlagsChange = UserData::Flags::Change;
	using Flag = UserDataFlag;

	auto changes = user->flagsValue(
	) | rpl::filter([](FlagsChange flags) {
		return flags.diff
			& Flag::Blocked;
	});
	auto managedBotChanges = user->session().changes().peerFlagsValue(
		user,
		Data::PeerUpdate::Flag::ManagedBot);
	auto photoChanges = user->session().changes().peerFlagsValue(
		user,
		Data::PeerUpdate::Flag::Photo);
	// LoogriGram: an auto-archived chat offered UNARCHIVE and BLOCK, a
	// stranger's BLOCK alone, a group's or channel's REPORT SPAM - every
	// user is new here since contacts went (the user, 2026-12-10).
	return rpl::combine(
		std::move(changes),
		user->barSettingsValue(),
		std::move(photoChanges),
		std::move(managedBotChanges)
	) | rpl::map([=](
			FlagsChange flags,
			SettingsChange settings,
			const auto &,
			const auto &) -> State {
		if (flags.value & Flag::Blocked) {
			return { Type::None };
		} else if (settings.value & PeerBarSetting::RequestChat) {
			return {
				.type = Type::RequestChatInfo,
				.requestChatName = user->requestChatTitle(),
				.requestDate = user->requestChatDate(),
				.requestChatIsBroadcast = !!(settings.value
					& PeerBarSetting::RequestChatIsBroadcast),
			};
		} else if (user->botManagerId()) {
			if (const auto info = user->botInfo.get()) {
				if (info->canEditInformation) {
					const auto hasUserpic = user->hasUserpic();
					if (hasUserpic) {
						info->setBotPhotoHidden = true;
					}
					using State = BotInfo::SetBotPhotoOpenState;
					if (info->setBotPhotoOpenState == State::OpenedEmpty
						&& !info->setBotPhotoHidden
						&& !hasUserpic) {
						return { Type::SetBotPhoto };
					}
				}
			}
			return { Type::None };
		} else {
			return { Type::None };
		}
	});
}

void ContactStatus::setupState(not_null<UserData*> user) {
	if (!BarCurrentlyHidden(user)) {
		user->session().api().requestPeerSettings(user);
	}

	_inner->showState({});
	// LoogriGram: a forum's bar was kept off its chat for the topic list to
	// show - every user is new here since contacts went (the user,
	// 2026-12-10).
	PeerState(
		user
	) | rpl::on_next([=](State state) {
		_state = state;
		if (state.type == State::Type::None) {
			_bar.toggleContent(false);
		} else {
			_inner->showState(state);
			_bar.toggleContent(true);
		}
	}, _bar.lifetime());
}

void ContactStatus::setupHandlers(not_null<UserData*> user) {
	setupSetBotPhotoHandler(user);
	setupCloseHandler(user);
	setupRequestInfoHandler(user);
}

// LoogriGram: setupBlockHandler(), setupUnarchiveHandler() and
// setupReportHandler() served BLOCK, UNARCHIVE and REPORT SPAM - every user
// is new here since contacts went (the user, 2026-12-10).

void ContactStatus::setupCloseHandler(not_null<UserData*> user) {
	// LoogriGram: closing any other state hid the server's bar for good
	// (messages.hidePeerSettingsBar); only the bot photo hint has a close
	// button now - every user is new here since contacts went (the user,
	// 2026-12-10).
	_inner->closeClicks(
	) | rpl::on_next([=] {
		if (const auto info = user->botInfo.get()) {
			info->setBotPhotoHidden = true;
		}
		_state = {};
		_bar.toggleContent(false);
	}, _bar.lifetime());
}

void ContactStatus::setupRequestInfoHandler(not_null<PeerData*> peer) {
	const auto request = _bar.lifetime().make_state<mtpRequestId>(0);
	_inner->requestInfoClicks(
	) | rpl::filter([=] {
		return !(*request);
	}) | rpl::on_next([=] {
		_controller->show(Box([=](not_null<Ui::GenericBox*> box) {
			box->setTitle((_state.requestChatIsBroadcast
				? tr::lng_from_request_title_channel
				: tr::lng_from_request_title_group)());

			box->addRow(object_ptr<Ui::FlatLabel>(
				box,
				tr::lng_from_request_body(
					lt_name,
					rpl::single(tr::bold(_state.requestChatName)),
					lt_date,
					rpl::single(tr::marked(langDateTimeFull(
						base::unixtime::parse(_state.requestDate)
					))),
					tr::marked),
				st::boxLabel));

			box->addButton(tr::lng_from_request_understand(), [=] {
				if (*request) {
					return;
				}
				peer->setBarSettings(0);
				*request = peer->session().api().request(
					MTPmessages_HidePeerSettingsBar(peer->input())
				).send();
				box->closeBox();
			});
		}));
	}, _bar.lifetime());
}

void ContactStatus::setupSetBotPhotoHandler(not_null<UserData*> user) {
	_inner->setBotPhotoClicks(
	) | rpl::on_next([=] {
		_controller->showEditPeerBox(user);
	}, _bar.lifetime());
}

void ContactStatus::show() {
	if (!_shown) {
		_shown = true;
		if (_state.type != State::Type::None) {
			_inner->showState(_state);
			_bar.toggleContent(true);
		}
	}
	_bar.show();
}

void ContactStatus::hide() {
	_bar.hide();
}

TopicReopenBar::TopicReopenBar(
	not_null<Ui::RpWidget*> parent,
	not_null<Data::ForumTopic*> topic)
: _topic(topic)
, _reopen(Ui::CreateChild<Ui::FlatButton>(
	parent.get(),
	tr::lng_forum_topic_reopen(tr::now),
	st::historyContactStatusButton))
, _bar(parent, object_ptr<Ui::FlatButton>::fromRaw(_reopen)) {
	setupState();
	setupHandler();
}

void TopicReopenBar::setupState() {
	const auto channel = _topic->channel();
	auto canToggle = !channel
		? (rpl::single(false) | rpl::type_erased)
		: (_topic->my() || channel->amCreator())
		? (rpl::single(true) | rpl::type_erased)
		: channel->adminRightsValue(
		) | rpl::map([=] { return _topic->canToggleClosed(); });

	rpl::combine(
		_topic->session().changes().topicFlagsValue(
			_topic,
			Data::TopicUpdate::Flag::Closed),
		std::move(canToggle)
	) | rpl::on_next([=](const auto &, bool can) {
		_bar.toggleContent(can && _topic->closed());
	}, _bar.lifetime());
}

void TopicReopenBar::setupHandler() {
	_reopen->setClickedCallback([=] {
		_topic->setClosedAndSave(false);
	});
}

} // namespace HistoryView
