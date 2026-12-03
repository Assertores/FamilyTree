#pragma once

// One tag of the search: a text with a × that removes it (docs/user_interface.md#main-window-1).

#include <QFrame>
#include <QString>
#include <functional>

class QPaintEvent;

class Tag : public QFrame {
public:
	Tag(const QString& aText, std::function<void(Tag*)> aOnRemove);

	[[nodiscard]] QString Text() const;

protected:
	void paintEvent(QPaintEvent* aEvent) override;

private:
	QString myText;
	std::function<void(Tag*)> myOnRemove;
};
