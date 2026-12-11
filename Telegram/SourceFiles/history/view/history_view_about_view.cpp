/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "history/view/history_view_about_view.h"

#include "api/api_peer_colors.h"
#include "api/api_sending.h"
#include "apiwrap.h"
#include "base/random.h"
#include "base/unixtime.h"
#include "ui/effects/premium_stars.h"
#include "chat_helpers/stickers_lottie.h"
#include "core/click_handler_types.h"
#include "data/business/data_business_common.h"
#include "data/stickers/data_custom_emoji.h"
#include "data/data_channel.h"
#include "data/data_document.h"
#include "data/data_emoji_statuses.h"
#include "data/data_photo.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "history/view/media/history_view_media_generic.h"
#include "history/view/media/history_view_service_box.h"
#include "history/view/media/history_view_sticker_player_abstract.h"
#include "history/view/media/history_view_sticker.h"
#include "history/view/history_view_element.h"
#include "history/history.h"
#include "history/history_item.h"
#include "history/history_item_helpers.h"
#include "history/history_item_reply_markup.h"
#include "core/loogrigram_lang.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/chat/chat_style.h"
#include "ui/image/image_location_factory.h"
#include "ui/text/text_utilities.h"
#include "ui/text/text_options.h"
#include "ui/empty_userpic.h"
#include "ui/painter.h"
#include "ui/top_background_gradient.h"
#include "window/window_session_controller.h"
#include "styles/style_chat.h"
#include "styles/style_credits.h"
#include "styles/style_history_view_about_view.h"
#include "styles/style_menu_icons.h"

namespace HistoryView {
namespace {

constexpr auto kLabelOpacity = 0.85;

class EmptyChatLockedBox final
	: public ServiceBoxContent
	, public base::has_weak_ptr {
public:
	enum class Type {
		PremiumRequired,
		PaymentRequired,
		FreeDirect,
	};

	EmptyChatLockedBox(not_null<Element*> parent, Type type);
	~EmptyChatLockedBox();

	int width() override;
	int top() override;
	QSize size() override;
	TextWithEntities title() override;
	TextWithEntities subtitle() override;
	int buttonSkip() override;
	rpl::producer<QString> button() override;
	std::optional<Ui::Premium::MiniStarsType> buttonMinistars() override;
	void draw(
		Painter &p,
		const PaintContext &context,
		const QRect &geometry) override;
	ClickHandlerPtr createViewLink() override;

	bool hideServiceText() override {
		return true;
	}

	void stickerClearLoopPlayed() override;
	std::unique_ptr<StickerPlayer> stickerTakePlayer(
		not_null<DocumentData*> data,
		const Lottie::ColorReplacements *replacements) override;

	bool hasHeavyPart() override;
	void unloadHeavyPart() override;

private:
	const not_null<Element*> _parent;
	Type _type = {};

};

// LoogriGram: UserpicsList, with kMaxCommonChatsUserpics, drew the common
// groups' userpics on the new-user card - every user is new here since
// contacts went (the user, 2026-12-10).

class NewBotThreadDottedLine final : public MediaGenericPart {
public:
	explicit NewBotThreadDottedLine(not_null<Element*> parent);

	void draw(
		Painter &p,
		not_null<const MediaGeneric*> owner,
		const PaintContext &context,
		int outerWidth) const override;
	QSize countOptimalSize() override;
	QSize countCurrentSize(int newWidth) override;

private:
	const not_null<Element*> _parent;

};

NewBotThreadDottedLine::NewBotThreadDottedLine(not_null<Element*> parent)
: _parent(parent) {
}

void NewBotThreadDottedLine::draw(
		Painter &p,
		not_null<const MediaGeneric*> owner,
		const PaintContext &context,
		int outerWidth) const {
	const auto skip = st::monoforumBarUserpicSkip;
	auto pen = context.st->msgServiceBg()->p;
	pen.setWidthF(skip);
	pen.setCapStyle(Qt::RoundCap);
	pen.setDashPattern({ 2., 2. });
	p.setPen(pen);
	const auto top = -st::newBotThreadTopSkip / 2;
	p.drawLine(context.viewport.x(), top, context.viewport.width(), top);
}

QSize NewBotThreadDottedLine::countOptimalSize() {
	return { 0, 0 };
}

QSize NewBotThreadDottedLine::countCurrentSize(int newWidth) {
	return { 0, 0 };
}

auto GenerateChatIntro(
	not_null<Element*> parent,
	Element *replacing,
	const Data::ChatIntro &data,
	Fn<void(not_null<DocumentData*>)> sendIntroSticker)
-> Fn<void(
		not_null<MediaGeneric*>,
		Fn<void(std::unique_ptr<MediaGenericPart>)>)> {
	return [=](
			not_null<MediaGeneric*> media,
			Fn<void(std::unique_ptr<MediaGenericPart>)> push) {
		auto pushText = [&](
				TextWithEntities text,
				QMargins margins = {},
				const base::flat_map<uint16, ClickHandlerPtr> &links = {}) {
			if (text.empty()) {
				return;
			}
			push(std::make_unique<MediaGenericTextPart>(
				std::move(text),
				margins,
				st::defaultTextStyle,
				links));
		};
		const auto title = data.customPhrases()
			? data.title
			: tr::lng_chat_intro_default_title(tr::now);
		const auto description = data.customPhrases()
			? data.description
			: tr::lng_chat_intro_default_message(tr::now);
		pushText(tr::bold(title), st::chatIntroTitleMargin);
		pushText({ description }, title.isEmpty()
			? st::chatIntroTitleMargin
			: st::chatIntroMargin);
		// LoogriGram: without a sticker of the peer's own, one was picked at
		// random from the server's greeting set for us to send. That offer
		// is gone; a chat with no intro shows the plain empty-chat line.
		const auto sticker = data.sticker;
		if (!sticker) {
			return;
		}
		const auto part = [=] {
			using Tag = ChatHelpers::StickerLottieSize;
			const auto send = [=] {
				sendIntroSticker(sticker);
			};
			return StickerInBubblePart::Data{
				.sticker = sticker,
				.size = st::chatIntroStickerSize,
				.cacheTag = Tag::ChatIntroHelloSticker,
				.link = std::make_shared<LambdaClickHandler>(send),
			};
		};
		push(std::make_unique<StickerInBubblePart>(
			parent,
			replacing,
			part,
			st::chatIntroStickerPadding));
	};
}

auto GenerateNewBotThread(
	not_null<Element*> parent,
	Element *replacing)
-> Fn<void(
		not_null<MediaGeneric*>,
		Fn<void(std::unique_ptr<MediaGenericPart>)>)> {
	return [=](
			not_null<MediaGeneric*> media,
			Fn<void(std::unique_ptr<MediaGenericPart>)> push) {
		auto pushText = [&](
				TextWithEntities text,
				QMargins margins = {},
				const base::flat_map<uint16, ClickHandlerPtr> &links = {}) {
			if (text.empty()) {
				return;
			}
			push(std::make_unique<MediaGenericTextPart>(
				std::move(text),
				margins,
				st::defaultTextStyle,
				links));
		};
		const auto title = tr::lng_bot_new_thread_title(tr::now);
		const auto description = tr::lng_bot_new_thread_about(tr::now);
		push(std::make_unique<NewBotThreadDottedLine>(parent));
		push(std::make_unique<LambdaGenericPart>(
			QSize(
				st::newThreadAboutIconOuter,
				st::newThreadAboutIconOuter + st::newThreadAboutIconSkip),
			[=](
				Painter &p,
				not_null<const MediaGeneric*> owner,
				const PaintContext &context,
				int outerWidth) {
					const auto size = st::newThreadAboutIconOuter;
					const auto &icon = st::newThreadAboutIcon;
					const auto x = (outerWidth - icon.width()) / 2;
					const auto y = (size - icon.height()) / 2
						+ st::newThreadAboutIconSkip;
					auto hq = PainterHighQualityEnabler(p);
					p.setPen(Qt::NoPen);
					p.setBrush(context.st->msgServiceBgSelected());
					p.drawEllipse(
						(outerWidth - size) / 2,
						st::newThreadAboutIconSkip,
						size,
						size);
					const auto color = context.st->msgServiceFg();
					icon.paint(p, x, y, outerWidth, color->c);
				}));
		pushText(tr::bold(title), st::chatIntroTitleMargin);
		pushText({ description }, st::chatIntroMargin);
		push(std::make_unique<LambdaGenericPart>(
			st::newBotThreadDown.size() / 4 * 3,
			[=, h = st::newBotThreadDown.height() / 2 + st::lineWidth * 4](
				Painter &p,
				not_null<const MediaGeneric*> owner,
				const PaintContext &context,
				int outerWidth) {
					auto color = context.st->msgServiceFg()->c;
					color.setAlphaF(color.alphaF() * kLabelOpacity);
					st::newBotThreadDown.paintInCenter(
						p,
						QRect(0, 0, outerWidth, h),
						color);
			}));

		parent->addVerticalMargins(
			st::newBotThreadTopSkip - st::msgServiceMargin.top(),
			st::msgServiceMargin.top());
	};
}

// LoogriGram: GenerateNewPeerInfo() drew the card atop a stranger's chat:
// name, phone number country, sign-up month, common groups and a "not an
// official account" line - every user is new here since contacts went (the
// user, 2026-12-10).

EmptyChatLockedBox::EmptyChatLockedBox(not_null<Element*> parent, Type type)
: _parent(parent)
, _type(type) {
}

EmptyChatLockedBox::~EmptyChatLockedBox() = default;

int EmptyChatLockedBox::width() {
	return (_type == Type::FreeDirect)
		? st::directMessagesFreeWidth
		: st::premiumRequiredWidth;
}

int EmptyChatLockedBox::top() {
	return st::msgServiceGiftBoxButtonMargins.top();
}

QSize EmptyChatLockedBox::size() {
	return { st::msgServicePhotoWidth, st::msgServicePhotoWidth };
}

TextWithEntities EmptyChatLockedBox::title() {
	return {};
}

int EmptyChatLockedBox::buttonSkip() {
	return st::storyMentionButtonSkip;
}

rpl::producer<QString> EmptyChatLockedBox::button() {
	// LoogriGram: the only button this box ever had said "top up your stars",
	// for the case where the peer charged for a message. Nothing here is for
	// sale, so neither box has a button now.
	return nullptr;
}

auto EmptyChatLockedBox::buttonMinistars()
-> std::optional<Ui::Premium::MiniStarsType> {
	return Ui::Premium::MiniStarsType::SlowStars;
}

TextWithEntities EmptyChatLockedBox::subtitle() {
	return _parent->data()->notificationText();
}

ClickHandlerPtr EmptyChatLockedBox::createViewLink() {
	// LoogriGram: this opened the subscription page for PremiumRequired and
	// the star top-up for a charging peer. Neither is offered, and button()
	// returns nothing, so there is nothing to link.
	return nullptr;
}

void EmptyChatLockedBox::draw(
		Painter &p,
		const PaintContext &context,
		const QRect &geometry) {
	p.setBrush(context.st->msgServiceBg()); // ?
	p.setPen(Qt::NoPen);
	p.drawEllipse(geometry);
	(_type == Type::FreeDirect
		? st::directMessagesIcon
		: st::premiumRequiredIcon).paintInCenter(p, geometry);
}

void EmptyChatLockedBox::stickerClearLoopPlayed() {
}

std::unique_ptr<StickerPlayer> EmptyChatLockedBox::stickerTakePlayer(
		not_null<DocumentData*> data,
		const Lottie::ColorReplacements *replacements) {
	return nullptr;
}

bool EmptyChatLockedBox::hasHeavyPart() {
	return false;
}

void EmptyChatLockedBox::unloadHeavyPart() {
}

QImage GenerateManagedBotImage(not_null<UserData*> user) {
	auto centerColor = QColor();
	auto edgeColor = QColor();
	// LoogriGram: a collectible emoji status used to colour this image.
	// Nothing draws the status itself any more, so the peer's own colour
	// profile decides, falling through to the default userpic colours.
	if (const auto color
		= user->session().api().peerColors().colorProfileFor(user)) {
		if (color->bg.size() > 1) {
			centerColor = color->bg[1];
			edgeColor = color->bg[0];
		}
	}
	if (!centerColor.isValid()) {
		const auto colorIndex = Ui::EmptyUserpic::ColorIndex(
			user->id.value);
		const auto colors = Ui::EmptyUserpic::UserpicColor(colorIndex);
		centerColor = colors.color1->c;
		edgeColor = colors.color2->c;
	}

	const auto size = QSize(
		st::managedBotImageWidth,
		st::managedBotImageHeight);
	auto image = Ui::CreateTopBgGradient(
		size,
		centerColor,
		edgeColor,
		false);
	if (image.isNull()) {
		return image;
	}

	auto p = QPainter(&image);
	auto hq = PainterHighQualityEnabler(p);

	auto iconColor = edgeColor.toHsv();
	iconColor.setHsv(
		iconColor.hsvHue(),
		iconColor.hsvSaturation(),
		std::max(iconColor.value() - 64, 0));
	iconColor = iconColor.toRgb();
	const auto width = size.width();
	const auto height = size.height();
	const auto &icon = st::menuIconBot;
	const auto &points = Ui::PatternBgPoints();
	for (const auto &point : points) {
		const auto cx = point.position.x() * width;
		const auto cy = point.position.y() * height;
		p.save();
		p.setOpacity(point.opacity);
		if (point.scale < 1.) {
			p.translate(cx, cy);
			p.scale(point.scale, point.scale);
			p.translate(-cx, -cy);
		}
		const auto x = int(cx) - icon.width() / 2;
		const auto y = int(cy) - icon.height() / 2;
		icon.paint(p, x, y, width, iconColor);
		p.restore();
	}

	const auto ratio = style::DevicePixelRatio();
	const auto iheight = st::managedBotCodeIcon.height();
	const auto scale = (size.height() * ratio * 100) / iheight;
	auto iconImage = st::managedBotCodeIcon.instance(Qt::white, scale, true);
	iconImage.setDevicePixelRatio(ratio);
	const auto iw = iconImage.width() / ratio;
	const auto ih = iconImage.height() / ratio;
	p.drawImage(
		QRect((width - iw) / 2, (height - ih) / 2, iw, ih),
		iconImage);

	p.end();
	return image;
}

} // namespace

AboutView::AboutView(
	not_null<History*> history,
	not_null<ElementDelegate*> delegate)
: _history(history)
, _delegate(delegate) {
}

AboutView::~AboutView() {
	setItem({}, nullptr);
}

not_null<History*> AboutView::history() const {
	return _history;
}

Element *AboutView::view() const {
	return _item.get();
}

HistoryItem *AboutView::item() const {
	if (const auto element = view()) {
		return element->data();
	}
	return nullptr;
}

bool AboutView::aboveHistory() const {
	if (!_history->peer->isBot() || !_history->isForum()) {
		return true;
	}
	const auto info = _history->peer->asUser()->botInfo.get();
	return !(info->userCreatesTopics
		&& info->startToken.isEmpty()
		&& (!_history->isEmpty() || _history->lastMessage()));
}

void AboutView::setDisplayedEmptyOverride(Fn<bool()> value) {
	_displayedEmptyOverride = std::move(value);
}

bool AboutView::displayedEmpty() const {
	return _displayedEmptyOverride
		? _displayedEmptyOverride()
		: _history->isDisplayedEmpty();
}

bool AboutView::refresh() {
	if (_history->peer->isVerifyCodes()) {
		if (_item) {
			return false;
		}
		setItem(makeAboutVerifyCodes(), nullptr);
		return true;
	}
	const auto user = _history->peer->asUser();
	const auto monoforum = _history->peer->isMonoforum()
		? _history->peer->asChannel()
		: nullptr;
	const auto info = user ? user->botInfo.get() : nullptr;
	if (!info) {
		// LoogriGram: a stranger with a known phone country got the new-user
		// card here - every user is new here since contacts went (the user,
		// 2026-12-10).
		if (user && !user->isSelf() && displayedEmpty()) {
			if (_item) {
				return false;
			} else if (user->requiresPremiumToWrite()) {
				setItem(makePremiumRequired(), nullptr);
			} else if (user->requiresPaymentToWrite()) {
				setItem(makePaymentRequired(), nullptr);
			} else if (const auto &intro = user->businessDetails().intro;
					intro && !user->isBlocked()) {
				make(intro);
			} else {
				setItem(makeEmpty(), nullptr);
			}
			return true;
		} else if (monoforum && displayedEmpty()) {
			if (_item) {
				return false;
			}
			setItem(makeDirectMessagesFree(), nullptr);
			return true;
		}
		if (_item) {
			setItem({}, nullptr);
			return true;
		}
		_version = 0;
		return false;
	} else if (_history->peer->isForum()
			&& info->userCreatesTopics
			&& info->startToken.isEmpty()
			&& (!_history->isEmpty() || _history->lastMessage())) {
		if (_item) {
			return false;
		}
		setItem(makeNewBotThread(), nullptr);
		return true;
	} else if (user->botManagerId()
			&& info
			&& info->description.isEmpty()
			&& info->canEditInformation
			&& _history->isEmpty()
			&& !_history->lastMessage()) {
		if (_item) {
			return false;
		}
		setItem(makeManagedBotInfo(user), nullptr);
		_history->session().data().newItemAdded(
		) | rpl::on_next([=](not_null<HistoryItem*> item) {
			if (item->history() == _history) {
				_destroyRequests.fire({});
			}
		}, lifetime());
		return true;
	}
	const auto version = info->descriptionVersion;
	if (_version == version) {
		return false;
	}
	_version = version;
	if (_history->peer->isBot() && _history->peer->isForum()) {
		_history->session().data().newItemAdded(
		) | rpl::on_next([=](not_null<HistoryItem*> item) {
			if (item->history() == _history) {
				_destroyRequests.fire({});
			}
		}, lifetime());
	}
	setItem(makeAboutBot(info), nullptr);
	return true;
}

void AboutView::make(Data::ChatIntro data, bool preview) {
	const auto text = data
		? tr::lng_action_set_chat_intro(
			tr::now,
			lt_from,
			_history->peer->name())
		: QString();
	const auto item = _history->makeMessage({
		.id = _history->nextNonHistoryEntryId(),
		.flags = (MessageFlag::FakeAboutView
			| MessageFlag::FakeHistoryItem
			| MessageFlag::Local),
		.from = _history->peer->id,
	}, PreparedServiceText{ { text } });

	auto owned = AdminLog::OwnedItem(_delegate, item);
	// LoogriGram: this service link opened the chat-intro settings for a
	// subscriber and the pitch for it otherwise. Both are gone - the section
	// with the rest of Business - so the greeting another person set still
	// renders and there is nothing to click.
	const auto sendIntroSticker = [=](not_null<DocumentData*> sticker) {
		_sendIntroSticker.fire_copy(sticker);
	};
	owned->overrideMedia(std::make_unique<HistoryView::MediaGeneric>(
		owned.get(),
		GenerateChatIntro(
			owned.get(),
			_item.get(),
			data,
			sendIntroSticker),
		HistoryView::MediaGenericDescriptor{
			.maxWidth = st::chatIntroWidth,
			.service = true,
			.hideServiceText = preview || text.isEmpty(),
		}));
	setItem(std::move(owned), data.sticker);
}

rpl::producer<not_null<DocumentData*>> AboutView::sendIntroSticker() const {
	return _sendIntroSticker.events();
}

rpl::producer<> AboutView::destroyRequests() const {
	return _destroyRequests.events();
}

rpl::lifetime &AboutView::lifetime() {
	return _lifetime;
}

void AboutView::toggleStickerRegistered(bool registered) {
	if (const auto item = _item ? _item->data().get() : nullptr) {
		if (_sticker) {
			const auto owner = &item->history()->owner();
			if (registered) {
				owner->registerDocumentItem(_sticker, item);
			} else {
				owner->unregisterDocumentItem(_sticker, item);
			}
		}
	}
	if (!registered) {
		_sticker = nullptr;
	}
}

// LoogriGram: AboutView::loadCommonGroups() fetched the card's common groups
// (messages.getCommonChats) and redrew it through refreshRequests() - every
// user is new here since contacts went (the user, 2026-12-10).

void AboutView::setItem(AdminLog::OwnedItem item, DocumentData *sticker) {
	toggleStickerRegistered(false);
	_item = std::move(item);
	_sticker = sticker;
	toggleStickerRegistered(true);
}

// LoogriGram: AboutView::makeNewPeerInfo() built the new-user card - every
// user is new here since contacts went (the user, 2026-12-10).

AdminLog::OwnedItem AboutView::makeAboutVerifyCodes() {
	return makeAboutSimple(
		tr::lng_verification_codes_about(tr::now, tr::rich));
}

AdminLog::OwnedItem AboutView::makeAboutBot(not_null<BotInfo*> info) {
	return makeAboutSimple(
		TextUtilities::ParseEntities(
			info->description,
			Ui::ItemTextBotNoMonoOptions().flags),
		info->document,
		info->photo);
}

AdminLog::OwnedItem AboutView::makeAboutSimple(
		TextWithEntities textWithEntities,
		DocumentData *document,
		PhotoData *photo) {
	const auto make = [&](auto &&...args) {
		return _history->makeMessage({
			.id = _history->nextNonHistoryEntryId(),
			.flags = (MessageFlag::FakeAboutView
				| MessageFlag::FakeHistoryItem
				| MessageFlag::Local),
			.from = _history->peer->id,
		}, std::forward<decltype(args)>(args)...);
	};
	const auto item = document
		? make(document, textWithEntities)
		: photo
		? make(photo, textWithEntities)
		: make(textWithEntities, MTP_messageMediaEmpty());
	return AdminLog::OwnedItem(_delegate, item);
}

AdminLog::OwnedItem AboutView::makePremiumRequired() {
	const auto item = _history->makeMessage({
		.id = _history->nextNonHistoryEntryId(),
		.flags = (MessageFlag::FakeAboutView
			| MessageFlag::FakeHistoryItem
			| MessageFlag::Local),
		.from = _history->peer->id,
	}, PreparedServiceText{ tr::lng_send_non_premium_text(
		tr::now,
		lt_user,
		tr::bold(_history->peer->shortName()),
		tr::rich),
	});
	auto result = AdminLog::OwnedItem(_delegate, item);
	result->overrideMedia(std::make_unique<ServiceBox>(
		result.get(),
		std::make_unique<EmptyChatLockedBox>(
			result.get(),
			EmptyChatLockedBox::Type::PremiumRequired)));
	return result;
}

// LoogriGram: in place of the "N Stars per message" box with its top-up
// button. Nothing here pays, so the chat is locked.
AdminLog::OwnedItem AboutView::makePaymentRequired() {
	const auto item = _history->makeMessage({
		.id = _history->nextNonHistoryEntryId(),
		.flags = (MessageFlag::FakeAboutView
			| MessageFlag::FakeHistoryItem
			| MessageFlag::Local),
		.from = _history->peer->id,
	}, PreparedServiceText{ LoogriGram::Lang::PaidMessagesLocked(
		tr::bold(_history->peer->shortName())),
	});
	auto result = AdminLog::OwnedItem(_delegate, item);
	result->overrideMedia(std::make_unique<ServiceBox>(
		result.get(),
		std::make_unique<EmptyChatLockedBox>(
			result.get(),
			EmptyChatLockedBox::Type::PaymentRequired)));
	return result;
}

// LoogriGram: this said either "N stars per message" or "this channel is
// free to write to", for a user and for a channel's direct messages. Only
// the free half is still true of anyone we can write to.
AdminLog::OwnedItem AboutView::makeDirectMessagesFree() {
	const auto item = _history->makeMessage({
		.id = _history->nextNonHistoryEntryId(),
		.flags = (MessageFlag::FakeAboutView
			| MessageFlag::FakeHistoryItem
			| MessageFlag::Local),
		.from = _history->peer->id,
	}, PreparedServiceText{
		tr::lng_send_free_channel(
			tr::now,
			lt_channel,
			tr::bold(_history->peer->shortName()),
			tr::rich),
	});
	auto result = AdminLog::OwnedItem(_delegate, item);
	result->overrideMedia(std::make_unique<ServiceBox>(
		result.get(),
		std::make_unique<EmptyChatLockedBox>(
			result.get(),
			EmptyChatLockedBox::Type::FreeDirect)));
	return result;
}

AdminLog::OwnedItem AboutView::makeEmpty() {
	const auto item = _history->makeMessage({
		.id = _history->nextNonHistoryEntryId(),
		.flags = (MessageFlag::FakeAboutView
			| MessageFlag::FakeHistoryItem
			| MessageFlag::Local),
		.from = _history->peer->id,
	}, PreparedServiceText{
		{ tr::lng_chat_intro_default_title(tr::now) }
	});
	return AdminLog::OwnedItem(_delegate, item);
}

AdminLog::OwnedItem AboutView::makeNewBotThread() {
	const auto item = _history->makeMessage({
		.id = _history->nextNonHistoryEntryId(),
		.flags = (MessageFlag::FakeAboutView
			| MessageFlag::FakeHistoryItem
			| MessageFlag::Local),
		.from = _history->peer->id,
	}, PreparedServiceText{
		tr::lng_bot_new_thread_about(tr::now, tr::rich)
	});
	auto result = AdminLog::OwnedItem(_delegate, item);
	result->overrideMedia(std::make_unique<MediaGeneric>(
		result.get(),
		GenerateNewBotThread(result.get(), _item.get()),
		HistoryView::MediaGenericDescriptor{
			.maxWidth = st::newThreadAboutMaxWidth,
			.service = true,
			.hideServiceText = true,
		}));
	return result;
}

AdminLog::OwnedItem AboutView::makeManagedBotInfo(
		not_null<UserData*> user) {
	const auto image = GenerateManagedBotImage(user);
	const auto photoImage = image.isNull()
		? ImageWithLocation()
		: Images::FromImageInMemory(image, "PNG");
	const auto photo = _history->session().data().photo(
		base::RandomValue<PhotoId>(),
		uint64(0),
		QByteArray(),
		base::unixtime::now(),
		0,
		false,
		QByteArray(),
		ImageWithLocation{},
		photoImage,
		photoImage,
		ImageWithLocation{},
		ImageWithLocation{},
		crl::time(0));

	const auto managerId = user->botManagerId();
	const auto managerUser = user->owner().userLoaded(managerId);
	const auto parentName = managerUser
		? managerUser->name()
		: QString();
	auto text = tr::lng_managed_bot_ready(
		tr::now,
		lt_name,
		tr::bold(user->name()),
		lt_parent,
		tr::bold(parentName),
		tr::rich);

	return makeAboutSimple(text, nullptr, photo);
}

} // namespace HistoryView
