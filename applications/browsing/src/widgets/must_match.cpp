#include "must_match.hpp"

#include "qt_indexes.hpp"

#include <QGridLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QSlider>
#include <QString>
#include <QWidget>
#include <Qt>
#include <algorithm>
#include <cstddef>

MustMatch::MustMatch(const QString& aLabel)
	: myText(new QLabel)
	, mySlider(new QSlider(Qt::Horizontal)) {
	mySlider->setRange(1, 1);
	mySlider->setPageStep(1);
	mySlider->setTickPosition(QSlider::TicksBelow);
	mySlider->setTickInterval(1);
	auto* label = new QLabel(aLabel);
	label->setBuddy(mySlider);
	auto* layout = new QGridLayout(this);
	layout->setContentsMargins({});
	layout->setColumnStretch(1, 1);
	layout->addWidget(label, 0, 0);
	layout->addWidget(myText, 0, 1);
	layout->addWidget(mySlider, 1, 0, 1, 2);
	connect(mySlider, &QSlider::valueChanged, this, [this](int aValue) {
		myChosen.reset();
		if (aValue < mySlider->maximum()) {
			myChosen = aValue;
		}
		PrivUpdateText();
	});
	SetEntryCount(0);
}

void
MustMatch::SetEntryCount(std::size_t aCount) {
	if (aCount == 0) {
		// The next entry starts another search.
		myChosen.reset();
	}
	myCount = aCount;
	{
		// Not a choice of the user.
		const QSignalBlocker blocker(mySlider);
		const int maximum = std::max(ToQtCount(aCount), 1);
		mySlider->setMaximum(maximum);
		mySlider->setValue(std::min(myChosen.value_or(maximum), maximum));
	}
	mySlider->setEnabled(aCount > 1);
	PrivUpdateText();
}

std::size_t
MustMatch::Minimum() const {
	return myCount == 0 ? 0 : ToIndex(mySlider->value());
}

void
MustMatch::PrivUpdateText() {
	myText->setText(
		mySlider->value() == mySlider->maximum()
			? tr("everything")
			: tr("at least %1 of %2").arg(mySlider->value()).arg(mySlider->maximum()));
}
