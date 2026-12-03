#pragma once

// The German translations of the Browsing Application and of Qt's own texts
// (docs/decisions/adr_0039.md), installed while this object exists. Built before the first
// window, as a widget takes its texts when it is built.

#include <memory>
#include <vector>

class QTranslator;

class GermanTranslations {
public:
	GermanTranslations();
	~GermanTranslations();
	GermanTranslations(const GermanTranslations&) = delete;
	GermanTranslations& operator=(const GermanTranslations&) = delete;
	GermanTranslations(GermanTranslations&&) = delete;
	GermanTranslations& operator=(GermanTranslations&&) = delete;

	// Whether the translation of the Browsing Application was found and installed; Qt's own may be
	// missing, which leaves only the buttons of Qt's dialogs in English.
	[[nodiscard]] bool Installed() const;

private:
	std::vector<std::unique_ptr<QTranslator>> myTranslators;
	bool myIsInstalled = false;
};
