/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "ui/peer/color_sample.h"

#include "base/algorithm.h"
#include "ui/chat/chat_style.h"
#include "ui/color_contrast.h"
#include "ui/painter.h"
#include "ui/rect.h"
#include "ui/text/text_utilities.h"
#include "ui/widgets/buttons.h"
#include "styles/style_settings.h"

#include <QtMath>

namespace Ui {
namespace {

constexpr auto kSelectAnimationDuration = crl::time(150);
// LoogriGram: no kProfileColorIndexCount, ColorSelector's (leftover sweep,
// 2026-12-24).

} // namespace

ColorSample::ColorSample(
	not_null<QWidget*> parent,
	std::shared_ptr<Ui::ChatStyle> style,
	rpl::producer<uint8> colorIndex,
	rpl::producer<QString> name)
: AbstractButton(parent)
, _style(style) {
	rpl::combine(
		std::move(colorIndex),
		std::move(name)
	) | rpl::on_next([=](uint8 index, const QString &nameValue) {
		_index = index;
		_name.setText(st::semiboldTextStyle, nameValue);
		setNaturalWidth([&] {
			if (_name.isEmpty() || _style->colorPatternIndex(_index)) {
				return st::settingsColorSampleSize;
			}
			const auto padding = st::settingsColorSamplePadding;
			return std::max(
				padding.left() + _name.maxWidth() + padding.right(),
				padding.top() + st::semiboldFont->height + padding.bottom());
		}());
		update();
	}, lifetime());
}

ColorSample::ColorSample(
	not_null<QWidget*> parent,
	std::shared_ptr<Ui::ChatStyle> style,
	uint8 colorIndex,
	bool selected)
: AbstractButton(parent)
, _style(style)
, _index(colorIndex)
, _selected(selected)
, _simple(true) {
	setNaturalWidth(st::settingsColorSampleSize);
}

ColorSample::ColorSample(
	not_null<QWidget*> parent,
	Fn<Data::ColorProfileSet(uint8)> profileProvider,
	uint8 colorIndex,
	bool selected)
: AbstractButton(parent)
, _index(colorIndex)
, _selected(selected)
, _simple(true)
, _profileProvider(std::move(profileProvider)) {
	setNaturalWidth(st::settingsColorSampleSize);
}

void ColorSample::setSelected(bool selected) {
	if (_selected == selected) {
		return;
	}
	_selected = selected;
	_selectAnimation.start(
		[=] { update(); },
		_selected ? 0. : 1.,
		_selected ? 1. : 0.,
		kSelectAnimationDuration);
}

void ColorSample::paintEvent(QPaintEvent *e) {
	auto p = Painter(this);
	auto hq = PainterHighQualityEnabler(p);

	if (_profileProvider) {
		const auto size = float64(width());
		const auto half = size / 2.;
		const auto full = QRectF(-half, -half, size, size);
		p.translate(size / 2., size / 2.);
		p.setPen(Qt::NoPen);

		const auto profile = _profileProvider(_index);
		if (!profile.palette.empty()) {
			if (profile.palette.size() == 2) {
				p.rotate(-45.);
				p.setClipRect(-size, 0, 3 * size, size);
				p.setBrush(profile.palette[1]);
				p.drawEllipse(full);
				p.setClipRect(-size, -size, 3 * size, size);
			}
			p.setBrush(profile.palette[0]);
			p.drawEllipse(full);
		}
		p.setClipping(false);

		const auto selected = _selectAnimation.value(_selected ? 1. : 0.);
		if (selected > 0) {
			const auto line = st::settingsColorRadioStroke * 1.;
			const auto thickness = selected * line;
			const auto skip = 1.5 * line;
			const auto rect = full - Margins(skip);
			if (_selectionCutout) {
				p.save();
				p.setCompositionMode(QPainter::CompositionMode_Clear);
				auto pen = QPen(Qt::transparent, thickness);
				p.setBrush(Qt::NoBrush);
				p.setPen(pen);
				p.drawEllipse(rect);
				p.restore();
			} else {
				auto pen = st::boxBg->p;
				pen.setWidthF(thickness);
				p.setBrush(Qt::NoBrush);
				p.setPen(pen);
				p.drawEllipse(rect);
			}
		}
		return;
	}

	const auto colors = _style->coloredValues(false, _index);
	// LoogriGram: never forced to a circle, never cut out (see the header).
	if (!_simple && !colors.outlines[1].alpha()) {
		const auto radius = height() / 2;
		p.setPen(Qt::NoPen);
		p.setBrush(colors.bg);
		p.drawRoundedRect(rect(), radius, radius);

		const auto padding = st::settingsColorSamplePadding;
		p.setPen(colors.name);
		p.setBrush(Qt::NoBrush);
		p.setFont(st::semiboldFont);
		_name.drawLeftElided(
			p,
			padding.left(),
			padding.top(),
			width() - padding.left() - padding.right(),
			width(),
			1,
			style::al_top);
	} else {
		const auto size = float64(width());
		const auto half = size / 2.;
		const auto full = QRectF(-half, -half, size, size);
		p.translate(size / 2., size / 2.);
		p.setPen(Qt::NoPen);

		if (colors.outlines[1].alpha()) {
			p.rotate(-45.);
			p.setClipRect(-size, 0, 3 * size, size);
			p.setBrush(colors.outlines[1]);
			p.drawEllipse(full);
			p.setClipRect(-size, -size, 3 * size, size);
		}
		p.setBrush(colors.outlines[0]);
		p.drawEllipse(full);
		p.setClipping(false);
		if (colors.outlines[2].alpha()) {
			const auto multiplier = size / st::settingsColorSampleSize;
			const auto center = st::settingsColorSampleCenter * multiplier;
			const auto radius = st::settingsColorSampleCenterRadius
				* multiplier;
			p.setBrush(colors.outlines[2]);
			p.drawRoundedRect(
				QRectF(-center / 2., -center / 2., center, center),
				radius,
				radius);
		}
		const auto selected = _selectAnimation.value(_selected ? 1. : 0.);
		if (selected > 0) {
			const auto line = st::settingsColorRadioStroke * 1.;
			const auto thickness = selected * line;
			const auto skip = 1.5 * line;
			const auto rect = full - Margins(skip);
			if (_selectionCutout) {
				p.save();
				p.setCompositionMode(QPainter::CompositionMode_Clear);
				auto pen = QPen(Qt::transparent, thickness);
				p.setBrush(Qt::NoBrush);
				p.setPen(pen);
				p.drawEllipse(rect);
				p.restore();
			} else {
				auto pen = st::boxBg->p;
				pen.setWidthF(thickness);
				p.setBrush(Qt::NoBrush);
				p.setPen(pen);
				p.drawEllipse(rect);
			}
		}
	}
}

uint8 ColorSample::index() const {
	return _index;
}

// LoogriGram: setCutoutPadding() and setForceCircle() were here (see
// the header).

void ColorSample::setSelectionCutout(bool cutout) {
	if (_selectionCutout == cutout) {
		return;
	}
	_selectionCutout = cutout;
	setAttribute(Qt::WA_TranslucentBackground, cutout);
	update();
}

// LoogriGram: ColorSelector was here (see the header).

} // namespace Ui
