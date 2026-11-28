#pragma once

// One tag: a text with a × that removes it. A double click changes the text in its place, and it
// can be dragged to another place (docs/user_interface.md#main-window).

#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPoint>
#include <QString>
#include <functional>

class QEvent;
class QMouseEvent;
class QObject;
class QPaintEvent;
class QToolButton;
class QWidget;

class Tag : public QFrame {
public:
	// Both are called with the tag itself, aOnChange once the new text is shown.
	Tag(const QString& aText,
		std::function<void(Tag*, const QString&)> aOnChange,
		std::function<void(Tag*)> aOnRemove);

	// Commits the text that is being changed, if there is one.
	void CommitPendingInput();
	// The first and the last widget in it that Tab reaches.
	[[nodiscard]] QWidget* Editor();
	[[nodiscard]] QWidget* RemoveButton();

	// The type of what is dragged.
	static QString MimeType();
	bool eventFilter(QObject* aObject, QEvent* aEvent) override;

protected:
	void paintEvent(QPaintEvent* aEvent) override;
	void mousePressEvent(QMouseEvent* aEvent) override;
	void mouseMoveEvent(QMouseEvent* aEvent) override;
	void mouseDoubleClickEvent(QMouseEvent* aEvent) override;

private:
	// Shows the text again instead of the editor.
	void PrivStopEditing();

	std::function<void(Tag*, const QString&)> myOnChange;
	QLabel* myLabel;
	QLineEdit* myEditor;
	QToolButton* myRemoveButton;
	bool myIsEditing = false;
	QPoint myPressedAt;
};
