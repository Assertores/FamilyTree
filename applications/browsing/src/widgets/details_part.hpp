#pragma once

// The Details of the selected Person (docs/user_interface.md#main-window-1).

#include "detail.hpp"
#include "person.hpp"
#include "selection.hpp"

#include <QCoreApplication>
#include <QGroupBox>
#include <QString>
#include <optional>
#include <string>
#include <vector>

class QGridLayout;
class QLabel;
class QScrollArea;
class QWidget;

class DetailsPart : public QGroupBox {
	Q_DECLARE_TR_FUNCTIONS(DetailsPart)

public:
	DetailsPart();

	// No Details while nobody is selected.
	void Show(const std::optional<SelectedPerson>& aSelected);
	// A part that stands below the Details within their frame, while the Details scroll above it.
	void PutBelow(QWidget& aPart);

private:
	QLabel* PrivAddValue(QGridLayout& aLayout, const QString& aLabel);
	// What is shown of a given Detail; nothing for one that is not given.
	static std::optional<QString> PrivText(const Detail<std::string>& aDetail);
	static std::optional<QString> PrivText(
		const Detail<std::vector<std::string>>& aDetail,
		const QString& aSeparator);
	static std::optional<QString> PrivText(const Detail<std::vector<Residence>>& aDetail);
	static QString PrivText(const Residence& aResidence);
	static void PrivShow(QLabel& aLabel, DetailState aState, const std::optional<QString>& aText);

	QWidget* myContent;
	QScrollArea* myArea;
	QLabel* myTitle;
	QLabel* myFirstNames;
	QLabel* myTitleOfNobility;
	QLabel* myLastNames;
	QLabel* myGender;
	QLabel* myDateOfBirth;
	QLabel* myPlaceOfBirth;
	QLabel* myDateOfDeath;
	QLabel* myPlaceOfDeath;
	QLabel* myProfessions;
	QLabel* myPlacesOfResidence;
	QLabel* myRemarks;
};
