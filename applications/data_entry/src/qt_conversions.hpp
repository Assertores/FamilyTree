#pragma once

// Texts and paths between Qt, which the windows use, and the standard types of everything else.

#include <QString>
#include <filesystem>
#include <string>

QString ToQtText(const std::string& aText);
std::string ToText(const QString& aText);
QString ToQtPath(const std::filesystem::path& aPath);
std::filesystem::path ToPath(const QString& aPath);

// A Person File with its Person Folder, e.g. "7_Karl_Huber/data.json", as the user knows it.
QString ShownPersonFile(const std::filesystem::path& aPersonFile);
