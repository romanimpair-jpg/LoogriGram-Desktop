/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "iv/markdown/iv_markdown_prepare_native_richtext.h"

namespace Iv::Markdown {

// LoogriGram: no NativeIvPreparedLeafFormulaRange, the article editor's
// (leftover sweep, 2026-12-24).

[[nodiscard]] bool PrepareNativeIvBlocks(
	const Iv::RichPage &page,
	std::vector<PreparedBlock> *result,
	NativeIvPrepareState *state);
// LoogriGram: no UpdatePreparedNativeIvLeaf(), the article editor's (leftover
// sweep, 2026-12-24).

} // namespace Iv::Markdown
