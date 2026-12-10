/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "history/view/history_view_message_filter_settings.h"

#include "base/unixtime.h"
#include "core/application.h"
#include "core/core_settings.h"
#include "data/data_peer.h"
#include "history/history.h"
#include "history/history_item.h"
#include "main/main_session.h"

#include <QtCore/QJsonDocument>
#include <algorithm>
#include <map>
#include <utility>

namespace HistoryView {
namespace {

QString ItemKey(not_null<const HistoryItem*> item) {
	return QString::number(item->history()->peer->id.value)
		+ u':'
		+ QString::number(item->id.bare);
}

} // namespace

MessageFilterSettings &MessageFilterSettings::For(const Main::Session &session) {
	static auto accounts = std::map<uint64, MessageFilterSettings>();
	const auto id = session.uniqueId();
	if (const auto i = accounts.find(id); i != accounts.end()) {
		return i->second;
	}
	return accounts.emplace(id, MessageFilterSettings(id)).first->second;
}

MessageFilterSettings::MessageFilterSettings(uint64 account)
: _key("message_filter_" + std::to_string(account))
, _data(QJsonDocument::fromJson(
	Core::App().settings().readPref<QByteArray>(_key)).object())
, _engine(MessageFilter::Compile(rules(), exceptions())) {
}

QString MessageFilterSettings::rules() const {
	return _data.value(u"rules"_q).toString();
}

QString MessageFilterSettings::exceptions() const {
	return _data.value(u"exceptions"_q).toString();
}

bool MessageFilterSettings::enabled() const {
	return _data.value(u"enabled"_q).toBool();
}

bool MessageFilterSettings::selected(uint64 peer) const {
	return _data.value(u"peers"_q).toObject().contains(QString::number(peer));
}

bool MessageFilterSettings::includesHistory(uint64 peer) const {
	return _data.value(u"peers"_q).toObject().value(QString::number(peer)).toInt(-1) == 0;
}

bool MessageFilterSettings::hides(not_null<const HistoryItem*> item) const {
	if (!enabled() || !_engine || !item->isRegular() || item->isSponsored()
		|| item->isService() || item->date() <= 0) {
		return false;
	}
	const auto peer = QString::number(item->history()->peer->id.value);
	const auto since = _data.value(u"peers"_q).toObject().value(peer).toInt(-1);
	return since >= 0
		&& (since == 0 || item->date() > std::max(since, _data.value(u"since"_q).toInt()))
		&& !_data.value(u"restored"_q).toObject().contains(ItemKey(item))
		&& _engine->matches(item->originalText().text);
}

bool MessageFilterSettings::setRules(QString rules, QString exceptions) {
	auto compiled = MessageFilter::Compile(rules, exceptions);
	if (!compiled) {
		return false;
	}
	_data.insert(u"rules"_q, std::move(rules));
	_data.insert(u"exceptions"_q, std::move(exceptions));
	_engine = std::move(compiled);
	return true;
}

void MessageFilterSettings::setEnabled(bool value) {
	if (enabled() != value) {
		_data.insert(u"enabled"_q, value);
		_data.insert(u"since"_q, int(base::unixtime::now()));
	}
}

void MessageFilterSettings::setPeer(uint64 peer, bool selected, bool includeHistory) {
	const auto key = QString::number(peer);
	auto peers = _data.value(u"peers"_q).toObject();
	if (!selected) {
		peers.remove(key);
	} else if (!peers.contains(key) || includesHistory(peer) != includeHistory) {
		peers.insert(key, includeHistory ? 0 : int(base::unixtime::now()));
	}
	_data.insert(u"peers"_q, std::move(peers));
}

void MessageFilterSettings::restore(not_null<const HistoryItem*> item) {
	auto restored = _data.value(u"restored"_q).toObject();
	restored.insert(ItemKey(item), true);
	_data.insert(u"restored"_q, std::move(restored));
	save();
}

void MessageFilterSettings::save() const {
	Core::App().settings().writePref<QByteArray>(
		_key,
		QJsonDocument(_data).toJson(QJsonDocument::Compact));
	Core::App().saveSettingsDelayed();
}

} // namespace HistoryView
