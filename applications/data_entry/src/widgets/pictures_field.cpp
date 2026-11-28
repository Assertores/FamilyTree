#include "pictures_field.hpp"

#include "command_factories.hpp"
#include "entry_table.hpp"
#include "mediator.hpp"
#include "qt_conversions.hpp"

#include <QHBoxLayout>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <cstddef>
#include <memory>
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

PicturesField::PicturesField(Mediator& aMediator, std::unique_ptr<PicturesFactory> aFactory)
	: myMediator(aMediator)
	, myFactory(std::move(aFactory)) {
	EntryTable::Actions actions;
	actions.onAdd = [this] { PrivAdd(); };
	actions.onRemove = [this](int aRow) {
		const auto command = myFactory->Remove(PrivIndex(aRow));
		myMediator.Execute(*command);
	};
	actions.onMove = [this](int aFrom, int aTo) {
		const auto command = myFactory->Move(PrivIndex(aFrom), PrivIndex(aTo));
		myMediator.Execute(*command);
	};
	myTable = new EntryTable({QString()}, QStringLiteral("+ …"), std::move(actions));
	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins({});
	layout->addWidget(myTable);
}

void
PicturesField::Show(const std::vector<std::string>& aPictures) {
	std::vector<QStringList> rows;
	rows.reserve(aPictures.size());
	for (const std::string& picture : aPictures) {
		rows.push_back({ToQtText(picture)});
	}
	myTable->Show(rows);
}

QWidget*
PicturesField::Input() {
	return myTable->Table();
}

// The command shows the Picture itself, as it asks for the file.
void
PicturesField::PrivAdd() {
	const auto command = myFactory->Add();
	myMediator.Execute(*command);
}
