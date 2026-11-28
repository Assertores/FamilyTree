#pragma once

// The command factories (docs/decisions/adr_0038.md): one interface for each kind of widget,
// holding every action of that widget, so that no widget knows the fields of the document; and
// their implementations, written once as a template over the field.

#include "command.hpp"
#include "commands.hpp"
#include "person_file_document.hpp"
#include "user_questions.hpp"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>

class CommandFactory {
public:
	CommandFactory() = default;
	CommandFactory(const CommandFactory&) = delete;
	CommandFactory& operator=(const CommandFactory&) = delete;
	CommandFactory(CommandFactory&&) = delete;
	CommandFactory& operator=(CommandFactory&&) = delete;
	virtual ~CommandFactory() = default;
};

class PersonIdFactory : public CommandFactory {
public:
	virtual std::unique_ptr<Command> Set(std::optional<long long> aPersonId) = 0;
};

// The two actions of every widget with "does not exist".
class DetailFactory : public CommandFactory {
public:
	virtual std::unique_ptr<Command> Mark() = 0;
	virtual std::unique_ptr<Command> Unmark() = 0;
};

// Also of the Remarks, whose widget has the same actions as one of a single line.
class TextFactory : public DetailFactory {
public:
	virtual std::unique_ptr<Command> Enter(std::string aText) = 0;
};

class TagsFactory : public DetailFactory {
public:
	virtual std::unique_ptr<Command> Commit(std::string aText) = 0;
	virtual std::unique_ptr<Command> Change(std::size_t aIndex, std::string aText) = 0;
	virtual std::unique_ptr<Command> Remove(std::size_t aIndex) = 0;
	virtual std::unique_ptr<Command> Move(std::size_t aFrom, std::size_t aTo) = 0;
};

class ResidencesFactory : public DetailFactory {
public:
	virtual std::unique_ptr<Command> Add() = 0;
	virtual std::unique_ptr<Command> EnterName(std::size_t aIndex, std::string aText) = 0;
	virtual std::unique_ptr<Command> EnterStart(std::size_t aIndex, std::string aText) = 0;
	virtual std::unique_ptr<Command> EnterEnd(std::size_t aIndex, std::string aText) = 0;
	virtual std::unique_ptr<Command> Remove(std::size_t aIndex) = 0;
	virtual std::unique_ptr<Command> Move(std::size_t aFrom, std::size_t aTo) = 0;
};

class RecordingFactory : public CommandFactory {
public:
	virtual std::unique_ptr<Command> Choose() = 0;
	virtual std::unique_ptr<Command> Clear() = 0;
};

class PicturesFactory : public CommandFactory {
public:
	virtual std::unique_ptr<Command> Add() = 0;
	virtual std::unique_ptr<Command> Remove(std::size_t aIndex) = 0;
	virtual std::unique_ptr<Command> Move(std::size_t aFrom, std::size_t aTo) = 0;
};

// The menus, and the close button of the operating system.
class MenuFactory : public CommandFactory {
public:
	virtual std::unique_ptr<Command> New() = 0;
	virtual std::unique_ptr<Command> Open() = 0;
	virtual std::unique_ptr<Command> Save() = 0;
	virtual std::unique_ptr<Command> SaveAs() = 0;
	virtual std::unique_ptr<Command> Close() = 0;
	virtual std::unique_ptr<Command> About() = 0;
};

class PersonIdCommands : public PersonIdFactory {
public:
	std::unique_ptr<Command> Set(std::optional<long long> aPersonId) override {
		return std::make_unique<SetPersonId>(aPersonId);
	}
};

template <TextField Field>
class TextCommands : public TextFactory {
public:
	std::unique_ptr<Command> Mark() override { return std::make_unique<MarkNotExisting<Field>>(); }
	std::unique_ptr<Command> Unmark() override {
		return std::make_unique<UnmarkNotExisting<Field>>();
	}
	std::unique_ptr<Command> Enter(std::string aText) override {
		return std::make_unique<EnterText<Field>>(std::move(aText));
	}
};
using TitleCommands = TextCommands<TextField::Title>;
using TitleOfNobilityCommands = TextCommands<TextField::TitleOfNobility>;
using GenderCommands = TextCommands<TextField::Gender>;
using DateOfBirthCommands = TextCommands<TextField::DateOfBirth>;
using PlaceOfBirthCommands = TextCommands<TextField::PlaceOfBirth>;
using DateOfDeathCommands = TextCommands<TextField::DateOfDeath>;
using PlaceOfDeathCommands = TextCommands<TextField::PlaceOfDeath>;
using RemarksCommands = TextCommands<TextField::Remarks>;

template <ListField Field>
class TagsCommands : public TagsFactory {
public:
	std::unique_ptr<Command> Mark() override { return std::make_unique<MarkNotExisting<Field>>(); }
	std::unique_ptr<Command> Unmark() override {
		return std::make_unique<UnmarkNotExisting<Field>>();
	}
	std::unique_ptr<Command> Commit(std::string aText) override {
		return std::make_unique<CommitTag<Field>>(std::move(aText));
	}
	std::unique_ptr<Command> Change(std::size_t aIndex, std::string aText) override {
		return std::make_unique<ChangeTag<Field>>(aIndex, std::move(aText));
	}
	std::unique_ptr<Command> Remove(std::size_t aIndex) override {
		return std::make_unique<RemoveEntry<Field>>(aIndex);
	}
	std::unique_ptr<Command> Move(std::size_t aFrom, std::size_t aTo) override {
		return std::make_unique<MoveEntry<Field>>(aFrom, aTo);
	}
};
using FirstNamesCommands = TagsCommands<ListField::FirstNames>;
using LastNamesCommands = TagsCommands<ListField::LastNames>;
using ProfessionsCommands = TagsCommands<ListField::Professions>;

class ResidencesCommands : public ResidencesFactory {
public:
	std::unique_ptr<Command> Mark() override {
		return std::make_unique<MarkNotExisting<ListField::PlacesOfResidence>>();
	}
	std::unique_ptr<Command> Unmark() override {
		return std::make_unique<UnmarkNotExisting<ListField::PlacesOfResidence>>();
	}
	std::unique_ptr<Command> Add() override { return std::make_unique<AddResidence>(); }
	std::unique_ptr<Command> EnterName(std::size_t aIndex, std::string aText) override {
		return std::make_unique<EnterResidenceName>(aIndex, std::move(aText));
	}
	std::unique_ptr<Command> EnterStart(std::size_t aIndex, std::string aText) override {
		return std::make_unique<EnterResidenceStart>(aIndex, std::move(aText));
	}
	std::unique_ptr<Command> EnterEnd(std::size_t aIndex, std::string aText) override {
		return std::make_unique<EnterResidenceEnd>(aIndex, std::move(aText));
	}
	std::unique_ptr<Command> Remove(std::size_t aIndex) override {
		return std::make_unique<RemoveResidence>(aIndex);
	}
	std::unique_ptr<Command> Move(std::size_t aFrom, std::size_t aTo) override {
		return std::make_unique<MoveResidence>(aFrom, aTo);
	}
};

// Adds what the file commands need to the factory of a widget that makes some.
template <class TFactory>
class FileCommands : public TFactory {
public:
	FileCommands(FileActions& aActions, UserQuestions& aQuestions)
		: myActions(aActions)
		, myQuestions(aQuestions) {}
	FileCommands(const FileCommands&) = delete;
	FileCommands& operator=(const FileCommands&) = delete;
	FileCommands(FileCommands&&) = delete;
	FileCommands& operator=(FileCommands&&) = delete;
	~FileCommands() override = default;

protected:
	template <class TCommand>
	[[nodiscard]] std::unique_ptr<Command> Make() const {
		return std::make_unique<TCommand>(myActions, myQuestions);
	}

private:
	FileActions& myActions;
	UserQuestions& myQuestions;
};

class RecordingCommands : public FileCommands<RecordingFactory> {
public:
	using FileCommands::FileCommands;
	std::unique_ptr<Command> Choose() override { return Make<ChooseRecording>(); }
	std::unique_ptr<Command> Clear() override { return std::make_unique<ClearRecording>(); }
};

class PicturesCommands : public FileCommands<PicturesFactory> {
public:
	using FileCommands::FileCommands;
	std::unique_ptr<Command> Add() override { return Make<AddPicture>(); }
	std::unique_ptr<Command> Remove(std::size_t aIndex) override {
		return std::make_unique<RemovePicture>(aIndex);
	}
	std::unique_ptr<Command> Move(std::size_t aFrom, std::size_t aTo) override {
		return std::make_unique<MovePicture>(aFrom, aTo);
	}
};

class MenuCommands : public FileCommands<MenuFactory> {
public:
	using FileCommands::FileCommands;
	std::unique_ptr<Command> New() override { return Make<NewCommand>(); }
	std::unique_ptr<Command> Open() override { return Make<OpenCommand>(); }
	std::unique_ptr<Command> Save() override { return Make<SaveCommand>(); }
	std::unique_ptr<Command> SaveAs() override { return Make<SaveAsCommand>(); }
	std::unique_ptr<Command> Close() override { return Make<CloseCommand>(); }
	std::unique_ptr<Command> About() override { return Make<AboutCommand>(); }
};
