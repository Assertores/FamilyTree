#pragma once

// The Remarks, a text of several lines that wraps long ones (docs/user_interface.md#main-window).

#include "command_factories.hpp"
#include "detail_field.hpp"

#include <QPlainTextEdit>
#include <QString>
#include <memory>
#include <optional>
#include <string>

class Mediator;
class QWidget;

class RemarksField : public DetailField {
public:
	RemarksField(Mediator& aMediator, std::unique_ptr<TextFactory> aFactory);

	void Show(const std::optional<std::string>& aText);
	void CommitPendingInput() override;
	[[nodiscard]] QWidget* Input() override { return myEditor; }

protected:
	DetailFactory& Factory() override { return *myFactory; }
	[[nodiscard]] bool IsEmpty() const override;
	void ShowWhenEmpty(const QString& aText) override { myEditor->setPlaceholderText(aText); }

private:
	std::unique_ptr<TextFactory> myFactory;
	QPlainTextEdit* myEditor;
	// What the editor shows for the text of the document.
	QString myShown;
};
