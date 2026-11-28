#include "row_table.hpp"

#include <QAbstractItemDelegate>
#include <QAbstractItemView>
#include <QDrag>
#include <QDropEvent>
#include <QLineEdit>
#include <QModelIndex>
#include <QTableWidget>
#include <Qt>
#include <functional>
#include <utility>

RowTable::RowTable(std::function<void(int aFrom, int aTo)> aOnMove)
	: myOnMove(std::move(aOnMove)) {
	setSelectionBehavior(QAbstractItemView::SelectRows);
	setSelectionMode(QAbstractItemView::SingleSelection);
	setDragDropMode(QAbstractItemView::InternalMove);
	// Rows are dropped between others, never onto them.
	setDragDropOverwriteMode(false);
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

// Like the one of Qt, which then removes the row that was moved; here, the drop has moved it.
void
RowTable::startDrag(Qt::DropActions /*aActions*/) {
	auto* drag = new QDrag(this);
	drag->setMimeData(model()->mimeData(selectedIndexes()));
	drag->exec(Qt::MoveAction);
}

void
RowTable::dropEvent(QDropEvent* aEvent) {
	if (aEvent->source() != this || currentRow() < 0) {
		return;
	}
	const QModelIndex place = indexAt(aEvent->position().toPoint());
	int before = rowCount();
	if (place.isValid()) {
		const bool isBelow = aEvent->position().toPoint().y() > visualRect(place).center().y();
		before = isBelow ? place.row() + 1 : place.row();
	}
	const int from = currentRow();
	// Taking the row out moves everything after it one place forward.
	const int target = before > from ? before - 1 : before;
	aEvent->acceptProposedAction();
	setState(QAbstractItemView::NoState);
	viewport()->update();
	if (target != from) {
		myOnMove(from, target);
	}
}
