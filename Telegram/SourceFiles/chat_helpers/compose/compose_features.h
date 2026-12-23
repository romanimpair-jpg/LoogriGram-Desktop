/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

namespace ChatHelpers {

struct ComposeFeatures {
	// LoogriGram: no likes. It made the story viewer's like button beside
	// the field, and nothing has set it since the viewer went.
	bool sendAs : 1 = true;
	bool ttlInfo : 1 = true;
	bool attachments : 1 = true;
	bool botCommandSend : 1 = true;
	bool silentBroadcastToggle : 1 = true;
	bool attachBotsMenu : 1 = true;
	bool inlineBots : 1 = true;
	bool megagroupSet : 1 = true;
	bool stickersSettings : 1 = true;
	bool openStickerSets : 1 = true;
	bool autocompleteHashtags : 1 = true;
	bool autocompleteMentions : 1 = true;
	bool autocompleteCommands : 1 = true;
	bool commonTabbedPanel : 1 = true;
	bool recordMediaMessage : 1 = true;

	// LoogriGram: no emojiOnlyPanel or videoStream. Only the story viewer's
	// live video stream comment field asked for an emoji-only panel, and
	// nothing ever read videoStream; the stream went with the viewer.
};

} // namespace ChatHelpers
