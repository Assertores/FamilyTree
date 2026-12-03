#include "family_tree_part.hpp"

#include "card.hpp"
#include "card_content.hpp"
#include "commands.hpp"
#include "family_tree_card.hpp"
#include "family_tree_layout.hpp"
#include "family_tree_view.hpp"
#include "mediator.hpp"
#include "person.hpp"

#include <QBrush>
#include <QColor>
#include <QEvent>
#include <QFontMetrics>
#include <QFuture>
#include <QGraphicsEllipseItem>
#include <QGraphicsItem>
#include <QGraphicsLineItem>
#include <QGraphicsScene>
#include <QGraphicsWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QPalette>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QSignalBlocker>
#include <QSizeF>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>
#include <Qt>
#include <QtTypes>
#include <algorithm>
#include <cstddef>
#include <optional>
#include <vector>

namespace {

constexpr int theLargestDistance = 99;
constexpr int theFirstDistance = 1;
// Around the Family Tree, so that the outermost cards do not touch the edge.
constexpr qreal theMargin = 16;
constexpr qreal theLineWidth = 1.5;
constexpr qreal theDotRadius = 3.5;
// Lines below the cards, and dots on the lines.
constexpr qreal theLineLevel = 0;
constexpr qreal theDotLevel = 1;
constexpr qreal theCardLevel = 2;

// Whether the item gets its focus from the keyboard, and so is scrolled into view.
bool
PrivScrollsFor(Qt::FocusReason aReason) {
	return aReason == Qt::TabFocusReason || aReason == Qt::BacktabFocusReason
		   || aReason == Qt::ShortcutFocusReason || aReason == Qt::OtherFocusReason;
}

// The color of the lines and dots, which is that of the text.
QColor
PrivLineColor(const QPalette& aPalette) {
	return aPalette.color(QPalette::WindowText);
}

// The content of the card of aPerson, whom every answer has a card of.
const CardContent&
PrivCardOf(const FamilyTreeAnswer& aAnswer, PersonId aPerson) {
	return *std::find_if(
		aAnswer.cards.begin(),
		aAnswer.cards.end(),
		[aPerson](const CardContent& aCard) { return aCard.person == aPerson; });
}

} // namespace

FamilyTreePart::FamilyTreePart(Mediator& aMediator)
	: myMediator(aMediator)
	, myDistance(new QSpinBox)
	, myScene(new QGraphicsScene(this))
	, myView(new FamilyTreeView([this](PersonId aPerson) { PrivSelect(aPerson); })) {
	myDistance->setRange(0, theLargestDistance);
	myDistance->setValue(theFirstDistance);
	// Typed digits take effect with Enter or when the field loses the focus, the arrows at once.
	myDistance->setKeyboardTracking(false);
	connect(myDistance, &QSpinBox::valueChanged, this, [this] { PrivRequest(); });
	auto* label = new QLabel(tr("Distance:"));
	label->setBuddy(myDistance);

	myView->setScene(myScene);
	connect(
		myScene,
		&QGraphicsScene::focusItemChanged,
		this,
		[this](QGraphicsItem* aItem, QGraphicsItem* /*aBefore*/, Qt::FocusReason aReason) {
			if (aItem != nullptr && PrivScrollsFor(aReason)) {
				myView->ensureVisible(aItem);
			}
		});
	PrivFollowTheLook();

	auto* field = new QHBoxLayout;
	field->addWidget(label);
	field->addWidget(myDistance);
	field->addStretch(1);
	auto* layout = new QVBoxLayout(this);
	layout->addLayout(field);
	layout->addWidget(myView, 1);
	setTabOrder(myDistance, myView);
}

FamilyTreePart::~FamilyTreePart() {
	// It would only take computing time; its answer can no longer reach this part.
	PrivCancel();
}

void
FamilyTreePart::Show(std::optional<PersonId> aSelected) {
	if (aSelected == mySelected) {
		return;
	}
	mySelected = aSelected;
	PrivRequest();
}

void
FamilyTreePart::Clear() {
	PrivCancel();
	++myRequest;
	mySelected.reset();
	myScene->clear();
	myScene->setSceneRect(QRectF());
	{
		// Not a request of its own, as nobody is selected.
		const QSignalBlocker blocker(myDistance);
		myDistance->setValue(theFirstDistance);
	}
	myView->ResetZoom();
}

void
FamilyTreePart::changeEvent(QEvent* aEvent) {
	if (aEvent->type() == QEvent::PaletteChange || aEvent->type() == QEvent::FontChange) {
		PrivFollowTheLook();
	}
	QWidget::changeEvent(aEvent);
}

void
FamilyTreePart::PrivRequest() {
	PrivCancel();
	const unsigned long long request = ++myRequest;
	if (!mySelected.has_value()) {
		myScene->clear();
		return;
	}
	// Whether the user is on a card, whose Person is selected or whose Distance changed.
	myIsFocusMoving = myView->hasFocus() && myScene->focusItem() != nullptr;
	FamilyTreeCommand command(
		*mySelected,
		static_cast<std::size_t>(myDistance->value()),
		[this](const CardContent& aContent) { return PrivMeasure(aContent); },
		*this,
		[this](const QFuture<FamilyTreeLayout>& aRunning) { myRunning = aRunning; },
		[this, request](const FamilyTreeAnswer& aAnswer) {
			if (request == myRequest) {
				PrivDraw(aAnswer);
			}
		});
	myMediator.Execute(command);
}

void
FamilyTreePart::PrivCancel() {
	myRunning.cancel();
	myRunning = QFuture<FamilyTreeLayout>();
}

void
FamilyTreePart::PrivDraw(const FamilyTreeAnswer& aAnswer) {
	myScene->clear();
	const QRectF all(QPointF(0, 0), aAnswer.layout.size);
	myScene->setSceneRect(all.adjusted(-theMargin, -theMargin, theMargin, theMargin));
	PrivAddLines(aAnswer.layout);
	FamilyTreeCard* selected = PrivAddCards(aAnswer);
	myView->KeepZoomWithinLimits();
	if (selected == nullptr) {
		return;
	}
	myView->centerOn(selected);
	if (myIsFocusMoving) {
		myIsFocusMoving = false;
		myView->setFocus(Qt::OtherFocusReason);
		selected->setFocus(Qt::OtherFocusReason);
	}
}

FamilyTreeCard*
FamilyTreePart::PrivAddCards(const FamilyTreeAnswer& aAnswer) {
	// Tab reaches them Generation by Generation from the top, each from left to right.
	std::vector<FamilyTreeLayout::Box> boxes = aAnswer.layout.boxes;
	std::sort(boxes.begin(), boxes.end(), [](const auto& aOne, const auto& aOther) {
		const QPointF one = aOne.rectangle.topLeft();
		const QPointF other = aOther.rectangle.topLeft();
		return one.y() < other.y() || (one.y() == other.y() && one.x() < other.x());
	});
	FamilyTreeCard* selected = nullptr;
	FamilyTreeCard* before = nullptr;
	for (const FamilyTreeLayout::Box& box : boxes) {
		auto* card = new FamilyTreeCard(PrivCardOf(aAnswer, box.person), [this](PersonId aPerson) {
			PrivSelect(aPerson);
		});
		card->setPos(box.rectangle.topLeft());
		card->resize(box.rectangle.size());
		card->setZValue(theCardLevel);
		myScene->addItem(card);
		QGraphicsWidget::setTabOrder(before, card);
		before = card;
		if (box.person == mySelected) {
			card->Highlight(true);
			selected = card;
		}
	}
	return selected;
}

void
FamilyTreePart::PrivAddLines(const FamilyTreeLayout& aLayout) {
	const QColor color = PrivLineColor(myScene->palette());
	const QPen pen(color, theLineWidth, Qt::SolidLine, Qt::FlatCap);
	for (const FamilyTreeLayout::Line& line : aLayout.lines) {
		QGraphicsLineItem* item = myScene->addLine(line.line, pen);
		item->setZValue(theLineLevel);
	}
	for (const FamilyTreeLayout::Dot& dot : aLayout.dots) {
		const QRectF place(
			dot.center - QPointF(theDotRadius, theDotRadius),
			QSizeF(2 * theDotRadius, 2 * theDotRadius));
		QGraphicsEllipseItem* item = myScene->addEllipse(place, Qt::NoPen, color);
		item->setZValue(theDotLevel);
	}
}

QSizeF
FamilyTreePart::PrivMeasure(const CardContent& aContent) const {
	return CardSize(aContent, QFontMetrics(myScene->font()));
}

void
FamilyTreePart::PrivSelect(PersonId aPerson) {
	SelectCommand command(aPerson);
	myMediator.Execute(command);
}

void
FamilyTreePart::PrivFollowTheLook() {
	myScene->setPalette(palette());
	myScene->setFont(font());
	const QColor color = PrivLineColor(palette());
	for (QGraphicsItem* item : myScene->items()) {
		auto* line = dynamic_cast<QGraphicsLineItem*>(item);
		if (line != nullptr) {
			QPen pen = line->pen();
			pen.setColor(color);
			line->setPen(pen);
		}
		auto* dot = dynamic_cast<QGraphicsEllipseItem*>(item);
		if (dot != nullptr) {
			dot->setBrush(color);
		}
	}
}
