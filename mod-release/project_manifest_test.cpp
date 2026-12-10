#include "core/update_project_manifest.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <cstdlib>

int main(int argc, char **argv) {
	using namespace Core::Updates;
	if (argc != 2) {
		return EXIT_FAILURE;
	}
	const auto base = QDir(QString::fromLocal8Bit(argv[1]));
	const auto read = [&](const char *name) {
		auto file = QFile(base.filePath(QString::fromLatin1(name)));
		return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
	};
	const auto manifest = read("update.json");
	const auto signature = read("update.json.sig");
	const auto publicKey = read("public.der");
	const auto os = QVersionNumber(10, 0, 0);
	const auto arch = QStringLiteral("x64");
	const auto package = QStringLiteral("portable");
	const auto find = [&](const QByteArray &json, qint64 code, const QVersionNumber &version) {
		return VerifyProjectRelease(json, signature, publicKey, code, arch, package, version);
	};
	const auto build = find(manifest, 70050020, os);
	if (!build
		|| build->version != QStringLiteral("v7.5.2-mod.1")
		|| !VerifyProjectReleaseFile(*build, base.filePath(QStringLiteral("portable.zip")))
		|| VerifyProjectReleaseFile(*build, base.filePath(QStringLiteral("corrupted.zip")))
		|| find(manifest, 70050021, os)
		|| find(manifest, 70050020, QVersionNumber(6, 3, 0))
		|| find(manifest + ' ', 70050020, os)
		|| VerifyProjectRelease(manifest, signature, publicKey, 70050020,
			QStringLiteral("arm64"), package, os)) {
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
