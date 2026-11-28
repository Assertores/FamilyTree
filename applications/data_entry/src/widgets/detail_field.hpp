#pragma once

// The base of the widgets that show a Detail, with its states (docs/requirements/req_0052.md): an
// empty field shows "unknown", and has a check box "does not exist" beside it; checked, the field
// is disabled and shows "does not exist".

#include "field.hpp"

#include <QCheckBox>
#include <QCoreApplication>
#include <QString>

class DetailFactory;
class Mediator;

class DetailField : public Field {
	Q_DECLARE_TR_FUNCTIONS(DetailField)

public:
	// The check box, which the main window lays out beside the field.
	[[nodiscard]] QWidget* Box() { return &myBox; }

protected:
	explicit DetailField(Mediator& aMediator);

	// The factory of the widget, which owns it.
	virtual DetailFactory& Factory() = 0;
	// Whether nothing is entered, neither committed nor pending.
	[[nodiscard]] virtual bool IsEmpty() const = 0;
	// Shows the text in grey in the empty field.
	virtual void ShowWhenEmpty(const QString& aText) = 0;

	// Shows the state of a Detail that was filled in from the document.
	void ShowMarked(bool aMarked);
	// Shows the check box only next to an empty field; its space stays reserved.
	void UpdateBox();

	[[nodiscard]] Mediator& Commands() { return myMediator; }

private:
	void PrivShowState();

	Mediator& myMediator;
	QCheckBox myBox;
};
