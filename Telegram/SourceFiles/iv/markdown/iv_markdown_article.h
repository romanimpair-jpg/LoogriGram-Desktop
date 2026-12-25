/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "iv/markdown/iv_markdown_button_row.h"
#include "iv/markdown/iv_markdown_common.h"
#include "iv/markdown/iv_markdown_media_block.h"
#include "iv/markdown/iv_markdown_prepare.h"
#include "iv/iv_rich_page.h"

#include "base/flat_map.h"
#include "spellcheck/spellcheck_highlight_syntax.h"
#include "ui/chat/chat_style.h"
#include "ui/chat/unsupported_notice.h"
#include "ui/effects/radial_animation.h"
#include "ui/effects/ripple_animation.h"
#include "ui/style/style_core_types.h"
#include "ui/text/text.h"
#include "ui/click_handler.h"
#include "ui/painter.h"

#include <QtGui/QColor>

#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace style {
struct Markdown;
struct TextStyle;
} // namespace style

namespace Ui {
class PathShiftGradient;
} // namespace Ui

namespace Iv::Markdown {

struct PlaceholderBlockRuntime {
	explicit PlaceholderBlockRuntime(Fn<void()> repaint);

	ClickHandlerPtr clickHandler;
	bool loading = false;
	Ui::InfiniteRadialAnimation loadingAnimation;
	std::unique_ptr<Ui::RippleAnimation> ripple;
	QSize rippleSize;
	std::unique_ptr<Ui::UnsupportedNoticeCard> unsupportedCard;
};

struct MarkdownArticleSelectionPosition {
	int segment = -1;
	int offset = 0;

	[[nodiscard]] bool valid() const {
		return (segment >= 0);
	}
};

inline bool operator==(
		MarkdownArticleSelectionPosition a,
		MarkdownArticleSelectionPosition b) {
	return (a.segment == b.segment) && (a.offset == b.offset);
}

inline bool operator!=(
		MarkdownArticleSelectionPosition a,
		MarkdownArticleSelectionPosition b) {
	return !(a == b);
}

struct MarkdownArticleSelection {
	MarkdownArticleSelectionPosition from;
	MarkdownArticleSelectionPosition to;

	[[nodiscard]] bool empty() const;
};

inline bool MarkdownArticleSelection::empty() const {
	return !from.valid()
		|| !to.valid()
		|| (from == to);
}

inline bool operator==(
		MarkdownArticleSelection a,
		MarkdownArticleSelection b) {
	return (a.from == b.from) && (a.to == b.to);
}

inline bool operator!=(
		MarkdownArticleSelection a,
		MarkdownArticleSelection b) {
	return !(a == b);
}

struct MarkdownArticleSelectionEndpoint {
	int segment = -1;
	bool direct = false;

	[[nodiscard]] bool valid() const {
		return (segment >= 0);
	}
};

struct MarkdownArticleSelectionEndpoints {
	MarkdownArticleSelectionEndpoint from;
	MarkdownArticleSelectionEndpoint to;
};

struct SelectableSegment;

struct PaintSelectionState {
	const std::vector<SelectableSegment> *segments = nullptr;
	MarkdownArticleSelection selection;
	const MarkdownArticleSelectionEndpoints *endpoints = nullptr;
	// LoogriGram: no structuralSelection (see TableSegmentSelected()).

	[[nodiscard]] bool empty() const {
		return !segments || selection.empty();
	}
};

struct MarkdownArticleSearchMatch {
	int segment = -1;
	int from = 0;
	int to = 0;
};

struct MarkdownArticleSearchSource {
	QString text;
	QString hiddenText;
	QString detailsAnchorId;
};

struct PaintSearchState {
	const std::vector<MarkdownArticleSearchMatch> *matches = nullptr;
	int current = -1;

	[[nodiscard]] bool empty() const {
		return !matches || matches->empty();
	}
};

struct MarkdownArticleThinkingPaintCache {
	QImage mask;
	QImage gradient;
};

struct MarkdownArticlePaintCaches {
	Ui::Text::QuotePaintCache *pre = nullptr;
	Ui::Text::QuotePaintCache *blockquote = nullptr;
	MarkdownArticleThinkingPaintCache *thinking = nullptr;
	Ui::PathShiftGradient *pathShiftGradient = nullptr;
	std::span<Ui::Text::SpecialColor> colors;
	const style::Markdown *st = nullptr;
	Fn<void()> repaint;
	Fn<void(QRect)> repaintRect;
	std::optional<QColor> supplementaryColorOverride;
};

using MarkdownArticleRevealLine = Ui::Text::LineLayoutInfo;

struct MarkdownArticleRevealPostprocess {
	Fn<Fn<void(QImage&)>(int lineIndex, int availableWidth)> method;
	not_null<QImage*> cache;
};

// Caches per-block / per-leaf reveal line counts while the reveal
// animation is active, so that painting doesn't re-run line breaking
// for all the blocks above the clip on every frame. Owned by the
// article, valid for a single layout generation, freed on the first
// paint after the reveal finishes.
struct MarkdownArticleRevealLineCountsCache {
	int layoutGeneration = -1;
	base::flat_map<const void*, int> counts;
};

struct MarkdownArticleRevealPaintState {
	int activeLine = -1;
	int nextLine = 0;
	const MarkdownArticleRevealPostprocess *postprocess = nullptr;
	MarkdownArticleRevealLineCountsCache *lineCounts = nullptr;
};

struct MarkdownArticlePaintContext final : Ui::ChatPaintContext {
	explicit MarkdownArticlePaintContext(const Ui::ChatPaintContext &context)
	: Ui::ChatPaintContext(context) {
	}

	MarkdownArticlePaintCaches caches;
	PaintSelectionState selectionState;
	PaintSearchState searchState;
	MarkdownArticleRevealPaintState *reveal = nullptr;
	// LoogriGram: no hiddenTextSegmentIndex or hiddenSegmentIndex; only the
	// article editor hid the segment it edited (leftover sweep, 2026-12-24).
	bool debugBlockGeometry = false;
	bool bubbleGradient = false;
	RichButtonLoading buttonLoading;
	RichButtonLoadingCoverage buttonLoadingCoverage;
	double mediaPixelScale = 1.;

	[[nodiscard]] MarkdownArticlePaintContext translated(int x, int y) const {
		auto result = *this;
		result.translate(x, y);
		return result;
	}
	[[nodiscard]] MarkdownArticlePaintContext translated(QPoint point) const {
		return translated(point.x(), point.y());
	}
	[[nodiscard]] const style::Markdown &paintMarkdownStyle(
			const style::Markdown &fallback) const {
		return caches.st ? *caches.st : fallback;
	}
};

struct MarkdownArticleButtonRowHit {
	PreparedMediaBlockId id;
	QPoint localPoint;
	int index = -1;
};

struct MarkdownArticleHitTestResult {
	int segmentIndex = -1;
	Ui::Text::StateResult state;
	std::optional<PreparedLink> preparedLink;
	MediaActivation mediaActivation;
	QPoint placeholderLocalPoint;
	MarkdownArticleButtonRowHit buttonRow;
	std::optional<QPoint> inlineButton;
	QString customTooltip;
	int forcedOffset = -1;
	bool direct = false;
	bool codeHeaderCopy = false;

	[[nodiscard]] bool valid() const {
		return (segmentIndex >= 0);
	}
};

struct MarkdownArticleHorizontalScrollHit {
	bool scrollable = false;
	bool overViewport = false;
	bool overScrollbar = false;
	bool overScrollbarThumb = false;
};

// LoogriGram: no edit-control, button-row-button or drop-location hits;
// only the article editor asked for them (leftover sweep, 2026-12-24).

struct MarkdownArticleTextLeafStyle {
	const style::TextStyle *textStyle = nullptr;
	style::color textColor;
	QColor markBg;
	int lineHeight = 0;
	style::align align = style::al_left;
	bool italic = false;

	[[nodiscard]] bool valid() const {
		return textStyle && textColor;
	}
};

struct MarkdownArticleAnchorExpansion {
	bool found = false;
	bool changed = false;
};

struct MarkdownArticleScrollAnchor {
	int segmentIndex = -1;
	double fraction = 0.;
};

class MarkdownArticle {
public:
	MarkdownArticle(
		const style::Markdown &st,
		std::shared_ptr<MathRenderer> renderer = nullptr);
	~MarkdownArticle();

	MarkdownArticle(MarkdownArticle &&) noexcept;
	MarkdownArticle &operator=(MarkdownArticle &&) noexcept;

	void setRenderer(std::shared_ptr<MathRenderer> renderer);
	void setMediaBlockHost(MediaBlockHost *host);
	void setMediaPixelScale(double scale);
	void setTextRepaintCallbacks(
		Fn<void()> repaint,
		Fn<void(QRect)> repaintRect,
		Fn<bool(const ClickContext&)> spoilerLinkFilter = nullptr);
	void setContent(MarkdownArticleContent content);
	void setSearchMatches(
		std::vector<MarkdownArticleSearchMatch> matches,
		int current);
	[[nodiscard]] auto searchSources() const
	-> std::vector<MarkdownArticleSearchSource>;
	// LoogriGram: no editing API (leaf patching, edit and control hit tests,
	// drop targets, editable overrides and lookups, task marker ripples);
	// the article editor was its only user (leftover sweep, 2026-12-24).
	void setEditableHeightOverride(int editableIndex, int height);
	void setTextLeafHeightOverride(int textLeafIndex, int height);
	void invalidateLayout();
	[[nodiscard]] int maxWidth() const;
	[[nodiscard]] int lastLayoutWidth() const;
	[[nodiscard]] int contentDemandedWidth() const;
	[[nodiscard]] bool hasMissingMediaBlocks() const;
	int resizeGetHeight(int width);
	[[nodiscard]] auto countRevealLinesGeometry(int width)
	-> std::vector<MarkdownArticleRevealLine>;
	void setVisibleTopBottom(int visibleTop, int visibleBottom);
	void paint(Painter &p, const MarkdownArticlePaintContext &context) const;
	[[nodiscard]] MarkdownArticleHitTestResult hitTest(
		QPoint point,
		Ui::Text::StateRequest::Flags flags) const;
	void clickHandlerActiveChanged(
		const ClickHandlerPtr &handler,
		bool active);
	void clickHandlerPressedChanged(
		const ClickHandlerPtr &handler,
		bool pressed);
	void updatePressed(QPoint point);
	[[nodiscard]] MarkdownArticleHorizontalScrollHit horizontalScrollHit(
		QPoint point) const;
	[[nodiscard]] bool canConsumeHorizontalScroll(
		QPoint point,
		int delta) const;
	bool consumeHorizontalScroll(
		QPoint point,
		int delta,
		Qt::ScrollPhase phase);
	[[nodiscard]] bool beginHorizontalScroll(QPoint point, bool fromTouch);
	bool updateHorizontalScroll(QPoint point);
	void endHorizontalScroll();
	[[nodiscard]] int anchorTop(const QString &anchorId) const;
	[[nodiscard]] auto scrollAnchorForTop(int top) const
	-> std::optional<MarkdownArticleScrollAnchor>;
	[[nodiscard]] int scrollTopForAnchor(
		const MarkdownArticleScrollAnchor &anchor) const;
	[[nodiscard]] MarkdownArticleAnchorExpansion expandDetailsToAnchor(
		const QString &anchorId);
	[[nodiscard]] MarkdownArticleAnchorExpansion expandDetailsBlock(
		const QString &anchorId);
	[[nodiscard]] bool toggleDetails(const QString &anchorId);
	[[nodiscard]] bool toggleBlockquote(const QString &toggleId);
	[[nodiscard]] bool segmentIsText(int index) const;
	[[nodiscard]] int segmentLength(int index) const;
	[[nodiscard]] int firstTextSegmentIndex() const;
	[[nodiscard]] int textLeafIndexForSegment(int segmentIndex) const;
	[[nodiscard]] int segmentIndexForTextLeafIndex(int textLeafIndex) const;
	[[nodiscard]] QRect segmentRect(int segmentIndex) const;
	[[nodiscard]] std::vector<QRect> unsupportedNoticeRects() const;
	[[nodiscard]] bool hasUnsupportedNotices() const;
	[[nodiscard]] MarkdownArticleTextLeafStyle textLeafStyleForSegment(
		int segmentIndex) const;
	[[nodiscard]] int selectionOffsetFromHit(
		const MarkdownArticleHitTestResult &result,
		TextSelectType selectionType) const;
	[[nodiscard]] TextSelection adjustSelection(
		int segmentIndex,
		TextSelection selection,
		TextSelectType selectionType) const;
	[[nodiscard]] bool selectionContains(
		MarkdownArticleSelection selection,
		const MarkdownArticleSelectionEndpoints *endpoints,
		const MarkdownArticleHitTestResult &result) const;
	[[nodiscard]] TextForMimeData textForContext(
		const MarkdownArticleHitTestResult &result) const;
	[[nodiscard]] TextForMimeData textForSelection(
		MarkdownArticleSelection selection,
		const MarkdownArticleSelectionEndpoints *endpoints) const;
	[[nodiscard]] std::vector<RichPage::Block> richPageSliceForSelection(
		MarkdownArticleSelection selection) const;
	[[nodiscard]] bool richPageRtl() const;
	[[nodiscard]] bool highlightProcessDone(
		Spellchecker::HighlightProcessId processId);
	[[nodiscard]] TimeId nextFormattedDateUpdate() const;
	void refreshFormattedDates(TimeId now);
	void invalidatePaletteCache();
	void invalidateRasterCache();
	[[nodiscard]] bool hasHeavyPart() const;
	void unloadHeavyPart();
	void hideSpoilers();
	[[nodiscard]] MediaBlockHost *mediaBlockHost() const;
	void setPlaceholderLoading(PreparedPlaceholderBlockId id);
	void clearPlaceholderLoading(PreparedPlaceholderBlockId id);
	void clearAllPlaceholderLoading();
	void addPlaceholderRipple(PreparedPlaceholderBlockId id, QPoint point);
	void stopPlaceholderRipple(PreparedPlaceholderBlockId id);
	void addButtonRowRipple(
		PreparedMediaBlockId id,
		int index,
		QPoint point);
	void stopButtonRowRipple(PreparedMediaBlockId id);
	void addInlineButtonRipple(QPoint point);
	void stopInlineButtonRipple();

    void clearBeforeDestroy();

private:
	class Impl;

	std::unique_ptr<Impl> _impl;

};

} // namespace Iv::Markdown
