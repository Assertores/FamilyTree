#include "media_part.hpp"

#include "commands.hpp"
#include "mediator.hpp"
#include "overlay_button.hpp"
#include "person.hpp"
#include "picture_view.hpp"
#include "qt_conversions.hpp"
#include "selection.hpp"

#include <QAbstractButton>
#include <QDesktopServices>
#include <QEvent>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QObject>
#include <QPushButton>
#include <QString>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <Qt>
#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

MediaPart::MediaPart(Mediator& aMediator, ListenCommand::Play aPlay)
	: myMediator(aMediator)
	, myPlay(std::move(aPlay))
	, myListen(new QPushButton(tr("▶ Listen")))
	, myBox(new QFrame)
	, myPicture(new PictureView)
	, myNumber(new QLabel) {
	auto* open = new QPushButton(tr("Open"));
	auto* showInFolder = new QPushButton(tr("Show in Folder"));
	myNumber->setAlignment(Qt::AlignCenter);
	// Equally wide, whatever their texts are in the translation.
	const int buttonWidth = std::max(open->sizeHint().width(), showInFolder->sizeHint().width());
	open->setFixedWidth(buttonWidth);
	showInFolder->setFixedWidth(buttonWidth);
	auto* below = new QHBoxLayout;
	below->addWidget(open);
	below->addWidget(myNumber, 1);
	below->addWidget(showInFolder);
	myBox->setFrameShape(QFrame::StyledPanel);
	auto* box = new QVBoxLayout(myBox);
	box->addWidget(myPicture);
	box->addLayout(below);

	auto* layout = new QVBoxLayout(this);
	layout->setContentsMargins({});
	layout->addWidget(myListen, 0, Qt::AlignLeft);
	layout->addWidget(myBox);

	connect(myListen, &QPushButton::clicked, this, [this] {
		if (!myPerson.has_value()) {
			return;
		}
		ListenCommand command(*myPerson, myPlay);
		myMediator.Execute(command);
	});
	connect(&myPicture->Previous(), &QAbstractButton::clicked, this, [this] { PrivSwitch(false); });
	connect(&myPicture->Next(), &QAbstractButton::clicked, this, [this] { PrivSwitch(true); });
	connect(open, &QPushButton::clicked, this, [this] { PrivOpen(false); });
	connect(showInFolder, &QPushButton::clicked, this, [this] { PrivOpen(true); });
	Show(std::nullopt);
}

void
MediaPart::Show(const std::optional<SelectedPerson>& aSelected) {
	myPerson = aSelected.has_value() ? std::optional<PersonId>(aSelected->person.id) : std::nullopt;
	myPictures = aSelected.has_value() ? aSelected->pictures : std::vector<std::string>();
	myShown = 0;
	myListen->setVisible(aSelected.has_value() && aSelected->card.hasRecording);
	myBox->setVisible(!myPictures.empty());
	PrivShowPicture();
}

bool
MediaPart::eventFilter(QObject* aObject, QEvent* aEvent) {
	if (aObject == parentWidget() && aEvent->type() == QEvent::Resize) {
		myPicture->SetMaximumHeight(parentWidget()->height() / 2);
	}
	return QWidget::eventFilter(aObject, aEvent);
}

bool
MediaPart::event(QEvent* aEvent) {
	if (aEvent->type() == QEvent::ParentAboutToChange && parentWidget() != nullptr) {
		parentWidget()->removeEventFilter(this);
	}
	if (aEvent->type() == QEvent::ParentChange && parentWidget() != nullptr) {
		parentWidget()->installEventFilter(this);
		myPicture->SetMaximumHeight(parentWidget()->height() / 2);
	}
	return QWidget::event(aEvent);
}

void
MediaPart::PrivShowPicture() {
	if (myPictures.empty()) {
		return;
	}
	const QString path = ToQtText(myPictures.at(myShown));
	myPicture->Show(path, myPictures.size() > 1);
	myNumber->setText(QStringLiteral("%1 / %2").arg(myShown + 1).arg(myPictures.size()));
	myNumber->setToolTip(QFileInfo(path).fileName());
}

// Goes round, from the last Picture to the first and back.
void
MediaPart::PrivSwitch(bool aIsForward) {
	if (myPictures.empty()) {
		return;
	}
	const std::size_t count = myPictures.size();
	myShown = (myShown + (aIsForward ? 1 : count - 1)) % count;
	PrivShowPicture();
}

void
MediaPart::PrivOpen(bool aIsFolder) const {
	if (myPictures.empty()) {
		return;
	}
	const QFileInfo picture(ToQtText(myPictures.at(myShown)));
	const QString path = aIsFolder ? picture.absolutePath() : picture.filePath();
	(void)QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}
