/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

namespace Media::Video {

struct FileInfo {
	QSize dimensions;
	crl::time duration = 0;

	[[nodiscard]] bool valid() const {
		return !dimensions.isEmpty() && (duration > 0);
	}
};

[[nodiscard]] FileInfo ReadFileInfo(
	const QString &path,
	const QByteArray &content = QByteArray());

struct ExtractRequest {
	std::vector<crl::time> positions;
	QSize box;
	bool cover = false;

	// LoogriGram: frames from |keptTill| on are cut and never taken, a
	// position past it gives the last kept frame; |taken| gets where the
	// frame is (upstream f0c4b7d868, without its |till|), ported
	// 2026-12-22.
	crl::time keptTill = 0;
	crl::time *taken = nullptr;
};

using ExtractCallback = Fn<bool(int index, QImage &&frame)>;

void ExtractFrames(
	const QString &path,
	const QByteArray &content,
	const ExtractRequest &request,
	ExtractCallback callback);

[[nodiscard]] QImage ExtractFrame(
	const QString &path,
	const QByteArray &content,
	crl::time position,
	QSize box = QSize(),
	crl::time keptTill = 0,
	crl::time *taken = nullptr);

} // namespace Media::Video
