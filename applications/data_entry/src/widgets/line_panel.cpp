#include "line_panel.hpp"

#include <QApplication>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QRect>
#include <QStyle>
#include <QStyleOptionFrame>
#include <QWidget>

LinePanel::LinePanel() {
	// Its outline shows whether a widget in it has the focus.
	connect(qApp, &QApplication::focusChanged, this, [this] { update(); });
}

void
LinePanel::Mark(const QRect& aPlace) {
	myMark = aPlace;
	update();
}

void
LinePanel::paintEvent(QPaintEvent* /*aEvent*/) {
	QStyleOptionFrame option;
	option.initFrom(this);
	// Not the width the style has for this widget: Breeze has none for anything but a line edit.
	option.lineWidth = 1;
	option.state |= QStyle::State_Sunken;
	const QWidget* focused = QApplication::focusWidget();
	if (focused != nullptr && isAncestorOf(focused)) {
		option.state |= QStyle::State_HasFocus;
	}
	QPainter painter(this);
	style()->drawPrimitive(QStyle::PE_PanelLineEdit, &option, &painter, this);
	if (!myMark.isEmpty()) {
		painter.fillRect(myMark, palette().color(QPalette::Highlight));
	}
}
