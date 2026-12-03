#include "relations_part.hpp"

#include "card.hpp"
#include "card_content.hpp"
#include "commands.hpp"
#include "mediator.hpp"
#include "person.hpp"
#include "qt_conversions.hpp"
#include "relations_canvas.hpp"
#include "relations_layout.hpp"
#include "selection.hpp"

#include <QAbstractButton>
#include <QApplication>
#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QPointF>
#include <QRectF>
#include <QScrollArea>
#include <QScrollBar>
#include <QSizeF>
#include <QString>
#include <QWidget>
#include <Qt>
#include <QtContainerFwd>
#include <algorithm>
#include <cassert>
#include <optional>
#include <vector>

namespace {

// As it is written, with a sign instead of a word between the dates.
QString
PrivText(const Relation& aRelation) {
	const QString start = ToQtText(aRelation.startDate);
	const QString end = ToQtText(aRelation.endDate);
	QString dates = start;
	if (!end.isEmpty()) {
		dates = start.isEmpty() ? QStringLiteral("– ") + end : start + QStringLiteral(" – ") + end;
	}
	QStringList parts{ToQtText(aRelation.relationship), dates};
	parts.removeAll(QString());
	return parts.join(QStringLiteral(", "));
}

QLabel*
PrivNewText(const Relation& aRelation) {
	auto* label = new QLabel(PrivText(aRelation));
	// Never formatted, e.g. one that looks like HTML.
	label->setTextFormat(Qt::PlainText);
	QFont font = label->font();
	font.setItalic(true);
	label->setFont(font);
	return label;
}

// The card of the other Person of a Relation, whom every Relation has.
const CardContent&
PrivRelative(const SelectedPerson& aSelected, PersonId aPerson) {
	const auto found = std::lower_bound(
		aSelected.relatives.begin(),
		aSelected.relatives.end(),
		aPerson,
		[](const CardContent& aCard, PersonId aId) { return aCard.person < aId; });
	// clang-tidy 23 reports every assert as one that could be a static_assert.
	// NOLINTNEXTLINE(cert-dcl03-c,misc-static-assert)
	assert(found != aSelected.relatives.end() && found->person == aPerson);
	return *found;
}

struct PlacedCard {
	Card* card = nullptr;
	QRectF place;
};

// Lets Tab reach the cards in the order they are shown, line by line, from the tab on.
void
PrivOrderTabs(QWidget& aTab, std::vector<PlacedCard>& aCards) {
	std::sort(aCards.begin(), aCards.end(), [](const PlacedCard& aOne, const PlacedCard& aOther) {
		const QPointF one = aOne.place.center();
		const QPointF other = aOther.place.center();
		return one.y() < other.y() || (one.y() == other.y() && one.x() < other.x());
	});
	QWidget* before = &aTab;
	for (const PlacedCard& card : aCards) {
		QWidget::setTabOrder(before, card.card);
		before = card.card;
	}
}

} // namespace

RelationsPart::RelationsPart(Mediator& aMediator)
	: myMediator(aMediator)
	, myCanvas(new RelationsCanvas) {
	setWidget(myCanvas);
	setWidgetResizable(true);
	setFrameShape(QFrame::NoFrame);
	// Some styles give a tab another background than the window.
	myCanvas->setAutoFillBackground(false);
	viewport()->setAutoFillBackground(false);
	PrivKeepPlace(*horizontalScrollBar(), myAcrossFromMiddle);
	PrivKeepPlace(*verticalScrollBar(), myDownFromMiddle);
}

void
RelationsPart::Show(const std::optional<SelectedPerson>& aSelected) {
	const QWidget* focused = QApplication::focusWidget();
	const bool isFocusWithin = focused != nullptr && myCanvas->isAncestorOf(focused);
	if (isFocusWithin) {
		// Before the card with the focus goes, so that the focus does not leave the tab.
		setFocus();
	}
	myCanvas->Clear();
	if (aSelected.has_value()) {
		Card* card = PrivShowRelations(*aSelected);
		if (isFocusWithin) {
			card->setFocus();
		}
	}
	PrivScrollToMiddle();
}

Card*
RelationsPart::PrivNewCard(const CardContent& aContent) {
	auto* card = new Card(aContent, myCanvas);
	const PersonId person = aContent.person;
	connect(card, &QAbstractButton::clicked, this, [this, person] {
		SelectCommand command(person);
		myMediator.Execute(command);
	});
	return card;
}

Card*
RelationsPart::PrivShowRelations(const SelectedPerson& aSelected) {
	Card* selected = PrivNewCard(aSelected.card);
	selected->Highlight(true);
	RelationsSizes sizes;
	sizes.selectedCard = selected->sizeHint();
	sizes.card = [this, &aSelected](PersonId aPerson) {
		const Card card(PrivRelative(aSelected, aPerson), myCanvas);
		return QSizeF(card.sizeHint());
	};
	std::vector<QLabel*> texts;
	for (const Relation& relation : aSelected.relations) {
		QLabel* text = PrivNewText(relation);
		const bool isEmpty = text->text().isEmpty();
		sizes.texts.push_back(isEmpty ? QSizeF(0, 0) : QSizeF(text->sizeHint()));
		texts.push_back(text);
	}
	const RelationsLayout layout = LayOutRelations(aSelected.person.id, aSelected.relations, sizes);
	myCanvas->Show(layout);
	std::vector<PlacedCard> cards{{selected, layout.selectedCard}};
	for (const RelationsLayout::Card& card : layout.cards) {
		cards.push_back({PrivNewCard(PrivRelative(aSelected, card.person)), card.rectangle});
	}
	for (const PlacedCard& card : cards) {
		myCanvas->Add(card.card, card.place);
	}
	PrivOrderTabs(*this, cards);
	for (const RelationsLayout::Line& line : layout.lines) {
		myCanvas->Add(texts.at(line.relation), line.text);
	}
	return selected;
}

void
RelationsPart::PrivScrollToMiddle() {
	myAcrossFromMiddle = 0;
	myDownFromMiddle = 0;
	for (QScrollBar* bar : {horizontalScrollBar(), verticalScrollBar()}) {
		bar->setValue(bar->maximum() / 2);
	}
}

void
RelationsPart::PrivKeepPlace(QScrollBar& aBar, int& aFromMiddle) {
	connect(&aBar, &QScrollBar::valueChanged, this, [&aBar, &aFromMiddle](int aValue) {
		aFromMiddle = aValue - (aBar.maximum() / 2);
	});
	connect(
		&aBar,
		&QScrollBar::rangeChanged,
		this,
		[&aBar, &aFromMiddle](int /*aMinimum*/, int aMaximum) {
			aBar.setValue((aMaximum / 2) + aFromMiddle);
		});
}
