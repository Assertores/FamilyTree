#pragma once

// The × that removes an entry (docs/user_interface.md#data-entry-tool).

#include <QString>
#include <QToolButton>
#include <QWidget>
#include <Qt>

inline QToolButton*
NewRemoveButton(QWidget* aParent) {
	auto* button = new QToolButton(aParent);
	button->setText(QStringLiteral("×"));
	button->setAutoRaise(true);
	button->setFocusPolicy(Qt::StrongFocus);
	return button;
}
