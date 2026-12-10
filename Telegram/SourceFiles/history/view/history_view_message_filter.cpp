/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "history/view/history_view_message_filter.h"

#include <QtCore/QStringList>
#include <algorithm>
#include <utility>

namespace HistoryView {
namespace {

constexpr auto kMaxRules = std::size_t(100);
constexpr auto kMaxRuleLength = 256;
constexpr auto kMaxTextLength = 32768;

} // namespace

std::optional<MessageFilter> MessageFilter::Compile(
		const QString &rules,
		const QString &exceptions) {
	auto compiled = CompileRules(rules);
	auto excluded = CompileRules(exceptions);
	if (!compiled || !excluded) {
		return std::nullopt;
	}
	auto result = MessageFilter();
	result._rules = std::move(*compiled);
	result._exceptions = std::move(*excluded);
	return result;
}

auto MessageFilter::CompileRules(const QString &source) -> std::optional<Rules> {
	auto result = Rules();
	for (const auto &line : source.split(u'\n')) {
		const auto rule = line.trimmed().normalized(QString::NormalizationForm_C);
		if (rule.isEmpty()) {
			continue;
		}
		if (result.size() == kMaxRules || rule.size() > kMaxRuleLength
			|| rule == QStringLiteral("~")) {
			return std::nullopt;
		}
		const auto expression = rule.startsWith(u'~')
			? rule.mid(1)
			: QStringLiteral("(?<![\\p{L}\\p{M}\\p{N}\\p{Pc}])")
				+ QRegularExpression::escape(rule)
				+ QStringLiteral("(?![\\p{L}\\p{M}\\p{N}\\p{Pc}])");
		auto compiled = QRegularExpression(
			QStringLiteral("(*LIMIT_MATCH=10000)(*LIMIT_DEPTH=1000)") + expression,
			QRegularExpression::CaseInsensitiveOption
				| QRegularExpression::UseUnicodePropertiesOption);
		if (!compiled.isValid()) {
			return std::nullopt;
		}
		result.push_back(std::move(compiled));
	}
	return result;
}

bool MessageFilter::matches(const QString &text) const {
	if (_rules.empty() || text.isEmpty() || text.size() > kMaxTextLength) {
		return false;
	}
	const auto normalized = text.normalized(QString::NormalizationForm_C);
	const auto matchesText = [&](const QRegularExpression &rule) {
		return rule.match(normalized).hasMatch();
	};
	return !std::any_of(_exceptions.begin(), _exceptions.end(), matchesText)
		&& std::any_of(_rules.begin(), _rules.end(), matchesText);
}

} // namespace HistoryView
