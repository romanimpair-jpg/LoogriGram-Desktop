/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "core/deep_links/deep_links_router.h"

#include "dialogs/dialogs_key.h"
#include "mainwidget.h"
#include "window/window_session_controller.h"

namespace Core::DeepLinks {
namespace {

Result FocusSearch(const Context &ctx) {
	if (!ctx.controller) {
		return Result::NeedsAuth;
	}
	ctx.controller->content()->searchMessages(QString(), Dialogs::Key());
	return Result::Handled;
}

} // namespace

void RegisterChatsHandlers(Router &router) {
	router.add(u"chats"_q, {
		.path = u"search"_q,
		.action = CodeBlock{ FocusSearch },
		.skipActivation = true,
	});

	// LoogriGram: emoji statuses are a Premium feature and are not drawn or
	// set here. This link (and settings/emoji-status, its alias) opened the
	// main menu to point at the status button, which is gone; it says paid
	// features are not supported here (the user, 2026-12-22).
	router.add(u"chats"_q, {
		.path = u"emoji-status"_q,
		.action = CodeBlock{ ShowPaidFeatureUnsupported },
		.requiresAuth = false,
	});
}

} // namespace Core::DeepLinks
