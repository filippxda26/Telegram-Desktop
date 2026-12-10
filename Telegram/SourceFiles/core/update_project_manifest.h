/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include <QtCore/QByteArray>
#include <QtCore/QString>
#include <QtCore/QUrl>
#include <QtCore/QVersionNumber>
#include <optional>

namespace Core::Updates {

struct ProjectReleaseBuild {
	QString version;
	qint64 versionCode = 0;
	QString changelog;
	QUrl download;
	qint64 size = 0;
	QByteArray sha256;
};

[[nodiscard]] std::optional<ProjectReleaseBuild> VerifyProjectRelease(
	const QByteArray &manifest,
	const QByteArray &signature,
	const QByteArray &trustedKeyDer,
	qint64 installedCode,
	const QString &architecture,
	const QString &packageType,
	const QVersionNumber &osVersion);

[[nodiscard]] bool VerifyProjectReleaseFile(
	const ProjectReleaseBuild &build,
	const QString &path);

} // namespace Core::Updates
