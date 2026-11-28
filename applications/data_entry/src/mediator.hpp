#pragma once

// The Mediator of the Data Entry Tool (docs/decisions/adr_0038.md): owns the Person File document
// and the windows, runs every command on the current document, and is the only part that replaces
// the document. Stub: the implementation adds the windows and their widgets.

#include "commands.hpp"
#include "person_file_document.hpp"
#include "user_questions.hpp"

#include <filesystem>
#include <functional>
#include <memory>
#include <optional>

class QWidget;

class Mediator : public FileActions {
public:
	// Built with only what differs in the tests: the user questions, and the function that ends
	// the application.
	Mediator(UserQuestions& aQuestions, std::function<void()> aEndApplication);
	~Mediator() override;
	Mediator(const Mediator&) = delete;
	Mediator& operator=(const Mediator&) = delete;
	Mediator(Mediator&&) = delete;
	Mediator& operator=(Mediator&&) = delete;

	// Runs the command on the current document.
	void Execute(Command& aCommand);

	[[nodiscard]] std::optional<std::filesystem::path> PersonFile() const override;
	void New() override;
	OpenResult Open(const std::filesystem::path& aPersonFile) override;
	void SavedTo(const std::filesystem::path& aPersonFile) override;
	void Close() override;
	void MediaChanged() override;
	void CommitPendingInput() override;

protected:
	// For the tests only, which make them public in a subclass. Everything else reaches the
	// document and the windows through commands, never past the Mediator.
	[[nodiscard]] const PersonFileDocument& Document() const;
	[[nodiscard]] QWidget& Window();

private:
	// Only ever assigned, never replaced as an object, as a running command holds a reference.
	PersonFileDocument myDocument;
	std::optional<std::filesystem::path> myPersonFile;
	// Handed to the file commands once the factories exist; unused by the stub.
	[[maybe_unused]] UserQuestions& myQuestions;
	std::function<void()> myEndApplication;
	std::unique_ptr<QWidget> myWindow;
};
