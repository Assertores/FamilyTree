#pragma once

// What a saved Person File holds, as the Library reads it and as it is written.

#include <family_tree/api.h>
#include <support/test_support.hpp>

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <filesystem>
#include <string>
#include <vector>

namespace end_to_end {

// The JSON object of a Person File; empty if it holds none.
inline QJsonObject
Json(const std::string& aContent) {
	return QJsonDocument::fromJson(QByteArray::fromStdString(aContent)).object();
}

// A list of texts of a Person File.
inline std::vector<std::string>
JsonTexts(const QJsonObject& aObject, const QString& aKey) {
	std::vector<std::string> texts;
	const QJsonArray entries = aObject.value(aKey).toArray();
	for (const auto& entry : entries) {
		texts.push_back(entry.toString().toStdString());
	}
	return texts;
}

// A part of each entry of a list of objects, e.g. the names of the Places of Residence.
inline std::vector<std::string>
JsonParts(const QJsonObject& aObject, const QString& aKey, const QString& aPart) {
	std::vector<std::string> texts;
	const QJsonArray entries = aObject.value(aKey).toArray();
	for (const auto& entry : entries) {
		texts.push_back(entry.toObject().value(aPart).toString().toStdString());
	}
	return texts;
}

// Opens a Data Folder, as the Browsing Application does.
inline FT_Result
OpenDataFolder(const std::filesystem::path& aFolder, test::ContextGuard& aOutContext) {
	return FT_Create(aFolder.u8string().c_str(), &aOutContext, nullptr);
}

inline bool
IsMissing(const FT_Context* aContext, const char* aText) {
	bool missing = false;
	return FT_IsDefaultString(aContext, aText, &missing, nullptr) == FT_OK && missing;
}

} // namespace end_to_end
