#pragma once

// A panel that looks like a field of one line, around other widgets.

#include <QWidget>

class QPaintEvent;

class LinePanel : public QWidget {
public:
	LinePanel();

protected:
	void paintEvent(QPaintEvent* aEvent) override;
};
