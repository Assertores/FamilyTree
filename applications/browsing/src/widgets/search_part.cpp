#include "search_part.hpp"

#include "card.hpp"
#include "card_content.hpp"
#include "commands.hpp"
#include "detail.hpp"
#include "mediator.hpp"
#include "must_match.hpp"
#include "person.hpp"
#include "qt_conversions.hpp"
#include "qt_indexes.hpp"
#include "selection.hpp"
#include "tag_field.hpp"

#include <QAbstractButton>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>
#include <Qt>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

// An empty field is ignored, like an unknown Detail.
Detail<std::string>
PrivDetail(const QLineEdit& aField) {
	if (aField.text().isEmpty()) {
		return {};
	}
	return Detail<std::string>::Given(ToText(aField.text()));
}

Detail<std::vector<std::string>>
PrivDetail(const TagField& aField) {
	std::vector<std::string> texts = aField.Texts();
	if (texts.empty()) {
		return {};
	}
	return Detail<std::vector<std::string>>::Given(std::move(texts));
}

// A scroll area that looks like a part of the window.
QScrollArea*
PrivNewScrollArea() {
	auto* area = new QScrollArea;
	area->setWidgetResizable(true);
	area->setFrameShape(QFrame::NoFrame);
	area->setFocusPolicy(Qt::NoFocus);
	// Some styles give a tab another background than the window.
	area->viewport()->setAutoFillBackground(false);
	return area;
}

// Deletes the content before.
void
PrivSetContent(QScrollArea& aArea, QWidget* aContent) {
	aArea.setWidget(aContent);
	// The area turned it on.
	aContent->setAutoFillBackground(false);
}

} // namespace

SearchPart::SearchPart(Mediator& aMediator)
	: myMediator(aMediator) {
	auto* layout = new QHBoxLayout(this);
	layout->addWidget(PrivNewForm(), 1);
	layout->addWidget(PrivNewList(), 1);
	setFocusProxy(myTitle);
	PrivUpdateEntryCount();
}

void
SearchPart::Clear() {
	for (QLineEdit* field : PrivTexts()) {
		field->clear();
	}
	for (TagField* field : PrivTags()) {
		field->Clear();
	}
	// Where the first field is.
	myFormArea->verticalScrollBar()->setValue(0);
	PrivShowCards({});
	myCount->clear();
}

void
SearchPart::ShowSelected(const Selection& aSelection) {
	mySelected.reset();
	if (aSelection.selected.has_value()) {
		mySelected = aSelection.selected->person.id;
	}
	for (Card* card : myCards) {
		card->Highlight(card->ShownPerson() == mySelected);
	}
}

QWidget*
SearchPart::PrivNewForm() {
	auto* form = new QWidget;
	auto* layout = new QGridLayout(form);
	layout->setColumnStretch(1, 1);
	myTitle = PrivAddText(*layout, tr("Title:"));
	myFirstNames = PrivAddTags(*layout, tr("First Names:"));
	myTitleOfNobility = PrivAddText(*layout, tr("Title of Nobility:"));
	myLastNames = PrivAddTags(*layout, tr("Last Names:"));
	myGender = PrivAddText(*layout, tr("Gender:"));
	myDateOfBirth = PrivAddText(*layout, tr("Date of Birth:"));
	myPlaceOfBirth = PrivAddText(*layout, tr("Place of Birth:"));
	myDateOfDeath = PrivAddText(*layout, tr("Date of Death:"));
	myPlaceOfDeath = PrivAddText(*layout, tr("Place of Death:"));
	myProfessions = PrivAddTags(*layout, tr("Professions:"));
	myPlacesOfResidence = PrivAddTags(*layout, tr("Places of Residence:"));
	myRemarks = PrivAddText(*layout, tr("Remarks:"));

	myMustMatch = new MustMatch(tr("Must Match:"));
	mySearchButton = new QPushButton(tr("Search"));
	connect(mySearchButton, &QPushButton::clicked, this, [this] { PrivSearch(); });
	const int row = layout->rowCount();
	layout->addWidget(myMustMatch, row, 0, 1, 2);
	layout->addWidget(mySearchButton, row + 1, 1, Qt::AlignRight);
	layout->setRowStretch(row + 2, 1);
	myFormArea = PrivNewScrollArea();
	PrivSetContent(*myFormArea, form);
	return myFormArea;
}

QWidget*
SearchPart::PrivNewList() {
	myCount = new QLabel;
	myListArea = PrivNewScrollArea();
	auto* list = new QWidget;
	auto* layout = new QVBoxLayout(list);
	layout->setContentsMargins({});
	layout->addWidget(myCount);
	layout->addWidget(myListArea, 1);
	return list;
}

QLineEdit*
SearchPart::PrivAddText(QGridLayout& aLayout, const QString& aLabel) {
	const int row = aLayout.rowCount();
	auto* field = new QLineEdit;
	auto* label = new QLabel(aLabel);
	label->setBuddy(field);
	aLayout.addWidget(label, row, 0);
	aLayout.addWidget(field, row, 1);
	connect(field, &QLineEdit::textChanged, this, [this] { PrivUpdateEntryCount(); });
	connect(field, &QLineEdit::returnPressed, this, [this] { PrivSearch(); });
	return field;
}

TagField*
SearchPart::PrivAddTags(QGridLayout& aLayout, const QString& aLabel) {
	const int row = aLayout.rowCount();
	auto* field = new TagField({[this] { PrivUpdateEntryCount(); }, [this] { PrivSearch(); }});
	auto* label = new QLabel(aLabel);
	label->setBuddy(field->Input());
	// Beside the first line of a higher field, which is as high as a field of one line.
	label->setMinimumHeight(myTitle->sizeHint().height());
	aLayout.addWidget(label, row, 0, Qt::AlignTop);
	aLayout.addWidget(field, row, 1);
	return field;
}

std::vector<QLineEdit*>
SearchPart::PrivTexts() const {
	return {
		myTitle,
		myTitleOfNobility,
		myGender,
		myDateOfBirth,
		myPlaceOfBirth,
		myDateOfDeath,
		myPlaceOfDeath,
		myRemarks,
	};
}

std::vector<TagField*>
SearchPart::PrivTags() const {
	return {myFirstNames, myLastNames, myProfessions, myPlacesOfResidence};
}

void
SearchPart::PrivUpdateEntryCount() {
	std::size_t count = 0;
	for (const QLineEdit* field : PrivTexts()) {
		count += field->text().isEmpty() ? 0 : 1;
	}
	for (const TagField* field : PrivTags()) {
		count += field->Texts().size();
	}
	myMustMatch->SetEntryCount(count);
}

void
SearchPart::PrivSearch() {
	for (TagField* field : PrivTags()) {
		field->CommitPendingInput();
	}
	SearchCommand command(
		PrivPrototype(),
		myMustMatch->Minimum(),
		[this](const std::vector<CardContent>& aFound) { PrivShowFound(aFound); });
	myMediator.Execute(command);
}

Person
SearchPart::PrivPrototype() const {
	Person prototype;
	prototype.title = PrivDetail(*myTitle);
	prototype.firstNames = PrivDetail(*myFirstNames);
	prototype.titleOfNobility = PrivDetail(*myTitleOfNobility);
	prototype.lastNames = PrivDetail(*myLastNames);
	prototype.gender = PrivDetail(*myGender);
	prototype.dateOfBirth = PrivDetail(*myDateOfBirth);
	prototype.placeOfBirth = PrivDetail(*myPlaceOfBirth);
	prototype.dateOfDeath = PrivDetail(*myDateOfDeath);
	prototype.placeOfDeath = PrivDetail(*myPlaceOfDeath);
	prototype.professions = PrivDetail(*myProfessions);
	std::vector<Residence> residences;
	for (const std::string& name : myPlacesOfResidence->Texts()) {
		residences.push_back({name, "", ""});
	}
	if (!residences.empty()) {
		prototype.placesOfResidence = Detail<std::vector<Residence>>::Given(std::move(residences));
	}
	if (!myRemarks->text().isEmpty()) {
		prototype.remarks = Detail<std::vector<std::string>>::Given({ToText(myRemarks->text())});
	}
	return prototype;
}

void
SearchPart::PrivShowFound(const std::vector<CardContent>& aFound) {
	myCount->setText(tr("%n person(s) found", nullptr, ToQtCount(aFound.size())));
	PrivShowCards(aFound);
}

void
SearchPart::PrivShowCards(const std::vector<CardContent>& aContents) {
	myCards.clear();
	// All at once, as adding several thousand cards to a window one by one takes seconds.
	auto* list = new QWidget;
	auto* layout = new QVBoxLayout(list);
	layout->setContentsMargins({});
	for (const CardContent& content : aContents) {
		auto* card = new Card(content, list);
		card->Highlight(content.person == mySelected);
		const PersonId person = content.person;
		connect(card, &QAbstractButton::clicked, this, [this, person] {
			SelectCommand command(person);
			myMediator.Execute(command);
		});
		layout->addWidget(card);
		myCards.push_back(card);
	}
	// Keeps the cards at the top.
	layout->addStretch(1);
	PrivSetContent(*myListArea, list);
	// Tab goes on from the search to the cards.
	QWidget* before = mySearchButton;
	for (Card* card : myCards) {
		QWidget::setTabOrder(before, card);
		before = card;
	}
}
