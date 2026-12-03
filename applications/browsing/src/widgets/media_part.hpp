#pragma once

// The Media of the selected Person below the Details (docs/user_interface.md#around-the-tabs,
// docs/decisions/adr_0048.md): "Listen", and their Pictures one at a time, with "Open" and "Show in
// Folder".

#include "commands.hpp"
#include "person.hpp"
#include "selection.hpp"

#include <QCoreApplication>
#include <QWidget>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

class Mediator;
class PictureView;
class QEvent;
class QFrame;
class QLabel;
class QObject;
class QPushButton;

class MediaPart : public QWidget {
	Q_DECLARE_TR_FUNCTIONS(MediaPart)

public:
	// aPlay leads to the player, which the part does not know.
	MediaPart(Mediator& aMediator, ListenCommand::Play aPlay);

	// Nothing while nobody is selected; the first Picture for another Person.
	void Show(const std::optional<SelectedPerson>& aSelected);

	// Follows the height of the part it stands in, the Details.
	bool eventFilter(QObject* aObject, QEvent* aEvent) override;

protected:
	bool event(QEvent* aEvent) override;

private:
	void PrivShowPicture();
	void PrivSwitch(bool aIsForward);
	void PrivOpen(bool aIsFolder) const;

	Mediator& myMediator;
	ListenCommand::Play myPlay;
	std::optional<PersonId> myPerson;
	std::vector<std::string> myPictures;
	std::size_t myShown = 0;
	QPushButton* myListen;
	QFrame* myBox;
	PictureView* myPicture;
	QLabel* myNumber;
};
