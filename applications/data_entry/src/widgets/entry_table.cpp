#include "entry_table.hpp"

#include "remove_button.hpp"
#include "row_table.hpp"

#include <QAbstractItemView>
#include <QEvent>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QObject>
#include <QPalette>
#include <QPushButton>
#include <QSizePolicy>
#include <QString>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QToolButton>
#include <QWidget>
#include <Qt>
#include <QtContainerFwd>
#include <QtTypes>
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

EntryTable::EntryTable(const QStringList& aTitles, const QString& aAddText, Actions aActions)
	: myActions(std::move(aActions))
	, myHasHeader(!aTitles.join(QString()).isEmpty())
	, myTable(new RowTable([this](int aFrom, int aTo) { PrivMoveRow(aFrom, aTo); }))
	, myMargin(new QWidget)
	, myAddButton(new QPushButton(aAddText))
	, myTextWhenEmpty(new QLabel(myTable->viewport())) {
	myTable->setColumnCount(static_cast<int>(aTitles.size()));
	myTable->setHorizontalHeaderLabels(aTitles);
	myTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
	myTable->horizontalHeader()->setHighlightSections(false);
	// A click on it does nothing, so it does not react to the mouse either.
	myTable->horizontalHeader()->setSectionsClickable(false);
	myTable->verticalHeader()->hide();
	// The table is as high as its rows; the window scrolls.
	myTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	myTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	myTable->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	if (myActions.onChange == nullptr) {
		myTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
	} else {
		myTable->setEditTriggers(
			QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed
			| QAbstractItemView::AnyKeyPressed);
	}

	myTextWhenEmpty->setForegroundRole(QPalette::PlaceholderText);
	constexpr int textMargin = 4;
	myTextWhenEmpty->setMargin(textMargin);

	// As wide as a ×, also without rows, so that nothing moves.
	const QToolButton* example = NewRemoveButton(myMargin);
	myMargin->setFixedWidth(example->sizeHint().width());
	delete example;

	auto* layout = new QGridLayout(this);
	layout->setContentsMargins({});
	layout->setSpacing(0);
	layout->addWidget(myTable, 0, 0);
	layout->addWidget(myMargin, 0, 1);
	layout->addWidget(myAddButton, 1, 0);

	// The × of a row follows it when the header or the rows get another height.
	myTable->viewport()->installEventFilter(this);
	connect(myAddButton, &QPushButton::clicked, this, [this] { myActions.onAdd(); });
	connect(myTable, &QTableWidget::cellChanged, this, [this](int aRow, int aColumn) {
		if (!myIsFilling) {
			myActions.onChange(aRow, aColumn, myTable->item(aRow, aColumn)->text());
		}
	});
	PrivArrange();
}

void
EntryTable::Show(const std::vector<QStringList>& aRows) {
	myTable->setRowCount(0);
	for (const QStringList& texts : aRows) {
		PrivInsertRow(texts);
	}
	PrivArrange();
}

void
EntryTable::AddRow() {
	PrivInsertRow({});
	PrivArrange();
	const int row = Count() - 1;
	myTable->setFocus();
	myTable->setCurrentCell(row, 0);
	myTable->editItem(myTable->item(row, 0));
}

int
EntryTable::Count() const {
	return myTable->rowCount();
}

void
EntryTable::ShowWhenEmpty(const QString& aText) {
	myTextWhenEmpty->setText(aText);
	myTextWhenEmpty->adjustSize();
}

void
EntryTable::CommitPendingInput() {
	myTable->CommitPendingInput();
}

QWidget*
EntryTable::Table() {
	return myTable;
}

bool
EntryTable::eventFilter(QObject* aObject, QEvent* aEvent) {
	if (aEvent->type() == QEvent::Resize) {
		PrivArrange();
	}
	return QWidget::eventFilter(aObject, aEvent);
}

void
EntryTable::PrivInsertRow(const QStringList& aTexts) {
	myIsFilling = true;
	const int row = Count();
	myTable->insertRow(row);
	for (int column = 0; column < myTable->columnCount(); ++column) {
		myTable->setItem(row, column, new QTableWidgetItem(aTexts.value(column)));
	}
	myIsFilling = false;
}

void
EntryTable::PrivRemoveRow(int aRow) {
	myTable->removeRow(aRow);
	PrivArrange();
	myActions.onRemove(aRow);
}

void
EntryTable::PrivMoveRow(int aFrom, int aTo) {
	myIsFilling = true;
	std::vector<QTableWidgetItem*> items;
	items.reserve(static_cast<std::size_t>(myTable->columnCount()));
	for (int column = 0; column < myTable->columnCount(); ++column) {
		items.push_back(myTable->takeItem(aFrom, column));
	}
	myTable->removeRow(aFrom);
	myTable->insertRow(aTo);
	for (int column = 0; column < myTable->columnCount(); ++column) {
		myTable->setItem(aTo, column, items.at(static_cast<std::size_t>(column)));
	}
	myTable->setCurrentCell(aTo, 0);
	myIsFilling = false;
	myActions.onMove(aFrom, aTo);
}

void
EntryTable::PrivArrange() {
	const int rows = Count();
	// Without rows, it looks like any other empty field: a header would make the text in it look
	// like a row.
	const bool showsHeader = myHasHeader && rows > 0;
	myTable->horizontalHeader()->setVisible(showsHeader);
	const int header = showsHeader ? myTable->horizontalHeader()->sizeHint().height() : 0;
	const int rowHeight = myTable->verticalHeader()->defaultSectionSize();
	const int frame = myTable->frameWidth();
	// An empty table keeps the height of one row, for the text in it.
	myTable->setFixedHeight(header + ((rows == 0 ? 1 : rows) * rowHeight) + (2 * frame));
	myTextWhenEmpty->setVisible(rows == 0);

	// The buttons belong to places, not to rows, so only the last ones come and go.
	while (static_cast<int>(myRemoveButtons.size()) < rows) {
		const int row = static_cast<int>(myRemoveButtons.size());
		auto* button = NewRemoveButton(myMargin);
		connect(button, &QToolButton::clicked, this, [this, row] { PrivRemoveRow(row); });
		QWidget* before = myTable;
		if (row > 0) {
			before = myRemoveButtons.back();
		}
		QWidget::setTabOrder(before, button);
		myRemoveButtons.push_back(button);
	}
	while (static_cast<int>(myRemoveButtons.size()) > rows) {
		// Not at once, as this can run within the click on it.
		myRemoveButtons.back()->hide();
		myRemoveButtons.back()->deleteLater();
		myRemoveButtons.pop_back();
	}
	int top = frame + header;
	for (QToolButton* button : myRemoveButtons) {
		button->setGeometry(0, top, myMargin->width(), rowHeight);
		button->show();
		top += rowHeight;
	}
}
