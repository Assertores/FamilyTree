#include "navigation_part.hpp"

#include "card_content.hpp"
#include "commands.hpp"
#include "mediator.hpp"
#include "selection.hpp"

#include <QFont>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QObject>
#include <QShortcut>
#include <QString>
#include <QToolButton>
#include <QWidget>
#include <Qt>

namespace {

QToolButton*
PrivNewButton(Qt::ArrowType aArrow, const QString& aName, const QKeySequence& aShortcut) {
	auto* button = new QToolButton;
	button->setArrowType(aArrow);
	button->setAutoRaise(true);
	button->setFocusPolicy(Qt::StrongFocus);
	button->setAccessibleName(aName);
	button->setToolTip(
		QStringLiteral("%1 (%2)").arg(aName, aShortcut.toString(QKeySequence::NativeText)));
	// Not the shortcut of the button itself, which would show the button pressed for a moment
	// first.
	const auto* shortcut = new QShortcut(aShortcut, button);
	QObject::connect(shortcut, &QShortcut::activated, button, &QToolButton::click);
	return button;
}

} // namespace

NavigationPart::NavigationPart(Mediator& aMediator)
	: myBack(PrivNewButton(Qt::LeftArrow, tr("Back"), QKeySequence(Qt::ALT | Qt::Key_Left)))
	, myForward(PrivNewButton(Qt::RightArrow, tr("Forward"), QKeySequence(Qt::ALT | Qt::Key_Right)))
	, myName(new QLabel) {
	QFont font = myName->font();
	font.setBold(true);
	myName->setFont(font);
	myName->setTextFormat(Qt::PlainText);
	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins({});
	layout->addWidget(myBack);
	layout->addWidget(myForward);
	layout->addWidget(myName, 1);
	connect(myBack, &QToolButton::clicked, this, [&aMediator] {
		BackCommand command;
		aMediator.Execute(command);
	});
	connect(myForward, &QToolButton::clicked, this, [&aMediator] {
		ForwardCommand command;
		aMediator.Execute(command);
	});
}

void
NavigationPart::Show(const Selection& aSelection) {
	myBack->setEnabled(aSelection.canGoBack);
	myForward->setEnabled(aSelection.canGoForward);
	myName->setText(
		aSelection.selected.has_value() ? CardTexts::Name(aSelection.selected->card) : QString());
}
