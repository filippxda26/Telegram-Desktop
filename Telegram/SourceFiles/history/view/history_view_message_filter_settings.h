/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "history/view/history_view_message_filter.h"

#include <QtCore/QJsonObject>

class HistoryItem;

namespace Main {
class Session;
} // namespace Main

namespace HistoryView {

class MessageFilterSettings final {
public:
	[[nodiscard]] static MessageFilterSettings &For(const Main::Session &session);

	[[nodiscard]] QString rules() const;
	[[nodiscard]] QString exceptions() const;
	[[nodiscard]] bool enabled() const;
	[[nodiscard]] bool selected(uint64 peer) const;
	[[nodiscard]] bool includesHistory(uint64 peer) const;
	[[nodiscard]] bool hides(not_null<const HistoryItem*> item) const;

	[[nodiscard]] bool setRules(QString rules, QString exceptions);
	void setEnabled(bool value);
	void setPeer(uint64 peer, bool selected, bool includeHistory);
	void restore(not_null<const HistoryItem*> item);
	void save() const;

private:
	explicit MessageFilterSettings(uint64 account);

	std::string _key;
	QJsonObject _data;
	std::optional<MessageFilter> _engine;

};

} // namespace HistoryView
