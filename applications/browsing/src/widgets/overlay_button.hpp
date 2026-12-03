#pragma once

// "<" or ">" over a Picture (docs/user_interface.md#around-the-tabs): Qt and Tab see it all along,
// but it draws itself only while it is revealed, so that it does not hide the Picture.

#include <QAbstractButton>
#include <QSize>
#include <QString>

class QPaintEvent;
class QWidget;

class OverlayButton : public QAbstractButton {
public:
	OverlayButton(const QString& aSign, QWidget* aParent);

	void Reveal(bool aIsRevealed);
	[[nodiscard]] bool IsRevealed() const;

	[[nodiscard]] QSize sizeHint() const override;

protected:
	void paintEvent(QPaintEvent* aEvent) override;

private:
	bool myIsRevealed = false;
};
