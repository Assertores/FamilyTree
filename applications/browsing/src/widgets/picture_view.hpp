#pragma once

// One Picture of the Media part (docs/user_interface.md#around-the-tabs): read in the thread of the
// window at the size it is shown at, as wide as the view and at most as high as it is allowed to
// be, without distorting it (docs/decisions/adr_0048.md). The view sets its own height from its
// width, as the layouts around it do not pass a height for a width on. Shows a text in place of a
// file that cannot be shown. Holds "<" and ">" over the edges of the Picture.

#include <QCoreApplication>
#include <QImage>
#include <QRect>
#include <QSize>
#include <QString>
#include <QWidget>

class OverlayButton;
class QEnterEvent;
class QEvent;
class QLabel;
class QObject;
class QPaintEvent;
class QResizeEvent;

class PictureView : public QWidget {
	Q_DECLARE_TR_FUNCTIONS(PictureView)

public:
	PictureView();

	// aCanSwitch: whether "<" and ">" are offered.
	void Show(const QString& aPath, bool aCanSwitch);
	void SetMaximumHeight(int aHeight);

	// As it is shown; null if the file cannot be shown.
	[[nodiscard]] const QImage& Image() const;
	[[nodiscard]] OverlayButton& Previous();
	[[nodiscard]] OverlayButton& Next();

	[[nodiscard]] QSize sizeHint() const override;
	[[nodiscard]] QSize minimumSizeHint() const override;

	bool eventFilter(QObject* aObject, QEvent* aEvent) override;

protected:
	void paintEvent(QPaintEvent* aEvent) override;
	void resizeEvent(QResizeEvent* aEvent) override;
	void enterEvent(QEnterEvent* aEvent) override;
	void leaveEvent(QEvent* aEvent) override;

private:
	// Where the Picture is drawn; all of the view for a file that cannot be shown.
	[[nodiscard]] QRect PrivPlace() const;
	[[nodiscard]] int PrivHeightFor(int aWidth) const;
	void PrivFitHeight();
	void PrivRead();
	void PrivFail();
	void PrivPlaceButtons();
	void PrivReveal();

	QString myPath;
	// Of the file, turned as its data says; empty if it cannot be shown.
	QSize myNaturalSize;
	bool myIsTurned = false;
	QImage myImage;
	int myMaximumHeight = QWIDGETSIZE_MAX;
	bool myIsMouseOver = false;
	QLabel* myFailure;
	OverlayButton* myPrevious;
	OverlayButton* myNext;
};
