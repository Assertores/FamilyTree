#pragma once

// A text of one line that is cut off with … where there is not enough room, instead of making the
// window wider. The tooltip shows all of it.

#include <QLabel>
#include <QSize>
#include <QString>

class QPaintEvent;

class ElidedLabel : public QLabel {
public:
	ElidedLabel();

	// Never formatted, e.g. one that looks like HTML.
	void Show(const QString& aText);

	[[nodiscard]] QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent* aEvent) override;
};
