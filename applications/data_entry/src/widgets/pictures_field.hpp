#pragma once

// The references to the Pictures (docs/user_interface.md#main-window).

#include "command_factories.hpp"
#include "field.hpp"

#include <memory>
#include <string>
#include <vector>

class EntryTable;
class Mediator;
class QWidget;

class PicturesField : public Field {
public:
	PicturesField(Mediator& aMediator, std::unique_ptr<PicturesFactory> aFactory);

	void Show(const std::vector<std::string>& aPictures);
	// Every action is a command at once.
	void CommitPendingInput() override {}
	[[nodiscard]] QWidget* Input() override;

private:
	void PrivAdd();

	Mediator& myMediator;
	std::unique_ptr<PicturesFactory> myFactory;
	EntryTable* myTable;
};
