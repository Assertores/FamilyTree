#pragma once

// A Detail of one line, e.g. the date of birth; with suggestions, a combo box that still takes any
// text (docs/user_interface.md#main-window).

#include "command_factories.hpp"
#include "detail_field.hpp"

#include <QLineEdit>
#include <QString>
#include <QStringList>
#include <memory>
#include <optional>
#include <string>

class Mediator;
class QComboBox;
class QWidget;

class TextDetailField : public DetailField {
public:
	TextDetailField(
		Mediator& aMediator,
		std::unique_ptr<TextFactory> aFactory,
		const QStringList& aSuggestions = {});

	void Show(const std::optional<std::string>& aText);
	void CommitPendingInput() override;
	[[nodiscard]] QWidget* Input() override;

protected:
	DetailFactory& Factory() override { return *myFactory; }
	[[nodiscard]] bool IsEmpty() const override { return myLine->text().isEmpty(); }
	void ShowWhenEmpty(const QString& aText) override { myLine->setPlaceholderText(aText); }

private:
	std::unique_ptr<TextFactory> myFactory;
	// Null without suggestions.
	QComboBox* myBox = nullptr;
	// The line of the combo box, or on its own.
	QLineEdit* myLine;
	// What the line shows for the text of the document.
	QString myShown;
};
