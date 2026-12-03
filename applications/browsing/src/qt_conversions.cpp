#include "qt_conversions.hpp"

#include <QFileInfo>
#include <QString>
#include <QtContainerFwd>
#include <filesystem>
#include <string>
#include <vector>

QString
ToQtText(const std::string& aText) {
	return QString::fromStdString(aText);
}

QString
ToQtText(const std::vector<std::string>& aTexts, const QString& aSeparator) {
	QStringList texts;
	for (const std::string& text : aTexts) {
		texts.append(ToQtText(text));
	}
	return texts.join(aSeparator);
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
