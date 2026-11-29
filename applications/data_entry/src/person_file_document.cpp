// The Person File reader and writer with QJsonDocument (docs/decisions/adr_0037.md). The JSON
// object as opened is the only state besides the dirty flag and the hash of the file: every method
// changes the key, entry or part it names, and the Details are read from the object on each call.

#include "person_file_document.hpp"

#include <QByteArray>
#include <QChar>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QSaveFile>
#include <QString>
#include <Qt>
#include <QtTypes>
#include <cassert>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace {

// The keys of the Person File, as the Library reads them (docs/requirements/req_0003.md). Functions
// instead of constants, as constructing a QString may throw.
QString
PrivVersionKey() {
	return QStringLiteral("Version");
}

QString
PrivIdKey() {
	return QStringLiteral("Id");
}

QString
PrivKey(TextField aField) {
	switch (aField) {
	case TextField::Title:
		return QStringLiteral("Title");
	case TextField::TitleOfNobility:
		return QStringLiteral("TitleOfNobility");
	case TextField::Gender:
		return QStringLiteral("Gender");
	case TextField::DateOfBirth:
		return QStringLiteral("DateOfBirth");
	case TextField::PlaceOfBirth:
		return QStringLiteral("PlaceOfBirth");
	case TextField::DateOfDeath:
		return QStringLiteral("DateOfDeath");
	case TextField::PlaceOfDeath:
		return QStringLiteral("PlaceOfDeath");
	case TextField::Remarks:
		return QStringLiteral("Remarks");
	case TextField::Recording:
		return QStringLiteral("Audio");
	}
	return {}; // a value outside the enum, which matches no key
}

QString
PrivKey(ListField aField) {
	switch (aField) {
	case ListField::FirstNames:
		return QStringLiteral("FirstNames");
	case ListField::LastNames:
		return QStringLiteral("LastNames");
	case ListField::Professions:
		return QStringLiteral("Profession");
	case ListField::PlacesOfResidence:
		return QStringLiteral("PlaceOfResidence");
	case ListField::Pictures:
		return QStringLiteral("Images");
	}
	return {}; // a value outside the enum, which matches no key
}

QString
PrivKey(ResidencePart aPart) {
	switch (aPart) {
	case ResidencePart::Name:
		return QStringLiteral("Name");
	case ResidencePart::StartDate:
		return QStringLiteral("StartDate");
	case ResidencePart::EndDate:
		return QStringLiteral("EndDate");
	}
	return {}; // a value outside the enum, which matches no key
}

QString
PrivQtText(const std::string& aText) {
	return QString::fromStdString(aText);
}

// QFileInfo converts the path from the encoding of the operating system, as QFile would.
QString
PrivQtPath(const std::filesystem::path& aPath) {
	return QFileInfo(aPath).filePath();
}

// QJsonDocument keeps every number as a double or a 64-bit integer, and cannot tell "1.0" from
// "1". Accepts both, as settled with the user; a number with a fraction, or one too large for
// long long, is no Person Id.
std::optional<long long>
PrivInteger(const QJsonValue& aValue) {
	if (!aValue.isDouble()) {
		return std::nullopt;
	}
	const qint64 integer = aValue.toInteger();
	if (static_cast<double>(integer) != aValue.toDouble()) {
		return std::nullopt;
	}
	return integer;
}

// The Remarks are a list of lines in the Person File (docs/requirements/req_0003.md). Splitting
// keeps empty lines, also at the end, so that joining gives the text back unchanged.
QJsonArray
PrivSplitIntoLines(const std::string& aText) {
	QJsonArray lines;
	for (const QString& line : PrivQtText(aText).split(QLatin1Char('\n'))) {
		lines.append(line);
	}
	return lines;
}

// A list of texts the form can show: an array of nothing but texts.
std::optional<std::vector<std::string>>
PrivTexts(const QJsonValue& aValue) {
	if (!aValue.isArray()) {
		return std::nullopt;
	}
	std::vector<std::string> texts;
	const QJsonArray entries = aValue.toArray();
	for (const auto& entry : entries) {
		if (!entry.isString()) {
			return std::nullopt;
		}
		texts.push_back(entry.toString().toStdString());
	}
	return texts;
}

// A part of a Place of Residence the form can show: a text, or missing, which reads as empty.
std::optional<std::string>
PrivPart(const QJsonObject& aResidence, ResidencePart aPart) {
	const QJsonValue value = aResidence.value(PrivKey(aPart));
	if (value.isUndefined()) {
		return std::string();
	}
	if (!value.isString()) {
		return std::nullopt;
	}
	return value.toString().toStdString();
}

std::optional<std::vector<ResidenceEntry>>
PrivResidences(const QJsonValue& aValue) {
	if (!aValue.isArray()) {
		return std::nullopt;
	}
	std::vector<ResidenceEntry> residences;
	const QJsonArray entries = aValue.toArray();
	for (const auto& entry : entries) {
		if (!entry.isObject()) {
			return std::nullopt;
		}
		const QJsonObject residence = entry.toObject();
		const auto name = PrivPart(residence, ResidencePart::Name);
		const auto startDate = PrivPart(residence, ResidencePart::StartDate);
		const auto endDate = PrivPart(residence, ResidencePart::EndDate);
		if (!name.has_value() || !startDate.has_value() || !endDate.has_value()) {
			return std::nullopt;
		}
		residences.push_back({*name, *startDate, *endDate});
	}
	return residences;
}

// Whether the form can show the list, so that its indexes are the indexes in the Person File.
bool
PrivIsShown(ListField aField, const QJsonValue& aValue) {
	if (aField == ListField::PlacesOfResidence) {
		return PrivResidences(aValue).has_value();
	}
	return PrivTexts(aValue).has_value();
}

Text
PrivText(const QJsonObject& aObject, TextField aField) {
	const QJsonValue value = aObject.value(PrivKey(aField));
	if (aField == TextField::Remarks) {
		const auto lines = PrivTexts(value);
		// A single empty line is no Remark, but no finding that there is none either, which is an
		// empty list (docs/requirements/req_0052.md).
		if (!lines.has_value() || *lines == std::vector<std::string>{std::string()}) {
			return std::nullopt;
		}
		std::string joined;
		const char* separator = "";
		for (const std::string& line : *lines) {
			joined += separator;
			joined += line;
			separator = "\n";
		}
		return joined;
	}
	if (!value.isString()) {
		return std::nullopt;
	}
	return value.toString().toStdString();
}

TextList
PrivList(const QJsonObject& aObject, ListField aField) {
	return PrivTexts(aObject.value(PrivKey(aField)));
}

// Whether a value is in the Person File that the form cannot show. Null holds nothing.
bool
PrivIsHidden(const QJsonObject& aObject, TextField aField) {
	const QJsonValue value = aObject.value(PrivKey(aField));
	if (value.isUndefined() || value.isNull()) {
		return false;
	}
	return aField == TextField::Remarks ? !PrivTexts(value).has_value() : !value.isString();
}

bool
PrivIsHidden(const QJsonObject& aObject, ListField aField) {
	const QJsonValue value = aObject.value(PrivKey(aField));
	return !value.isUndefined() && !value.isNull() && !PrivIsShown(aField, value);
}

// Safe, as a size is never negative.
std::size_t
PrivCount(const QJsonArray& aList) {
	return static_cast<std::size_t>(aList.size());
}

QByteArray
PrivHash(const QByteArray& aText) {
	return QCryptographicHash::hash(aText, QCryptographicHash::Sha256);
}

// Everything in the file; nothing if it cannot be read.
std::optional<QByteArray>
PrivReadAll(const std::filesystem::path& aPath) {
	QFile file(PrivQtPath(aPath));
	if (!file.open(QIODevice::ReadOnly)) {
		return std::nullopt;
	}
	QByteArray text = file.readAll();
	// Reading can fail in the middle of the file, e.g. when its disk is removed.
	if (file.error() != QFileDevice::NoError) {
		return std::nullopt;
	}
	return text;
}

// An index of the form as an index of a QJsonArray. Safe, as the caller checked it against the
// size of the array, which fits into qsizetype.
qsizetype
PrivIndex(std::size_t aIndex) {
	return static_cast<qsizetype>(aIndex);
}

} // namespace

struct PersonFileDocument::Content {
	QJsonObject object;
	bool dirty = false;
	// Of what was last read from or written to the disk; empty for a Person never saved.
	QByteArray hash;

	// Every change goes through these two, so that writing the value a key already has changes
	// nothing, and does not set the dirty flag (docs/decisions/adr_0037.md).
	void Write(const QString& aKey, const QJsonValue& aValue) {
		if (object.value(aKey) == aValue) {
			return;
		}
		object.insert(aKey, aValue);
		dirty = true;
	}

	void Remove(const QString& aKey) {
		if (!object.contains(aKey)) {
			return;
		}
		object.remove(aKey);
		dirty = true;
	}

	// The list, if the form can show it and it has the entry; the form only passes indexes of a
	// list it shows, so anything else is a mistake of the form, and changes nothing.
	[[nodiscard]] std::optional<QJsonArray> ShownList(ListField aField, std::size_t aIndex) const {
		const QJsonValue value = object.value(PrivKey(aField));
		const bool hasEntry = PrivIsShown(aField, value) && aIndex < PrivCount(value.toArray());
		// clang-tidy 23 reports every assert as one that could be a static_assert.
		// NOLINTNEXTLINE(cert-dcl03-c,misc-static-assert)
		assert(hasEntry && "an index outside a list the form shows");
		if (!hasEntry) {
			return std::nullopt;
		}
		return value.toArray();
	}
};

bool
operator==(const ResidenceEntry& aLeft, const ResidenceEntry& aRight) {
	return std::tie(aLeft.name, aLeft.startDate, aLeft.endDate)
		   == std::tie(aRight.name, aRight.startDate, aRight.endDate);
}

bool
operator==(const PersonFileDetails& aLeft, const PersonFileDetails& aRight) {
	const auto fields = [](const PersonFileDetails& aDetails) {
		return std::tie(
			aDetails.id,
			aDetails.title,
			aDetails.firstNames,
			aDetails.titleOfNobility,
			aDetails.lastNames,
			aDetails.gender,
			aDetails.dateOfBirth,
			aDetails.placeOfBirth,
			aDetails.dateOfDeath,
			aDetails.placeOfDeath,
			aDetails.professions,
			aDetails.placesOfResidence,
			aDetails.remarks,
			aDetails.recording,
			aDetails.pictures);
	};
	return fields(aLeft) == fields(aRight);
}

const char*
PersonFileDocument::CurrentFormatVersion() {
	// docs/decisions/adr_0042.md
	return "1F10B769-08DE-442F-85BA-737B7F2B4803";
}

PersonFileDocument::PersonFileDocument()
	: myContent(std::make_unique<Content>()) {
	myContent->object.insert(PrivVersionKey(), QString::fromLatin1(CurrentFormatVersion()));
}

PersonFileDocument::PersonFileDocument(PersonFileDocument&& aOther) noexcept = default;

PersonFileDocument& PersonFileDocument::operator=(PersonFileDocument&& aOther) noexcept = default;

PersonFileDocument::~PersonFileDocument() = default;

OpenResult
PersonFileDocument::Open(const std::filesystem::path& aPath, PersonFileDocument& aOutDocument) {
	const auto text = PrivReadAll(aPath);
	if (!text.has_value()) {
		return OpenResult::Unreadable;
	}
	QJsonParseError error{};
	const QJsonDocument json = QJsonDocument::fromJson(*text, &error);
	if (error.error != QJsonParseError::NoError || !json.isObject()) {
		return OpenResult::NoPersonFile;
	}
	const QJsonObject object = json.object();
	const QJsonValue version = object.value(PrivVersionKey());
	if (!version.isString()) {
		return OpenResult::NoPersonFile;
	}
	// Before the "Id", as another Format Version need not have one.
	if (version.toString().compare(QString::fromLatin1(CurrentFormatVersion()), Qt::CaseInsensitive)
		!= 0) {
		return OpenResult::OtherFormatVersion;
	}
	if (!PrivInteger(object.value(PrivIdKey())).has_value()) {
		return OpenResult::NoPersonFile;
	}
	aOutDocument.myContent->object = object;
	aOutDocument.myContent->dirty = false;
	aOutDocument.myContent->hash = PrivHash(*text);
	return OpenResult::Opened;
}

bool
PersonFileDocument::Save(const std::filesystem::path& aPath) {
	const QString path = PrivQtPath(aPath);
	if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
		return false;
	}
	QSaveFile file(path);
	if (!file.open(QIODevice::WriteOnly)) {
		return false;
	}
	const QByteArray text = QJsonDocument(myContent->object).toJson(QJsonDocument::Indented);
	if (file.write(text) != text.size()) {
		return false;
	}
	// Without a commit, QSaveFile discards what it wrote, and the old file stays as it was.
	if (!file.commit()) {
		return false;
	}
	myContent->dirty = false;
	myContent->hash = PrivHash(text);
	return true;
}

bool
PersonFileDocument::IsChangedOnDisk(const std::filesystem::path& aPath) const {
	if (!QFileInfo::exists(PrivQtPath(aPath))) {
		return false;
	}
	const auto text = PrivReadAll(aPath);
	return !text.has_value() || PrivHash(*text) != myContent->hash;
}

PersonFileDetails
PersonFileDocument::Details() const {
	const QJsonObject& object = myContent->object;
	PersonFileDetails details;
	details.id = PrivInteger(object.value(PrivIdKey()));
	details.title = PrivText(object, TextField::Title);
	details.firstNames = PrivList(object, ListField::FirstNames);
	details.titleOfNobility = PrivText(object, TextField::TitleOfNobility);
	details.lastNames = PrivList(object, ListField::LastNames);
	details.gender = PrivText(object, TextField::Gender);
	details.dateOfBirth = PrivText(object, TextField::DateOfBirth);
	details.placeOfBirth = PrivText(object, TextField::PlaceOfBirth);
	details.dateOfDeath = PrivText(object, TextField::DateOfDeath);
	details.placeOfDeath = PrivText(object, TextField::PlaceOfDeath);
	details.professions = PrivList(object, ListField::Professions);
	details.placesOfResidence = PrivResidences(object.value(PrivKey(ListField::PlacesOfResidence)));
	details.remarks = PrivText(object, TextField::Remarks);
	// The form shows no state for the Media; a Recording or Pictures it cannot show are none.
	details.recording = PrivText(object, TextField::Recording).value_or(std::string());
	details.pictures = PrivList(object, ListField::Pictures).value_or(std::vector<std::string>());
	return details;
}

HiddenFields
PersonFileDocument::Hidden() const {
	HiddenFields hidden;
	for (const TextField field : {
			 TextField::Title,
			 TextField::TitleOfNobility,
			 TextField::Gender,
			 TextField::DateOfBirth,
			 TextField::PlaceOfBirth,
			 TextField::DateOfDeath,
			 TextField::PlaceOfDeath,
			 TextField::Remarks,
			 TextField::Recording,
		 }) {
		if (PrivIsHidden(myContent->object, field)) {
			hidden.texts.push_back(field);
		}
	}
	for (const ListField field : {
			 ListField::FirstNames,
			 ListField::LastNames,
			 ListField::Professions,
			 ListField::PlacesOfResidence,
			 ListField::Pictures,
		 }) {
		if (PrivIsHidden(myContent->object, field)) {
			hidden.lists.push_back(field);
		}
	}
	return hidden;
}

bool
PersonFileDocument::IsDirty() const {
	return myContent->dirty;
}

void
PersonFileDocument::SetId(std::optional<long long> aId) {
	if (!aId.has_value()) {
		myContent->Remove(PrivIdKey());
		return;
	}
	myContent->Write(PrivIdKey(), QJsonValue(static_cast<qint64>(*aId)));
}

void
PersonFileDocument::SetText(TextField aField, const std::string& aText) {
	if (aText.empty()) {
		myContent->Remove(PrivKey(aField));
		return;
	}
	if (aField == TextField::Remarks) {
		myContent->Write(PrivKey(aField), PrivSplitIntoLines(aText));
		return;
	}
	myContent->Write(PrivKey(aField), PrivQtText(aText));
}

void
PersonFileDocument::SetState(TextField aField, DetailState aState) {
	switch (aState) {
	case DetailState::NotEntered:
		myContent->Remove(PrivKey(aField));
		return;
	case DetailState::KnownNotToExist:
		if (aField == TextField::Remarks) {
			myContent->Write(PrivKey(aField), QJsonArray());
			return;
		}
		myContent->Write(PrivKey(aField), QString());
		return;
	}
	// A value outside the enum changes nothing.
}

void
PersonFileDocument::SetState(ListField aField, DetailState aState) {
	switch (aState) {
	case DetailState::NotEntered:
		myContent->Remove(PrivKey(aField));
		return;
	case DetailState::KnownNotToExist:
		myContent->Write(PrivKey(aField), QJsonArray());
		return;
	}
	// A value outside the enum changes nothing.
}

void
PersonFileDocument::AppendEntry(ListField aField) {
	const QString key = PrivKey(aField);
	const QJsonValue value = myContent->object.value(key);
	// A list the form cannot show reads as not entered, so a new list replaces it.
	QJsonArray list = PrivIsShown(aField, value) ? value.toArray() : QJsonArray();
	if (aField == ListField::PlacesOfResidence) {
		list.append(QJsonObject());
	} else {
		list.append(QString());
	}
	myContent->Write(key, list);
}

void
PersonFileDocument::SetEntry(ListField aField, std::size_t aIndex, const std::string& aText) {
	// A Place of Residence is an object, which only SetResidencePart changes.
	if (aField == ListField::PlacesOfResidence) {
		return;
	}
	const auto list = myContent->ShownList(aField, aIndex);
	if (!list.has_value()) {
		return;
	}
	QJsonArray changed = *list;
	changed.replace(PrivIndex(aIndex), PrivQtText(aText));
	myContent->Write(PrivKey(aField), changed);
}

void
PersonFileDocument::RemoveEntry(ListField aField, std::size_t aIndex) {
	const auto list = myContent->ShownList(aField, aIndex);
	if (!list.has_value()) {
		return;
	}
	QJsonArray changed = *list;
	changed.removeAt(PrivIndex(aIndex));
	// An empty list would be known not to exist, but removing an entry is no such finding.
	if (changed.isEmpty()) {
		myContent->Remove(PrivKey(aField));
		return;
	}
	myContent->Write(PrivKey(aField), changed);
}

void
PersonFileDocument::MoveEntry(ListField aField, std::size_t aFrom, std::size_t aTo) {
	const auto list = myContent->ShownList(aField, aFrom);
	if (!list.has_value() || !myContent->ShownList(aField, aTo).has_value()) {
		return;
	}
	QJsonArray changed = *list;
	const QJsonValue entry = changed.takeAt(PrivIndex(aFrom));
	changed.insert(PrivIndex(aTo), entry);
	myContent->Write(PrivKey(aField), changed);
}

void
PersonFileDocument::SetResidencePart(
	std::size_t aIndex,
	ResidencePart aPart,
	const std::string& aText) {
	const auto list = myContent->ShownList(ListField::PlacesOfResidence, aIndex);
	if (!list.has_value()) {
		return;
	}
	QJsonArray changed = *list;
	QJsonObject residence = changed.at(PrivIndex(aIndex)).toObject();
	if (aText.empty()) {
		residence.remove(PrivKey(aPart));
	} else {
		residence.insert(PrivKey(aPart), PrivQtText(aText));
	}
	changed.replace(PrivIndex(aIndex), residence);
	myContent->Write(PrivKey(ListField::PlacesOfResidence), changed);
}
