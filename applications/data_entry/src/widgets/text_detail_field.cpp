#include "text_detail_field.hpp"

#include "command_factories.hpp"
#include "detail_field.hpp"
#include "mediator.hpp"
#include "qt_conversions.hpp"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QString>
#include <QWheelEvent>
#include <QWidget>
#include <QtContainerFwd>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace {

// Leaves the wheel to the window, so that scrolling past the box does not change its value.
class ComboBox : public QComboBox {
protected:
	void wheelEvent(QWheelEvent* aEvent) override { aEvent->ignore(); }
};

} // namespace

TextDetailField::TextDetailField(
	Mediator& aMediator,
	std::unique_ptr<TextFactory> aFactory,
	const QStringList& aSuggestions)
	: DetailField(aMediator)
	, myFactory(std::move(aFactory)) {
	if (aSuggestions.isEmpty()) {
		myLine = new QLineEdit;
	} else {
		myBox = new ComboBox;
		myBox->setEditable(true);
		myBox->setInsertPolicy(QComboBox::NoInsert);
		// Completing would change a text that only starts like a suggestion.
		myBox->setCompleter(nullptr);
		myBox->addItems(aSuggestions);
		myBox->setCurrentIndex(-1);
		myLine = myBox->lineEdit();
		connect(myBox, &QComboBox::activated, this, [this] { CommitPendingInput(); });
	}
	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins({});
	if (myBox != nullptr) {
		layout->addWidget(myBox);
	} else {
		layout->addWidget(myLine);
	}
	connect(myLine, &QLineEdit::editingFinished, this, [this] { CommitPendingInput(); });
	connect(myLine, &QLineEdit::textChanged, this, [this] { UpdateBox(); });
}

void
TextDetailField::Show(const std::optional<std::string>& aText) {
	const QString text = ToQtText(aText.value_or(std::string()));
	if (myBox != nullptr) {
		myBox->setCurrentIndex(-1);
		myBox->setEditText(text);
	} else {
		myLine->setText(text);
	}
	// As the line shows it, so that a text it shows differently does not count as changed.
	myShown = myLine->text();
	ShowMarked(aText.has_value() && aText->empty());
}

void
TextDetailField::CommitPendingInput() {
	// An unchanged text is not entered again: an empty field may stand for a value it cannot show.
	if (myLine->text() == myShown) {
		return;
	}
	myShown = myLine->text();
	const auto command = myFactory->Enter(ToText(myShown));
	Commands().Execute(*command);
}

QWidget*
TextDetailField::Input() {
	if (myBox != nullptr) {
		return myBox;
	}
	return myLine;
}
