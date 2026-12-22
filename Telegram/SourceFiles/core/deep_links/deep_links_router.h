/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "core/deep_links/deep_links_types.h"

namespace Core::DeepLinks {

class Router final {
public:
	static Router &Instance();

	[[nodiscard]] bool tryHandle(
		Window::SessionController *controller,
		const QString &command);

	void add(const QString &section, Entry entry);

	[[nodiscard]] std::optional<QString> findPath(
		const QString &section,
		Fn<bool(const Action &action)> matches) const;

private:
	struct DispatchResult {
		Result result = Result::NotFound;
		bool skipActivation = false;
	};

	Router();

	[[nodiscard]] DispatchResult dispatch(const Context &ctx);
	[[nodiscard]] DispatchResult handleSection(
		const QString &section,
		const Context &ctx);
	[[nodiscard]] Result executeAction(
		const Action &action,
		const Context &ctx);

	void showUnsupportedMessage(
		Window::SessionController *controller,
		const QString &url);

	std::map<QString, std::vector<Entry>> _handlers;

};

// LoogriGram: what a link into one of Telegram's paid features answers:
// "LoogriGram doesn't support Telegram's paid features." in a toast (the
// user, 2026-12-22).
[[nodiscard]] Result ShowPaidFeatureUnsupported(const Context &ctx);

} // namespace Core::DeepLinks
