#include "picture_view.hpp"

#include "overlay_button.hpp"

#include <QEnterEvent>
#include <QEvent>
#include <QFileInfo>
#include <QImage>
#include <QImageIOHandler>
#include <QImageReader>
#include <QLabel>
#include <QObject>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QPoint>
#include <QRect>
#include <QResizeEvent>
#include <QSize>
#include <QSizePolicy>
#include <QString>
#include <QWidget>
#include <Qt>
#include <algorithm>

namespace {

// Before a size is known, and for a file that cannot be shown, in lines of text.
constexpr int theTextLines = 5;
constexpr int theButtonWidth = 32;

} // namespace

PictureView::PictureView()
	: myFailure(new QLabel(tr("The picture could not be shown."), this))
	, myPrevious(new OverlayButton(QStringLiteral("<"), this))
	, myNext(new OverlayButton(QStringLiteral(">"), this)) {
	setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	myFailure->setAlignment(Qt::AlignCenter);
	myFailure->setWordWrap(true);
	myFailure->setForegroundRole(QPalette::PlaceholderText);
	myFailure->hide();
	myPrevious->setToolTip(tr("Previous picture"));
	myNext->setToolTip(tr("Next picture"));
	for (OverlayButton* button : {myPrevious, myNext}) {
		button->installEventFilter(this);
	}
}

void
PictureView::Show(const QString& aPath, bool aCanSwitch) {
	myPath = aPath;
	myImage = QImage();
	myNaturalSize = QSize();
	myIsTurned = false;
	setToolTip(QFileInfo(aPath).fileName());
	QImageReader reader(aPath);
	reader.setAutoTransform(true);
	const QSize size = reader.size();
	if (!size.isValid() || size.isEmpty()) {
		PrivFail();
	} else {
		// The size is that of the file before it is turned.
		myIsTurned = reader.transformation().testFlag(QImageIOHandler::TransformationRotate90);
		myNaturalSize = myIsTurned ? size.transposed() : size;
		myFailure->hide();
	}
	myPrevious->setVisible(aCanSwitch);
	myNext->setVisible(aCanSwitch);
	PrivFitHeight();
	PrivRead();
	PrivPlaceButtons();
	update();
}

void
PictureView::SetMaximumHeight(int aHeight) {
	if (myMaximumHeight != aHeight) {
		myMaximumHeight = aHeight;
		PrivFitHeight();
	}
}

const QImage&
PictureView::Image() const {
	return myImage;
}

OverlayButton&
PictureView::Previous() {
	return *myPrevious;
}

OverlayButton&
PictureView::Next() {
	return *myNext;
}

int
PictureView::PrivHeightFor(int aWidth) const {
	if (myNaturalSize.isEmpty()) {
		return std::min(theTextLines * fontMetrics().lineSpacing(), myMaximumHeight);
	}
	const int height = static_cast<int>(
		static_cast<long long>(aWidth) * myNaturalSize.height() / myNaturalSize.width());
	return std::max(1, std::min(height, myMaximumHeight));
}

QSize
PictureView::sizeHint() const {
	return {2 * theButtonWidth, PrivHeightFor(width())};
}

QSize
PictureView::minimumSizeHint() const {
	return {2 * theButtonWidth, 1};
}

bool
PictureView::eventFilter(QObject* aObject, QEvent* aEvent) {
	if (aEvent->type() == QEvent::FocusIn || aEvent->type() == QEvent::FocusOut) {
		PrivReveal();
	}
	return QWidget::eventFilter(aObject, aEvent);
}

void
PictureView::paintEvent(QPaintEvent* /*aEvent*/) {
	if (myImage.isNull()) {
		return;
	}
	QPainter painter(this);
	painter.drawImage(PrivPlace().topLeft(), myImage);
}

void
PictureView::resizeEvent(QResizeEvent* aEvent) {
	QWidget::resizeEvent(aEvent);
	PrivFitHeight();
	PrivRead();
	PrivPlaceButtons();
}

void
PictureView::enterEvent(QEnterEvent* aEvent) {
	QWidget::enterEvent(aEvent);
	myIsMouseOver = true;
	PrivReveal();
}

void
PictureView::leaveEvent(QEvent* aEvent) {
	QWidget::leaveEvent(aEvent);
	myIsMouseOver = false;
	PrivReveal();
}

QRect
PictureView::PrivPlace() const {
	if (myNaturalSize.isEmpty()) {
		return rect();
	}
	QRect place(QPoint(), myNaturalSize.scaled(size(), Qt::KeepAspectRatio));
	place.moveCenter(rect().center());
	return place;
}

// Reads the file again whenever the size it is shown at changes, scaled while it is read.
void
PictureView::PrivRead() {
	if (myNaturalSize.isEmpty()) {
		return;
	}
	const QSize shown = PrivPlace().size();
	if (shown.isEmpty() || myImage.size() == shown) {
		return;
	}
	QImageReader reader(myPath);
	reader.setAutoTransform(true);
	// Scaled before it is turned.
	reader.setScaledSize(myIsTurned ? shown.transposed() : shown);
	myImage = reader.read();
	if (myImage.isNull()) {
		PrivFail();
	}
	update();
}

void
PictureView::PrivFail() {
	myNaturalSize = QSize();
	myImage = QImage();
	myFailure->show();
	PrivFitHeight();
}

// Ends, as the height depends on the width only.
void
PictureView::PrivFitHeight() {
	const int height = PrivHeightFor(width());
	if (minimumHeight() != height || maximumHeight() != height) {
		setFixedHeight(height);
	}
}

void
PictureView::PrivPlaceButtons() {
	const QRect place = PrivPlace();
	myFailure->setGeometry(rect().adjusted(theButtonWidth, 0, -theButtonWidth, 0));
	myPrevious->setGeometry(place.left(), place.top(), theButtonWidth, place.height());
	myNext->setGeometry(
		place.right() - theButtonWidth + 1,
		place.top(),
		theButtonWidth,
		place.height());
}

void
PictureView::PrivReveal() {
	const bool isRevealed = myIsMouseOver || myPrevious->hasFocus() || myNext->hasFocus();
	myPrevious->Reveal(isRevealed);
	myNext->Reveal(isRevealed);
}
