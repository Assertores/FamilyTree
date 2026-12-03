#include "card_content.hpp"

#include "detail.hpp"
#include "person.hpp"
#include "qt_conversions.hpp"

#include <QCollator>
#include <QLocale>
#include <QString>
#include <algorithm>
#include <string>
#include <vector>

namespace {

std::string
PrivText(const Detail<std::string>& aDetail) {
	return aDetail.State() == DetailState::Given ? aDetail.Get() : std::string();
}

std::string
PrivFirst(const Detail<std::vector<std::string>>& aDetail) {
	if (aDetail.State() != DetailState::Given) {
		return {};
	}
	const std::vector<std::string>& texts = aDetail.Get();
	return texts.empty() ? std::string() : texts.front();
}

// Those that are not empty, with aSeparator between them.
std::string
PrivJoin(const std::vector<std::string>& aTexts, const std::string& aSeparator) {
	std::string result;
	for (const std::string& text : aTexts) {
		if (text.empty()) {
			continue;
		}
		result += (result.empty() ? std::string() : aSeparator) + text;
	}
	return result;
}

// An event after its sign; nothing if neither its date nor its place is known.
std::string
PrivEvent(
	const std::string& aSign,
	const Detail<std::string>& aDate,
	const Detail<std::string>& aPlace) {
	const std::string text = PrivJoin({PrivText(aDate), PrivText(aPlace)}, ", ");
	return text.empty() ? text : aSign + " " + text;
}

// Negative if aOne comes before aOther, positive if after; an empty name comes last.
int
PrivCompare(const QCollator& aCollator, const std::string& aOne, const std::string& aOther) {
	if (aOne.empty() || aOther.empty()) {
		return static_cast<int>(aOne.empty()) - static_cast<int>(aOther.empty());
	}
	return aCollator.compare(ToQtText(aOne), ToQtText(aOther));
}

} // namespace

CardContent
MakeCardContent(const Person& aPerson, bool aHasRecording) {
	CardContent content;
	content.person = aPerson.id;
	content.hasRecording = aHasRecording;
	content.firstName = PrivFirst(aPerson.firstNames);
	content.lastName = PrivFirst(aPerson.lastNames);
	content.name = PrivJoin(
		{
			PrivText(aPerson.title),
			content.firstName,
			PrivText(aPerson.titleOfNobility),
			content.lastName,
		},
		" ");
	content.birth = PrivEvent("*", aPerson.dateOfBirth, aPerson.placeOfBirth);
	content.death = PrivEvent("†", aPerson.dateOfDeath, aPerson.placeOfDeath);
	return content;
}

void
SortCards(std::vector<CardContent>& aCards) {
	// Whatever the language of the system is.
	const QCollator collator(QLocale(QLocale::German, QLocale::Germany));
	std::sort(
		aCards.begin(),
		aCards.end(),
		[&collator](const CardContent& aOne, const CardContent& aOther) {
			const int lastNames = PrivCompare(collator, aOne.lastName, aOther.lastName);
			if (lastNames != 0) {
				return lastNames < 0;
			}
			const int firstNames = PrivCompare(collator, aOne.firstName, aOther.firstName);
			if (firstNames != 0) {
				return firstNames < 0;
			}
			return aOne.person < aOther.person;
		});
}

QString
CardTexts::UnknownName() {
	return tr("name unknown");
}

QString
CardTexts::Name(const CardContent& aContent) {
	if (!aContent.name.empty()) {
		return ToQtText(aContent.name);
	}
	return QStringLiteral("%1 (%2)").arg(UnknownName(), QString::number(aContent.person));
}

QString
CardTexts::FirstLine(const CardContent& aContent) {
	if (!aContent.hasRecording) {
		return Name(aContent);
	}
	return Name(aContent) + QStringLiteral(" ♪");
}
