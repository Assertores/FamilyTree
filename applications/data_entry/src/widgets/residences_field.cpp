#include "residences_field.hpp"

#include "command.hpp"
#include "command_factories.hpp"
#include "detail_field.hpp"
#include "entry_table.hpp"
#include "mediator.hpp"
#include "qt_conversions.hpp"

#include <QHBoxLayout>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

// A row of the table as an index of the list. Safe, as a row that exists is never negative.
std::size_t
PrivIndex(int aRow) {
	return static_cast<std::size_t>(aRow);
}

} // namespace

ResidencesField::ResidencesField(Mediator& aMediator, std::unique_ptr<ResidencesFactory> aFactory)
	: DetailField(aMediator)
	, myFactory(std::move(aFactory)) {
	EntryTable::Actions actions;
	actions.onAdd = [this] { PrivAdd(); };
	actions.onRemove = [this](int aRow) {
		UpdateBox();
		const auto command = myFactory->Remove(PrivIndex(aRow));
		Commands().Execute(*command);
	};
	actions.onMove = [this](int aFrom, int aTo) {
		const auto command = myFactory->Move(PrivIndex(aFrom), PrivIndex(aTo));
		Commands().Execute(*command);
	};
	actions.onChange = [this](int aRow, int aColumn, const QString& aText) {
		PrivChange(aRow, aColumn, aText);
	};
	myTable = new EntryTable(
		{tr("Place"), tr("From"), tr("To")},
		QStringLiteral("+"),
		std::move(actions));
	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins({});
	layout->addWidget(myTable);
}

void
ResidencesField::Show(const std::optional<std::vector<Row>>& aRows) {
	std::vector<QStringList> rows;
	for (const Row& row : aRows.value_or(std::vector<Row>())) {
		QStringList texts;
		for (const std::string& part : row) {
			texts.append(ToQtText(part));
		}
		rows.push_back(texts);
	}
	myTable->Show(rows);
	ShowMarked(aRows.has_value() && aRows->empty());
}

void
ResidencesField::CommitPendingInput() {
	myTable->CommitPendingInput();
}

QWidget*
ResidencesField::Input() {
	return myTable->Table();
}

bool
ResidencesField::IsEmpty() const {
	return myTable->Count() == 0;
}

void
ResidencesField::ShowWhenEmpty(const QString& aText) {
	myTable->ShowWhenEmpty(aText);
}

void
ResidencesField::PrivAdd() {
	const auto command = myFactory->Add();
	Commands().Execute(*command);
	myTable->AddRow();
	UpdateBox();
}

void
ResidencesField::PrivChange(int aRow, int aColumn, const QString& aText) {
	const std::size_t index = PrivIndex(aRow);
	const std::string text = ToText(aText);
	// The columns in the order of their titles.
	std::unique_ptr<Command> command;
	if (aColumn == 0) {
		command = myFactory->EnterName(index, text);
	} else if (aColumn == 1) {
		command = myFactory->EnterStart(index, text);
	} else {
		command = myFactory->EnterEnd(index, text);
	}
	Commands().Execute(*command);
}
