/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include <QtCore/QRegularExpression>
#include <QtCore/QString>
#include <optional>
#include <vector>

namespace HistoryView {

class MessageFilter final {
public:
	[[nodiscard]] static std::optional<MessageFilter> Compile(
		const QString &rules,
		const QString &exceptions);
	[[nodiscard]] bool matches(const QString &text) const;

private:
	using Rules = std::vector<QRegularExpression>;
	static std::optional<Rules> CompileRules(const QString &source);

	Rules _rules;
	Rules _exceptions;

};

} // namespace HistoryView
