/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "core/loogrigram_lang.h"

#include "lang/lang_instance.h"

#include <algorithm>
#include <array>
#include <string_view>

namespace LoogriGram::Lang {
namespace {

// One entry per string. English is required and is the fallback for every
// language without its own text, which is currently all of them - the point
// of the structure is that adding a locale later costs a column here rather
// than a rebuild of the tree.
struct Entry {
	const char *en = nullptr;
};

constexpr auto kGhostMode = Entry{ .en = "Ghost Mode" };
constexpr auto kCheckUpdates = Entry{ .en = "Check for Updates" };
constexpr auto kCheckingUpdates = Entry{ .en = "Checking for Updates..." };
constexpr auto kDownloadingUpdate = Entry{ .en = "Downloading Update" };
constexpr auto kDownloadingUpdatePercent = Entry{
	.en = "Downloading Update %1%",
};
constexpr auto kRestartToUpdate = Entry{ .en = "Restart to Update" };
constexpr auto kTranscribeTrialsOver = Entry{
	.en = "You have used all your free transcriptions this week. "
		"Wait until %1 to use it again.",
};
constexpr auto kPaidMessagesLocked = Entry{
	.en = "%1 only accepts paid messages, which LoogriGram doesn't send.",
};
constexpr auto kSuggestPostAnytime = Entry{
	.en = "Publish at any time. Click to choose one.",
};
constexpr auto kHidePinnedMessages = Entry{ .en = "Hide pinned messages" };
constexpr auto kAllPinnedMessages = Entry{ .en = "All pinned messages" };
constexpr auto kPinnedMessages = Entry{ .en = "Pinned messages" };
constexpr auto kDeleteAllContacts = Entry{ .en = "Delete All Contacts" };
constexpr auto kDeleteAllContactsText = Entry{
	.en = "This will remove all your contacts from the Telegram servers. "
		"LoogriGram can't add contacts, so nothing will bring them back.",
};
constexpr auto kPrivateChats = Entry{ .en = "Private Chats" };
constexpr auto kNewChats = Entry{ .en = "New chats" };
constexpr auto kAutoArchiveAbout = Entry{
	.en = "Automatically archive and mute new chats, groups and channels.",
};
constexpr auto kPrivacyPhoneNobodyFinds = Entry{
	.en = "Users who add your number to their contacts won't see it on "
		"Telegram.",
};
constexpr auto kMapShowMyLocation = Entry{ .en = "Show my location" };
constexpr auto kMapLocationNotFound = Entry{
	.en = "Couldn't find where you are. Check that location is on in "
		"Windows Settings, under Privacy & security.",
};
constexpr auto kPaidFeatureUnsupported = Entry{
	.en = "LoogriGram doesn't support Telegram's paid features.",
};
constexpr auto kScanQrUnsupported = Entry{
	.en = "LoogriGram can't scan QR codes for bots on desktop. Use LoogriGram "
		"on your phone instead.",
};
constexpr auto kStoriesUnsupported = Entry{
	.en = "LoogriGram doesn't support stories.",
};
constexpr auto kLoginCodeFee = Entry{
	.en = "Telegram only sends a login code to this number for a fee, "
		"which LoogriGram doesn't pay.",
};
constexpr auto kLocationAsk = Entry{
	.en = "%1 wants to know where you are. Share your location this time? "
		"It is read once, now, and nothing remembers your answer.",
};
constexpr auto kPageLocationAsk = Entry{
	.en = "%1 wants to know where you are. Allow it this time? "
		"Nothing remembers your answer.",
};
constexpr auto kPageCameraAsk = Entry{
	.en = "%1 wants to use your camera. Allow it this time? "
		"Nothing remembers your answer.",
};
constexpr auto kPageMicrophoneAsk = Entry{
	.en = "%1 wants to use your microphone. Allow it this time? "
		"Nothing remembers your answer.",
};

[[nodiscard]] QString Pick(const Entry &entry, const QString &languageId) {
	// Nothing is translated yet, so the id is unused. When a locale is added,
	// switch on it here and fall through to entry.en for the rest.
	Expects(entry.en != nullptr);

	return QString::fromUtf8(entry.en);
}

// Re-emits when the language changes, so a row built from this updates in
// place exactly as a tr:: one does. ::Lang is Telegram's, spelled from the
// global namespace because we are inside LoogriGram::Lang.
[[nodiscard]] rpl::producer<QString> Value(const Entry &entry) {
	return rpl::single(
		::Lang::GetInstance().id()
	) | rpl::then(
		::Lang::GetInstance().idChanges()
	) | rpl::map([entry](const QString &id) {
		return Pick(entry, id);
	});
}

} // namespace

rpl::producer<QString> GhostMode() {
	return Value(kGhostMode);
}

rpl::producer<QString> CheckUpdates() {
	return Value(kCheckUpdates);
}

rpl::producer<QString> CheckingUpdates() {
	return Value(kCheckingUpdates);
}

rpl::producer<QString> RestartToUpdate() {
	return Value(kRestartToUpdate);
}

rpl::producer<QString> DownloadingUpdate(rpl::producer<int> percent) {
	return rpl::combine(
		Value(kDownloadingUpdate),
		Value(kDownloadingUpdatePercent),
		std::move(percent)
	) | rpl::map([](
			const QString &plain,
			const QString &counted,
			int percent) {
		return (percent < 0) ? plain : counted.arg(percent);
	});
}

namespace {

// Puts one piece of formatted text where the entry says %1.
[[nodiscard]] TextWithEntities Substitute(
		const Entry &entry,
		TextWithEntities value) {
	const auto text = Pick(entry, ::Lang::GetInstance().id());
	const auto position = text.indexOf(u"%1"_q);
	Assert(position >= 0);

	return TextWithEntities{ text.mid(0, position) }.append(
		std::move(value)
	).append(text.mid(position + 2));
}

} // namespace

TextWithEntities TranscribeTrialsOver(TextWithEntities date) {
	return Substitute(kTranscribeTrialsOver, std::move(date));
}

TextWithEntities PaidMessagesLocked(TextWithEntities user) {
	return Substitute(kPaidMessagesLocked, std::move(user));
}

QString SuggestPostAnytime() {
	return Pick(kSuggestPostAnytime, ::Lang::GetInstance().id());
}

QString HidePinnedMessages() {
	return Pick(kHidePinnedMessages, ::Lang::GetInstance().id());
}

QString AllPinnedMessages() {
	return Pick(kAllPinnedMessages, ::Lang::GetInstance().id());
}

QString PinnedMessages() {
	return Pick(kPinnedMessages, ::Lang::GetInstance().id());
}

rpl::producer<QString> DeleteAllContacts() {
	return Value(kDeleteAllContacts);
}

QString DeleteAllContactsText() {
	return Pick(kDeleteAllContactsText, ::Lang::GetInstance().id());
}

rpl::producer<QString> PrivacyPhoneNobodyFinds() {
	return Value(kPrivacyPhoneNobodyFinds);
}

QString PrivateChats() {
	return Pick(kPrivateChats, ::Lang::GetInstance().id());
}

rpl::producer<QString> NewChats() {
	return Value(kNewChats);
}

QString MapShowMyLocation() {
	return Pick(kMapShowMyLocation, ::Lang::GetInstance().id());
}

QString MapLocationNotFound() {
	return Pick(kMapLocationNotFound, ::Lang::GetInstance().id());
}

QString PaidFeatureUnsupported() {
	return Pick(kPaidFeatureUnsupported, ::Lang::GetInstance().id());
}

QString StoriesUnsupported() {
	return Pick(kStoriesUnsupported, ::Lang::GetInstance().id());
}

QString ScanQrUnsupported() {
	return Pick(kScanQrUnsupported, ::Lang::GetInstance().id());
}

QString LoginCodeFee() {
	return Pick(kLoginCodeFee, ::Lang::GetInstance().id());
}

TextWithEntities LocationAsk(TextWithEntities who) {
	return Substitute(kLocationAsk, std::move(who));
}

TextWithEntities PageLocationAsk(TextWithEntities page) {
	return Substitute(kPageLocationAsk, std::move(page));
}

TextWithEntities PageCameraAsk(TextWithEntities page) {
	return Substitute(kPageCameraAsk, std::move(page));
}

TextWithEntities PageMicrophoneAsk(TextWithEntities page) {
	return Substitute(kPageMicrophoneAsk, std::move(page));
}

rpl::producer<QString> AutoArchiveAbout() {
	return Value(kAutoArchiveAbout);
}

bool KeepCompiledString(const QByteArray &key) {
	// Sorted, so this is a binary search - applyValue runs once per key in the
	// cached pack, about eleven thousand times at startup.
	using namespace std::string_view_literals;
	static constexpr auto kBranded = std::array{
		"lng_bad_photo"sv,
		"lng_bad_video"sv,
		"lng_download_path_default_radio"sv,
		"lng_error_start_minimized_passcoded"sv,
		"lng_export_progress"sv,
		"lng_group_call_mac_access"sv,
		"lng_group_call_mac_screencast_access"sv,
		"lng_language_not_ready_about"sv,
		"lng_local_storage_device_telegram"sv,
		"lng_local_storage_device_usage"sv,
		"lng_message_unsupported"sv,
		"lng_new_version_wrap"sv,
		"lng_no_mic_permission"sv,
		"lng_open_from_tray"sv,
		"lng_open_link_unsupported"sv,
		"lng_outdated_now"sv,
		"lng_outdated_soon"sv,
		"lng_passcode_about"sv,
		"lng_passcode_about2"sv,
		"lng_passcode_about3"sv,
		"lng_passcode_unlock_about"sv,
		"lng_passcode_winhello_unlock"sv,
		"lng_passport_app_out_of_date"sv,
		"lng_proxy_sponsor_about"sv,
		"lng_proxy_unsupported"sv,
		"lng_proxy_web_fallback"sv,
		"lng_quit_from_tray"sv,
		"lng_screen_reader_bar_text"sv,
		"lng_screen_reader_confirm_text"sv,
		"lng_settings_add_sendto"sv,
		"lng_settings_auto_start"sv,
		"lng_settings_auto_start_disabled_uwp"sv,
		"lng_settings_passkeys_unsigned_error"sv,
		"lng_settings_use_applewatch_about"sv,
		"lng_settings_use_systempwd_about"sv,
		"lng_settings_use_touchid_about"sv,
		"lng_settings_use_winhello_about"sv,
		"lng_sure_save_language"sv,
		"lng_terms_delete_warning"sv,
		"lng_theme_editor_need_unlock"sv,
		"lng_theme_no_desktop"sv,
		"lng_tray_icon_text"sv,
		"lng_unsupported_block_text"sv,
		"lng_unsupported_message_text"sv,
		"lng_update_telegram"sv,
	};
	const auto view = std::string_view(key.constData(), key.size());
	return std::binary_search(kBranded.begin(), kBranded.end(), view);
}

} // namespace LoogriGram::Lang
