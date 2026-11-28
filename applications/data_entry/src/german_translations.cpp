#include "german_translations.hpp"

#include <QCoreApplication>
#include <QLibraryInfo>
#include <QString>
#include <QTranslator>
#include <memory>
#include <utility>

GermanTranslations::GermanTranslations() {
	// Qt's own texts first, as the translation installed last is asked first. The deployment tool
	// puts them next to the Application.
	auto qtTexts = std::make_unique<QTranslator>();
	const QString name = QStringLiteral("qt_de");
	bool isLoaded = qtTexts->load(name, QLibraryInfo::path(QLibraryInfo::TranslationsPath));
	if (!isLoaded) {
		isLoaded = qtTexts->load(
			name,
			QCoreApplication::applicationDirPath() + QStringLiteral("/translations"));
	}
	if (isLoaded) {
		QCoreApplication::installTranslator(qtTexts.get());
		myTranslators.push_back(std::move(qtTexts));
	}

	auto texts = std::make_unique<QTranslator>();
	if (!texts->load(QStringLiteral(":/translations/data_entry_de.qm"))) {
		return;
	}
	myIsInstalled = QCoreApplication::installTranslator(texts.get());
	myTranslators.push_back(std::move(texts));
}

// A translator that is destroyed is removed from the Application.
GermanTranslations::~GermanTranslations() = default;

bool
GermanTranslations::Installed() const {
	return myIsInstalled;
}
