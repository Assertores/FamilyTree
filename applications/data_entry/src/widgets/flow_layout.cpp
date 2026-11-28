#include "flow_layout.hpp"

#include <QLayout>
#include <QLayoutItem>
#include <QMargins>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <algorithm>
#include <cstddef>
#include <memory>

namespace {

// Qt counts with int. Safe, as there are never more items than a person enters by hand.
int
PrivCount(std::size_t aSize) {
	return static_cast<int>(aSize);
}

// The last item, the input field, stays wide enough to type in.
constexpr int theLastItemWidth = 120;

} // namespace

void
FlowLayout::addItem(QLayoutItem* aItem) {
	myItems.emplace_back(aItem);
	invalidate();
}

int
FlowLayout::count() const {
	return PrivCount(myItems.size());
}

QLayoutItem*
FlowLayout::itemAt(int aIndex) const {
	if (aIndex < 0 || aIndex >= count()) {
		return nullptr;
	}
	return myItems.at(static_cast<std::size_t>(aIndex)).get();
}

QLayoutItem*
FlowLayout::takeAt(int aIndex) {
	if (aIndex < 0 || aIndex >= count()) {
		return nullptr;
	}
	const auto position = myItems.begin() + aIndex;
	QLayoutItem* item = position->release();
	myItems.erase(position);
	invalidate();
	return item;
}

int
FlowLayout::heightForWidth(int aWidth) const {
	return PrivArrange(QRect(0, 0, aWidth, 0), false);
}

QSize
FlowLayout::minimumSize() const {
	QSize size(theLastItemWidth, 0);
	for (const auto& item : myItems) {
		size = size.expandedTo(QSize(0, item->sizeHint().height()));
	}
	const QMargins margins = contentsMargins();
	return size.grownBy(margins);
}

void
FlowLayout::setGeometry(const QRect& aRectangle) {
	QLayout::setGeometry(aRectangle);
	(void)PrivArrange(aRectangle, true);
}

int
FlowLayout::PrivArrange(const QRect& aRectangle, bool aMove) const {
	const QRect area = aRectangle.marginsRemoved(contentsMargins());
	QPoint corner = area.topLeft();
	int lineHeight = 0;
	for (const auto& item : myItems) {
		const bool isLast = item == myItems.back();
		const QSize hint = item->sizeHint();
		// An entry longer than the field is cut off at its end.
		const int width = std::min(isLast ? theLastItemWidth : hint.width(), area.width());
		const bool isFirstOfLine = corner.x() == area.left();
		if (!isFirstOfLine && corner.x() + width > area.left() + area.width()) {
			corner = QPoint(area.left(), corner.y() + lineHeight + spacing());
			lineHeight = 0;
		}
		if (aMove) {
			const int rest = area.left() + area.width() - corner.x();
			item->setGeometry(QRect(corner, QSize(isLast ? rest : width, hint.height())));
		}
		lineHeight = std::max(lineHeight, hint.height());
		corner.rx() += width + spacing();
	}
	const int top = aRectangle.top() + contentsMargins().top();
	return corner.y() + lineHeight - top + contentsMargins().top() + contentsMargins().bottom();
}
