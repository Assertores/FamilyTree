#pragma once

// Receives what QDesktopServices would hand to the operating system, so that no program starts in
// the tests (docs/decisions/adr_0048.md). Set for the scheme "file" while it exists.

#include <QDesktopServices>
#include <QObject>
#include <QString>
#include <QUrl>
#include <vector>

class UrlReceiver : public QObject {
	Q_OBJECT

public:
	UrlReceiver() { QDesktopServices::setUrlHandler(QStringLiteral("file"), this, "Receive"); }
	UrlReceiver(const UrlReceiver&) = delete;
	UrlReceiver& operator=(const UrlReceiver&) = delete;
	UrlReceiver(UrlReceiver&&) = delete;
	UrlReceiver& operator=(UrlReceiver&&) = delete;
	~UrlReceiver() override { QDesktopServices::unsetUrlHandler(QStringLiteral("file")); }

	// The local paths of what would have been opened, in order.
	std::vector<QString> opened;

public slots: // NOLINT(readability-redundant-access-specifiers): the slots of Qt are a section
	void Receive(const QUrl& aUrl) { opened.push_back(aUrl.toLocalFile()); }
};
