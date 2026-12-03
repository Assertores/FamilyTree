#include "mediator.hpp"

#include "card_content.hpp"
#include "command.hpp"
#include "context_adapter.hpp"
#include "history.hpp"
#include "main_window.hpp"
#include "person.hpp"
#include "relations_layout.hpp"
#include "selection.hpp"
#include "user_questions.hpp"

#include <QWidget>
#include <memory>
#include <optional>
#include <set>
#include <utility>

Mediator::Mediator(UserQuestions& aQuestions)
	: myQuestions(aQuestions)
	, myWindow(std::make_unique<MainWindow>(*this)) {
	myWindow->show();
}

Mediator::~Mediator() = default;

void
Mediator::Execute(Command& aCommand) {
	aCommand.Execute(myContext, *this, myQuestions);
}

QWidget&
Mediator::Window() {
	return *myWindow;
}

void
Mediator::Select(PersonId aPerson) {
	if (myHistory.Selected() == aPerson) {
		return;
	}
	myHistory.Select(aPerson);
	myWindow->Show(PrivSelection());
}

void
Mediator::Back() {
	if (!myHistory.CanGoBack()) {
		return;
	}
	myHistory.Back();
	myWindow->Show(PrivSelection());
}

void
Mediator::Forward() {
	if (!myHistory.CanGoForward()) {
		return;
	}
	myHistory.Forward();
	myWindow->Show(PrivSelection());
}

void
Mediator::Replace(Opening aOpening) {
	myContext = std::move(aOpening.context);
	myHistory = History();
	myWindow->ShowDataFolder(aOpening.reports);
	myWindow->Show(PrivSelection());
}

Selection
Mediator::PrivSelection() const {
	Selection selection;
	selection.canGoBack = myHistory.CanGoBack();
	selection.canGoForward = myHistory.CanGoForward();
	const std::optional<PersonId> selected = myHistory.Selected();
	if (!selected.has_value()) {
		return selection;
	}
	const std::optional<Person> person = myContext.FindPerson(*selected);
	if (!person.has_value()) {
		return selection;
	}
	SelectedPerson shown;
	shown.person = *person;
	shown.card = MakeCardContent(*person, myContext.RecordingPath(*selected).has_value());
	shown.relations = myContext.RelationsOf(*selected);
	shown.pictures = myContext.PicturePaths(*selected);
	std::set<PersonId> others;
	for (const Relation& relation : shown.relations) {
		others.insert(OtherPerson(*selected, relation));
	}
	for (const PersonId other : others) {
		const std::optional<Person> relative = myContext.FindPerson(other);
		if (relative.has_value()) {
			shown.relatives.push_back(
				MakeCardContent(*relative, myContext.RecordingPath(other).has_value()));
		}
	}
	selection.selected = std::move(shown);
	return selection;
}
