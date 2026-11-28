#pragma once

// A panel that looks like a field of one line, around other widgets.

#include <QRect>
#include <QWidget>

class QPaintEvent;

class LinePanel : public QWidget {
public:
	LinePanel();

	// Marks a place between the widgets in it; an empty rectangle marks none.
	void Mark(const QRect& aPlace);

protected:
	void paintEvent(QPaintEvent* aEvent) override;

private:
	QRect myMark;
};
