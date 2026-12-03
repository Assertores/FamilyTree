#pragma once

// The Mediator of the Browsing Application (docs/decisions/adr_0043.md): owns the Context adapter,
// the History and the main window, runs every command, and is the only part that changes any of
// them.

#include "command.hpp"
#include "context_adapter.hpp"
#include "history.hpp"
#include "person.hpp"
#include "selection.hpp"
#include "user_questions.hpp"

#include <memory>

class MainWindow;
class QWidget;

// Privately, so that only the commands reach the Actions, not the parts of the window.
class Mediator : private Actions {
public:
	explicit Mediator(UserQuestions& aQuestions);
	~Mediator() override;
	Mediator(const Mediator&) = delete;
	Mediator& operator=(const Mediator&) = delete;
	Mediator(Mediator&&) = delete;
	Mediator& operator=(Mediator&&) = delete;

	void Execute(Command& aCommand);

protected:
	// For the tests only, which make it public in a subclass.
	[[nodiscard]] QWidget& Window();

private:
	void Select(PersonId aPerson) override;
	void Back() override;
	void Forward() override;
	void Replace(Opening aOpening) override;

	[[nodiscard]] Selection PrivSelection() const;

	// Only ever assigned, never replaced as an object, as a running command holds a reference.
	ContextAdapter myContext;
	History myHistory;
	UserQuestions& myQuestions;
	std::unique_ptr<MainWindow> myWindow;
};
