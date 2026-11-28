#pragma once

// A table widget that moves whole rows by drag and drop, and can commit the cell being changed.

#include <QTableWidget>
#include <QWidget>
#include <Qt>
#include <functional>

class QDropEvent;

class RowTable : public QTableWidget {
public:
	explicit RowTable(std::function<void(int aFrom, int aTo)> aOnMove);

	void CommitPendingInput();

protected:
	void startDrag(Qt::DropActions aActions) override;
	void dropEvent(QDropEvent* aEvent) override;

private:
	std::function<void(int aFrom, int aTo)> myOnMove;
};
