#include "detail_field.hpp"

#include "command_factories.hpp"
#include "mediator.hpp"

#include <QCheckBox>
#include <QSizePolicy>

DetailField::DetailField(Mediator& aMediator)
	: myMediator(aMediator)
	, myBox(tr("does not exist")) {
	QSizePolicy policy = myBox.sizePolicy();
	policy.setRetainSizeWhenHidden(true);
	myBox.setSizePolicy(policy);
	// Only a click of the user, not the state shown for an opened Person File.
	connect(&myBox, &QCheckBox::clicked, this, [this](bool aMarked) {
		const auto command = aMarked ? Factory().Mark() : Factory().Unmark();
		myMediator.Execute(*command);
		PrivShowState();
	});
}

void
DetailField::ShowMarked(bool aMarked) {
	myBox.setChecked(aMarked);
	PrivShowState();
	UpdateBox();
}

void
DetailField::UpdateBox() {
	myBox.setVisible(IsEmpty());
}

void
DetailField::PrivShowState() {
	const bool marked = myBox.isChecked();
	setEnabled(!marked);
	ShowWhenEmpty(marked ? tr("does not exist") : tr("unknown"));
}
