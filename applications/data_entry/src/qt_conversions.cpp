#include "qt_conversions.hpp"

#include <QFileInfo>
#include <QString>
#include <filesystem>
#include <string>

QString
ToQtText(const std::string& aText) {
	return QString::fromStdString(aText);
}

std::string
ToText(const QString& aText) {
	return aText.toStdString();
}

// QFileInfo converts paths from and to the encoding of the operating system.
QString
ToQtPath(const std::filesystem::path& aPath) {
	return QFileInfo(aPath).filePath();
}

std::filesystem::path
ToPath(const QString& aPath) {
	return QFileInfo(aPath).filesystemFilePath();
}

QString
ShownPersonFile(const std::filesystem::path& aPersonFile) {
	return ToQtText(
		(aPersonFile.parent_path().filename() / aPersonFile.filename()).generic_u8string());
}
