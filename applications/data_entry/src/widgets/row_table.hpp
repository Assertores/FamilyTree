#pragma once

// A table widget that moves whole rows by drag and drop, and can commit the cell being changed.

#include <QTableWidget>
#include <QWidget>
#include <Qt>
#include <functional>

class QDragLeaveEvent;
class QDragMoveEvent;
class QDropEvent;
class QFocusEvent;
class QPaintEvent;
class QPoint;

class RowTable : public QTableWidget {
public:
	explicit RowTable(std::function<void(int aFrom, int aTo)> aOnMove);

	void CommitPendingInput();

protected:
	void focusInEvent(QFocusEvent* aEvent) override;
	void focusOutEvent(QFocusEvent* aEvent) override;
	void startDrag(Qt::DropActions aActions) override;
	void dragMoveEvent(QDragMoveEvent* aEvent) override;
	void dragLeaveEvent(QDragLeaveEvent* aEvent) override;
	void dropEvent(QDropEvent* aEvent) override;
	void paintEvent(QPaintEvent* aEvent) override;

private:
	// The row whose place a row dropped at aPosition takes.
	[[nodiscard]] int PrivTarget(const QPoint& aPosition) const;
	// Marks the row whose place the dragged one would take, or none.
	void PrivShowTarget(int aRow);

	std::function<void(int aFrom, int aTo)> myOnMove;
	// Negative while no row is dragged over the table.
	int myTarget = -1;
};
