#pragma once

// The Places of Residence, a table with a column for each of their parts
// (docs/user_interface.md#main-window).

#include "command_factories.hpp"
#include "detail_field.hpp"

#include <QCoreApplication>
#include <QString>
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class EntryTable;
class Mediator;
class QWidget;

class ResidencesField : public DetailField {
	Q_DECLARE_TR_FUNCTIONS(ResidencesField)

public:
	// The place, its start and its end.
	using Row = std::array<std::string, 3>;

	ResidencesField(Mediator& aMediator, std::unique_ptr<ResidencesFactory> aFactory);

	void Show(const std::optional<std::vector<Row>>& aRows);
	void CommitPendingInput() override;
	[[nodiscard]] QWidget* Input() override;

protected:
	DetailFactory& Factory() override { return *myFactory; }
	[[nodiscard]] bool IsEmpty() const override;
	void ShowWhenEmpty(const QString& aText) override;

private:
	void PrivAdd();
	void PrivChange(int aRow, int aColumn, const QString& aText);

	std::unique_ptr<ResidencesFactory> myFactory;
	EntryTable* myTable;
};
