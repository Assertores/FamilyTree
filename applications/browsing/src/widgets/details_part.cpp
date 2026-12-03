#include "details_part.hpp"

#include "detail.hpp"
#include "person.hpp"
#include "qt_conversions.hpp"
#include "selection.hpp"

#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPalette>
#include <QScrollArea>
#include <QScrollBar>
#include <QSizePolicy>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>
#include <Qt>
#include <QtContainerFwd>
#include <optional>
#include <string>
#include <vector>

namespace {

QString
PrivListSeparator() {
	return QStringLiteral(", ");
}

QString
PrivLineSeparator() {
	return QStringLiteral("\n");
}

} // namespace

DetailsPart::DetailsPart()
	: QGroupBox(tr("Details"))
	, myContent(new QWidget)
	, myArea(new QScrollArea) {
	auto* layout = new QGridLayout(myContent);
	layout->setColumnStretch(1, 1);
	myTitle = PrivAddValue(*layout, tr("Title:"));
	myFirstNames = PrivAddValue(*layout, tr("First Names:"));
	myTitleOfNobility = PrivAddValue(*layout, tr("Title of Nobility:"));
	myLastNames = PrivAddValue(*layout, tr("Last Names:"));
	myGender = PrivAddValue(*layout, tr("Gender:"));
	myDateOfBirth = PrivAddValue(*layout, tr("Date of Birth:"));
	myPlaceOfBirth = PrivAddValue(*layout, tr("Place of Birth:"));
	myDateOfDeath = PrivAddValue(*layout, tr("Date of Death:"));
	myPlaceOfDeath = PrivAddValue(*layout, tr("Place of Death:"));
	myProfessions = PrivAddValue(*layout, tr("Professions:"));
	myPlacesOfResidence = PrivAddValue(*layout, tr("Places of Residence:"));
	myRemarks = PrivAddValue(*layout, tr("Remarks:"));
	layout->setRowStretch(layout->rowCount(), 1);

	myArea->setWidgetResizable(true);
	myArea->setFrameShape(QFrame::NoFrame);
	myArea->setWidget(myContent);
	auto* around = new QVBoxLayout(this);
	around->setContentsMargins({});
	around->addWidget(myArea);
	myContent->hide();
}

void
DetailsPart::Show(const std::optional<SelectedPerson>& aSelected) {
	myContent->setVisible(aSelected.has_value());
	if (!aSelected.has_value()) {
		return;
	}
	// Another Person than before.
	myArea->verticalScrollBar()->setValue(0);
	const Person& person = aSelected->person;
	const auto showText = [](QLabel& aLabel, const Detail<std::string>& aDetail) {
		PrivShow(aLabel, aDetail.State(), PrivText(aDetail));
	};
	const auto showList = [](QLabel& aLabel, const Detail<std::vector<std::string>>& aDetail) {
		PrivShow(aLabel, aDetail.State(), PrivText(aDetail, PrivListSeparator()));
	};
	showText(*myTitle, person.title);
	showList(*myFirstNames, person.firstNames);
	showText(*myTitleOfNobility, person.titleOfNobility);
	showList(*myLastNames, person.lastNames);
	showText(*myGender, person.gender);
	showText(*myDateOfBirth, person.dateOfBirth);
	showText(*myPlaceOfBirth, person.placeOfBirth);
	showText(*myDateOfDeath, person.dateOfDeath);
	showText(*myPlaceOfDeath, person.placeOfDeath);
	showList(*myProfessions, person.professions);
	PrivShow(
		*myPlacesOfResidence,
		person.placesOfResidence.State(),
		PrivText(person.placesOfResidence));
	PrivShow(*myRemarks, person.remarks.State(), PrivText(person.remarks, PrivLineSeparator()));
}

void
DetailsPart::PutBelow(QWidget& aPart) {
	layout()->addWidget(&aPart);
}

QLabel*
DetailsPart::PrivAddValue(QGridLayout& aLayout, const QString& aLabel) {
	const int row = aLayout.rowCount();
	auto* value = new QLabel;
	// Details are never formatted, e.g. one that looks like HTML.
	value->setTextFormat(Qt::PlainText);
	value->setWordWrap(true);
	value->setTextInteractionFlags(Qt::TextSelectableByMouse);
	// A long word is cut off instead of making the Details wider.
	value->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	aLayout.addWidget(new QLabel(aLabel), row, 0, Qt::AlignTop);
	aLayout.addWidget(value, row, 1, Qt::AlignTop);
	return value;
}

std::optional<QString>
DetailsPart::PrivText(const Detail<std::string>& aDetail) {
	if (aDetail.State() != DetailState::Given) {
		return std::nullopt;
	}
	return ToQtText(aDetail.Get());
}

std::optional<QString>
DetailsPart::PrivText(const Detail<std::vector<std::string>>& aDetail, const QString& aSeparator) {
	if (aDetail.State() != DetailState::Given) {
		return std::nullopt;
	}
	return ToQtText(aDetail.Get(), aSeparator);
}

std::optional<QString>
DetailsPart::PrivText(const Detail<std::vector<Residence>>& aDetail) {
	if (aDetail.State() != DetailState::Given) {
		return std::nullopt;
	}
	QStringList lines;
	for (const Residence& residence : aDetail.Get()) {
		lines.append(PrivText(residence));
	}
	return lines.join(PrivLineSeparator());
}

QString
DetailsPart::PrivText(const Residence& aResidence) {
	const QString start = ToQtText(aResidence.startDate);
	const QString end = ToQtText(aResidence.endDate);
	QString dates = start;
	if (!end.isEmpty()) {
		// Both at once, so that a "%2" in a date is not replaced.
		dates = start.isEmpty() ? tr("to %1").arg(end) : tr("%1 to %2").arg(start, end);
	}
	QStringList parts{ToQtText(aResidence.name), dates};
	parts.removeAll(QString());
	return parts.join(PrivListSeparator());
}

void
DetailsPart::PrivShow(QLabel& aLabel, DetailState aState, const std::optional<QString>& aText) {
	const bool isGiven = aState == DetailState::Given;
	QFont font = aLabel.font();
	font.setItalic(!isGiven);
	aLabel.setFont(font);
	aLabel.setForegroundRole(isGiven ? QPalette::WindowText : QPalette::PlaceholderText);
	switch (aState) {
	case DetailState::Unknown:
		aLabel.setText(tr("unknown"));
		return;
	case DetailState::KnownNotToExist:
		aLabel.setText(tr("does not exist"));
		return;
	case DetailState::Given:
		aLabel.setText(aText.value_or(QString()));
		return;
	}
}
