#pragma once

// Texts and paths between Qt, which the windows use, and the standard types of everything else.

#include <QString>
#include <filesystem>
#include <string>
#include <vector>

QString ToQtText(const std::string& aText);
// All of them in one text, with aSeparator between them.
QString ToQtText(const std::vector<std::string>& aTexts, const QString& aSeparator);
std::string ToText(const QString& aText);
QString ToQtPath(const std::filesystem::path& aPath);
std::filesystem::path ToPath(const QString& aPath);
