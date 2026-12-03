#include "row_table.hpp"

#include <QAbstractItemDelegate>
#include <QAbstractItemView>
#include <QColor>
#include <QDrag>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFocusEvent>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QModelIndex>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QPoint>
#include <QRect>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <Qt>
#include <functional>
#include <utility>

namespace {

constexpr int theNoRow = -1;

// The middle between two colors, closer to aNear.
QColor
PrivBlend(const QColor& aNear, const QColor& aFar) {
	constexpr float share = 0.3F;
	const auto mix = [](float aFrom, float aTo) { return aFrom + (share * (aTo - aFrom)); };
	return QColor::fromRgbF(
		mix(aNear.redF(), aFar.redF()),
		mix(aNear.greenF(), aFar.greenF()),
		mix(aNear.blueF(), aFar.blueF()));
}

// Highlights the current cell faintly, so that its text stays readable in every theme.
class CellDelegate : public QStyledItemDelegate {
public:
	using QStyledItemDelegate::QStyledItemDelegate;

protected:
	void initStyleOption(QStyleOptionViewItem* aOption, const QModelIndex& aIndex) const override {
		QStyledItemDelegate::initStyleOption(aOption, aIndex);
		QPalette& colors = aOption->palette;
		colors.setColor(
			QPalette::Highlight,
			PrivBlend(colors.color(QPalette::Base), colors.color(QPalette::Highlight)));
		colors.setColor(QPalette::HighlightedText, colors.color(QPalette::Text));
	}
};

} // namespace

RowTable::RowTable(std::function<void(int aFrom, int aTo)> aOnMove)
	: myOnMove(std::move(aOnMove)) {
	// The cell that typing changes is highlighted, not its row; dragging it still moves the row.
	setSelectionBehavior(QAbstractItemView::SelectItems);
	setItemDelegate(new CellDelegate(this));
	setSelectionMode(QAbstractItemView::SingleSelection);
	setDragDropMode(QAbstractItemView::InternalMove);
	// The text of a row is never replaced by the dropped one.
	setDragDropOverwriteMode(false);
	// The one of Qt shows a place between two rows; a row takes the place of the one it is dropped
	// on.
	setDropIndicatorShown(false);
	// Tab goes on to the next field instead of the next cell.
	setTabKeyNavigation(false);
}

void
RowTable::CommitPendingInput() {
	for (QLineEdit* editor : viewport()->findChildren<QLineEdit*>()) {
		// Hidden, if it was closed already and is only deleted later.
		if (editor->isHidden()) {
			continue;
		}
		commitData(editor);
		closeEditor(editor, QAbstractItemDelegate::NoHint);
	}
}

// The current cell is highlighted only while the table has the focus, as nothing can be typed into
// it otherwise.
void
RowTable::focusInEvent(QFocusEvent* aEvent) {
	QTableWidget::focusInEvent(aEvent);
	selectionModel()->select(currentIndex(), QItemSelectionModel::ClearAndSelect);
}

void
RowTable::focusOutEvent(QFocusEvent* aEvent) {
	QTableWidget::focusOutEvent(aEvent);
	clearSelection();
}

// Like the one of Qt, which then removes the row that was moved; here, the drop has moved it.
void
RowTable::startDrag(Qt::DropActions /*aActions*/) {
	auto* drag = new QDrag(this);
	drag->setMimeData(model()->mimeData(selectedIndexes()));
	drag->exec(Qt::MoveAction);
	// Also after a drag that was cancelled.
	PrivShowTarget(theNoRow);
}

void
RowTable::dragMoveEvent(QDragMoveEvent* aEvent) {
	QTableWidget::dragMoveEvent(aEvent);
	if (aEvent->source() != this) {
		aEvent->ignore();
		return;
	}
	aEvent->acceptProposedAction();
	PrivShowTarget(PrivTarget(aEvent->position().toPoint()));
}

void
RowTable::dragLeaveEvent(QDragLeaveEvent* aEvent) {
	QTableWidget::dragLeaveEvent(aEvent);
	PrivShowTarget(theNoRow);
}

void
RowTable::dropEvent(QDropEvent* aEvent) {
	PrivShowTarget(theNoRow);
	if (aEvent->source() != this || currentRow() < 0) {
		return;
	}
	const int from = currentRow();
	const int target = PrivTarget(aEvent->position().toPoint());
	aEvent->acceptProposedAction();
	setState(QAbstractItemView::NoState);
	if (target != from) {
		myOnMove(from, target);
	}
}

void
RowTable::paintEvent(QPaintEvent* aEvent) {
	QTableWidget::paintEvent(aEvent);
	if (myTarget == theNoRow || myTarget == currentRow()) {
		return;
	}
	// On the side of the row where the dragged one will be.
	const QRect row = visualRect(model()->index(myTarget, 0));
	constexpr int lineWidth = 2;
	const int top = myTarget > currentRow() ? row.bottom() + 1 - lineWidth : row.top();
	QPainter painter(viewport());
	painter.fillRect(
		QRect(0, top, viewport()->width(), lineWidth),
		palette().color(QPalette::Highlight));
}

int
RowTable::PrivTarget(const QPoint& aPosition) const {
	const QModelIndex place = indexAt(aPosition);
	return place.isValid() ? place.row() : rowCount() - 1;
}

void
RowTable::PrivShowTarget(int aRow) {
	myTarget = aRow;
	viewport()->update();
}
