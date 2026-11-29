#include "elided_label.hpp"

#include <QFontMetrics>
#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QRect>
#include <QSize>
#include <QString>
#include <QTextDocument>
#include <Qt>

ElidedLabel::ElidedLabel() { setTextFormat(Qt::PlainText); }

void
ElidedLabel::Show(const QString& aText) {
	setText(aText);
	// A tooltip is formatted whenever it looks like HTML, so that it is made HTML that shows the
	// text.
	setToolTip(aText.isEmpty() ? QString() : Qt::convertFromPlainText(aText, Qt::WhiteSpaceNormal));
}

QSize
ElidedLabel::minimumSizeHint() const {
	return {0, QLabel::minimumSizeHint().height()};
}

void
ElidedLabel::paintEvent(QPaintEvent* /*aEvent*/) {
	QPainter painter(this);
	const QRect place = contentsRect();
	painter.setPen(palette().color(foregroundRole()));
	// At the start of the line, as the other labels.
	painter.drawText(
		place,
		Qt::AlignVCenter | Qt::TextSingleLine,
		fontMetrics().elidedText(text(), Qt::ElideRight, place.width()));
}
