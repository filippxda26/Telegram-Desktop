/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "core/update_project_manifest.h"

#include <QtCore/QCryptographicHash>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QRegularExpression>

#include <openssl/evp.h>
#include <openssl/x509.h>
#include <memory>

namespace Core::Updates {
namespace {

bool ValidSignature(
		const QByteArray &manifest,
		const QByteArray &signature,
		const QByteArray &keyDer) {
	if (manifest.isEmpty() || manifest.size() > 64 * 1024
		|| signature.isEmpty() || signature.size() > 8192
		|| keyDer.isEmpty() || keyDer.size() > 8192) {
		return false;
	}
	const auto data = reinterpret_cast<const unsigned char*>(keyDer.constData());
	auto cursor = data;
	const auto key = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>(
		d2i_PUBKEY(nullptr, &cursor, keyDer.size()),
		EVP_PKEY_free);
	const auto digest = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>(
		EVP_MD_CTX_new(),
		EVP_MD_CTX_free);
	return key && digest && cursor == data + keyDer.size()
		&& EVP_PKEY_base_id(key.get()) == EVP_PKEY_RSA
		&& EVP_PKEY_bits(key.get()) >= 3072
		&& EVP_DigestVerifyInit(digest.get(), nullptr, EVP_sha256(), nullptr, key.get()) == 1
		&& EVP_DigestVerify(
			digest.get(),
			reinterpret_cast<const unsigned char*>(signature.constData()),
			signature.size(),
			reinterpret_cast<const unsigned char*>(manifest.constData()),
			manifest.size()) == 1;
}

} // namespace

std::optional<ProjectReleaseBuild> VerifyProjectRelease(
		const QByteArray &manifest,
		const QByteArray &signature,
		const QByteArray &trustedKeyDer,
		qint64 installedCode,
		const QString &architecture,
		const QString &packageType,
		const QVersionNumber &osVersion) {
	if (!ValidSignature(manifest, signature, trustedKeyDer)) {
		return std::nullopt;
	}
	const auto document = QJsonDocument::fromJson(manifest);
	const auto root = document.object();
	const auto version = root.value(QStringLiteral("version")).toString();
	const auto upstream = root.value(QStringLiteral("upstreamVersion")).toString();
	const auto code = root.value(QStringLiteral("versionCode")).toInteger();
	const auto revision = root.value(QStringLiteral("modRevision")).toInteger();
	const auto changelog = root.value(QStringLiteral("changelog")).toString();
	const auto builds = root.value(QStringLiteral("builds")).toArray();
	const auto versionPattern = QRegularExpression(QStringLiteral(R"(\A[0-9]+\.[0-9]+\.[0-9]+\z)"));
	if (!versionPattern.match(upstream).hasMatch()
		|| version != QStringLiteral("v%1-mod.%2").arg(upstream).arg(revision)
		|| revision <= 0 || code <= installedCode || code <= 0 || code > 2100000000
		|| changelog.isEmpty() || changelog.size() > 16000
		|| builds.isEmpty() || builds.size() > 20) {
		return std::nullopt;
	}
	auto selected = std::optional<ProjectReleaseBuild>();
	for (const auto &item : builds) {
		const auto object = item.toObject();
		if (object.value(QStringLiteral("platform")).toString() != QStringLiteral("windows")
			|| object.value(QStringLiteral("architecture")).toString() != architecture
			|| object.value(QStringLiteral("packageType")).toString() != packageType) {
			continue;
		}
		const auto extension = (packageType == QStringLiteral("installer"))
			? QStringLiteral(".exe")
			: (packageType == QStringLiteral("portable"))
			? QStringLiteral(".zip")
			: QString();
		const auto minimum = object.value(QStringLiteral("minSupportedOs")).toString();
		const auto address = object.value(QStringLiteral("downloadUrl")).toString();
		const auto hash = object.value(QStringLiteral("sha256")).toString();
		const auto size = object.value(QStringLiteral("fileSize")).toInteger();
		const auto prefix = QStringLiteral(
			"https://github.com/filippxda26/Telegram-Desktop/releases/download/")
			+ version + u'/';
		const auto leaf = address.mid(prefix.size());
		const auto filePattern = QRegularExpression(QStringLiteral(R"(\A[A-Za-z0-9][A-Za-z0-9._-]{0,127}\z)"));
		const auto hashPattern = QRegularExpression(QStringLiteral(R"(\A[a-f0-9]{64}\z)"));
		if (selected || extension.isEmpty()
			|| !versionPattern.match(minimum).hasMatch()
			|| QVersionNumber::fromString(minimum) > osVersion
			|| !address.startsWith(prefix) || !filePattern.match(leaf).hasMatch()
			|| !leaf.endsWith(extension) || !hashPattern.match(hash).hasMatch()
			|| size <= 0 || size > 1024LL * 1024 * 1024) {
			return std::nullopt;
		}
		selected = ProjectReleaseBuild{
			.version = version,
			.versionCode = code,
			.changelog = changelog,
			.download = QUrl(address),
			.size = size,
			.sha256 = QByteArray::fromHex(hash.toLatin1()),
		};
	}
	return selected;
}

bool VerifyProjectReleaseFile(const ProjectReleaseBuild &build, const QString &path) {
	auto file = QFile(path);
	if (!file.open(QIODevice::ReadOnly) || file.size() != build.size) {
		return false;
	}
	auto hash = QCryptographicHash(QCryptographicHash::Sha256);
	return hash.addData(&file) && file.size() == build.size && hash.result() == build.sha256;
}

} // namespace Core::Updates
