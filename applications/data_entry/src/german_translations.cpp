// Stub of the work package Data Entry Form: installs nothing yet, so that the tests of the German
// texts build and fail (docs/workspace/implementers_notes.md).

#include "german_translations.hpp"

#include <QTranslator>

GermanTranslations::GermanTranslations() = default;

GermanTranslations::~GermanTranslations() = default;

bool
GermanTranslations::Installed() const {
	return !myTranslators.empty();
}
