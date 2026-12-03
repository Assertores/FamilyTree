#pragma once

// A table whose rows are the entries of a list, with a × beside each row that removes it, and a
// button below that adds one. Rows are reordered by drag and drop
// (docs/user_interface.md#data-entry-tool).

#include <QLabel>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <functional>
#include <vector>

class QEvent;
class QObject;
class QToolButton;
class RowTable;

class EntryTable : public QWidget {
public:
	// What the user does with the table; a row is moved to the index it has afterwards. Each is
	// called once the table shows the change, apart from onAdd, which has to show it itself.
	struct Actions {
		std::function<void()> onAdd;
		std::function<void(int aRow)> onRemove;
		std::function<void(int aFrom, int aTo)> onMove;
		// Without it, the cells cannot be changed.
		std::function<void(int aRow, int aColumn, const QString& aText)> onChange;
	};

	// With a title for each column, or a single empty one for a table without a header.
	EntryTable(const QStringList& aTitles, const QString& aAddText, Actions aActions);

	void Show(const std::vector<QStringList>& aRows);
	// Appends an empty row, and starts changing its first cell.
	void AddRow();
	[[nodiscard]] int Count() const;
	// Shown in grey while there are no rows.
	void ShowWhenEmpty(const QString& aText);
	// Commits the cell that is being changed, if there is one.
	void CommitPendingInput();
	[[nodiscard]] QWidget* Table();
	bool eventFilter(QObject* aObject, QEvent* aEvent) override;

private:
	void PrivInsertRow(const QStringList& aTexts);
	void PrivRemoveRow(int aRow);
	void PrivMoveRow(int aFrom, int aTo);
	// Sizes the table to its rows, and places a × beside each.
	void PrivArrange();

	Actions myActions;
	bool myHasHeader;
	RowTable* myTable;
	QWidget* myMargin;
	QPushButton* myAddButton;
	QLabel* myTextWhenEmpty;
	std::vector<QToolButton*> myRemoveButtons;
	// While the table is changed by the code, not by the user.
	bool myIsFilling = false;
};
