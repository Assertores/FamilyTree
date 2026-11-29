#include "tag_field.hpp"

#include "command_factories.hpp"
#include "detail_field.hpp"
#include "flow_layout.hpp"
#include "line_panel.hpp"
#include "mediator.hpp"
#include "qt_conversions.hpp"
#include "tag.hpp"

#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFlags>
#include <QHBoxLayout>
#include <QLayoutItem>
#include <QLineEdit>
#include <QMimeData>
#include <QPoint>
#include <QRect>
#include <QSizePolicy>
#include <QString>
#include <QWidget>
#include <Qt>
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

TagField::TagField(Mediator& aMediator, std::unique_ptr<TagsFactory> aFactory)
	: DetailField(aMediator)
	, myFactory(std::move(aFactory))
	, myFrame(new LinePanel)
	, myLayout(new FlowLayout(myFrame))
	, myInput(new QLineEdit) {
	// As high as a field of one line, and stays so when a tag is added.
	const QLineEdit example;
	const int fieldHeight = example.sizeHint().height();
	constexpr int lineMargin = 3;
	myLineHeight = std::max(fieldHeight - (2 * lineMargin), example.fontMetrics().height() + 2);
	const int margin = std::max((fieldHeight - myLineHeight) / 2, 1);
	myLayout->setContentsMargins(margin, margin, margin, margin);
	constexpr int space = 4;
	myLayout->setSpacing(space);
	myInput->setFrame(false);
	myInput->setFixedHeight(myLineHeight);
	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins({});
	layout->addWidget(myFrame);
	QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	policy.setHeightForWidth(true);
	setSizePolicy(policy);
	setAcceptDrops(true);
	// Otherwise the input would take the drop of a tag.
	myInput->setAcceptDrops(false);
	connect(myInput, &QLineEdit::editingFinished, this, [this] { PrivCommitInput(); });
	connect(myInput, &QLineEdit::textChanged, this, [this] { UpdateBox(); });
	PrivArrange();
}

void
TagField::Show(const std::optional<std::vector<std::string>>& aTexts) {
	for (const Tag* tag : myTags) {
		delete tag;
	}
	myTags.clear();
	myInput->clear();
	for (const std::string& text : aTexts.value_or(std::vector<std::string>())) {
		PrivAddTag(text);
	}
	PrivUpdate();
	ShowMarked(aTexts.has_value() && aTexts->empty());
}

void
TagField::CommitPendingInput() {
	for (Tag* tag : myTags) {
		tag->CommitPendingInput();
	}
	PrivCommitInput();
}

void
TagField::PrivCommitInput() {
	const std::string text = ToText(myInput->text());
	if (text.empty()) {
		return;
	}
	myInput->clear();
	PrivAddTag(text);
	PrivUpdate();
	const auto command = myFactory->Commit(text);
	Commands().Execute(*command);
}

bool
TagField::IsEmpty() const {
	return myTags.empty() && myInput->text().isEmpty();
}

void
TagField::ShowWhenEmpty(const QString& aText) {
	myTextWhenEmpty = aText;
	PrivUpdate();
}

void
TagField::dragEnterEvent(QDragEnterEvent* aEvent) {
	const auto* source = dynamic_cast<const Tag*>(aEvent->source());
	const bool isOwn = std::find(myTags.begin(), myTags.end(), source) != myTags.end();
	if (isOwn && aEvent->mimeData()->hasFormat(Tag::MimeType())) {
		aEvent->acceptProposedAction();
	}
}

void
TagField::dragMoveEvent(QDragMoveEvent* aEvent) {
	const std::size_t from = PrivIndex(dynamic_cast<const Tag*>(aEvent->source()));
	if (from == myTags.size()) {
		aEvent->ignore();
		return;
	}
	aEvent->acceptProposedAction();
	PrivMarkTarget(from, PrivDropIndex(aEvent->position().toPoint()));
}

void
TagField::dragLeaveEvent(QDragLeaveEvent* /*aEvent*/) {
	myFrame->Mark({});
}

void
TagField::dropEvent(QDropEvent* aEvent) {
	myFrame->Mark({});
	auto* tag = dynamic_cast<Tag*>(aEvent->source());
	const std::size_t from = PrivIndex(tag);
	if (from == myTags.size()) {
		return;
	}
	const std::size_t newIndex = PrivDropIndex(aEvent->position().toPoint());
	aEvent->acceptProposedAction();
	if (newIndex == from) {
		return;
	}
	// Safe, as there are never more tags than a person enters by hand.
	const auto target = [this](std::size_t aIndex) {
		return myTags.begin() + static_cast<std::ptrdiff_t>(aIndex);
	};
	myTags.erase(target(from));
	myTags.insert(target(newIndex), tag);
	PrivArrange();
	const auto command = myFactory->Move(from, newIndex);
	Commands().Execute(*command);
}

void
TagField::PrivAddTag(const std::string& aText) {
	Tag::Actions actions;
	actions.onChange = [this](const Tag* aTag, const QString& aNewText) {
		const auto command = myFactory->Change(PrivIndex(aTag), ToText(aNewText));
		Commands().Execute(*command);
	};
	actions.onRemove = [this](Tag* aTag) { PrivRemoveTag(aTag); };
	actions.onGiveUpFocus = [this] { myInput->setFocus(); };
	myTags.push_back(new Tag(ToQtText(aText), std::move(actions)));
}

void
TagField::PrivRemoveTag(Tag* aTag) {
	const std::size_t index = PrivIndex(aTag);
	myTags.erase(std::remove(myTags.begin(), myTags.end(), aTag), myTags.end());
	myInput->setFocus();
	// Not at once, as this runs within the click on its button.
	aTag->hide();
	aTag->deleteLater();
	PrivUpdate();
	const auto command = myFactory->Remove(index);
	Commands().Execute(*command);
}

std::size_t
TagField::PrivIndex(const Tag* aTag) const {
	const auto position = std::find(myTags.begin(), myTags.end(), aTag);
	// Safe, as the position is never in front of the first tag.
	return static_cast<std::size_t>(std::distance(myTags.begin(), position));
}

std::size_t
TagField::PrivDropIndex(const QPoint& aPosition) const {
	const QPoint position = myFrame->mapFrom(this, aPosition);
	std::size_t nearest = 0;
	int nearestDistance = std::numeric_limits<int>::max();
	for (std::size_t index = 0; index < myTags.size(); ++index) {
		const QRect place = myTags.at(index)->geometry();
		// None within the tag. Another line is always further away than the same one.
		constexpr int lineWeight = 10000;
		const int across = std::max({place.left() - position.x(), position.x() - place.right(), 0});
		const int down = std::max({place.top() - position.y(), position.y() - place.bottom(), 0});
		const int distance = across + (lineWeight * down);
		if (distance < nearestDistance) {
			nearest = index;
			nearestDistance = distance;
		}
	}
	return nearest;
}

void
TagField::PrivMarkTarget(std::size_t aFrom, std::size_t aTarget) {
	if (aFrom == aTarget) {
		myFrame->Mark({});
		return;
	}
	// In the space beside the tag, on the side where the dragged one will be.
	constexpr int lineWidth = 2;
	const QRect place = myTags.at(aTarget)->geometry();
	const int left = aTarget > aFrom ? place.right() + 1 : place.left() - lineWidth;
	myFrame->Mark(QRect(left, place.top(), lineWidth, place.height()));
}

void
TagField::PrivArrange() {
	// Ends, as each pass takes an item out.
	while (myLayout->count() > 0) {
		const std::unique_ptr<QLayoutItem> item(myLayout->takeAt(0));
	}
	for (Tag* tag : myTags) {
		tag->setFixedHeight(myLineHeight);
		myLayout->addWidget(tag);
		tag->show();
	}
	myLayout->addWidget(myInput);
	PrivOrderTabs();
	updateGeometry();
}

void
TagField::PrivOrderTabs() {
	if (myTags.empty()) {
		return;
	}
	// The last one in front of this field. Ends, as the chain leads back to the input.
	QWidget* before = myInput->previousInFocusChain();
	while (before != myInput
		   && (isAncestorOf(before) || !QFlags(before->focusPolicy()).testFlag(Qt::TabFocus))) {
		before = before->previousInFocusChain();
	}
	for (Tag* tag : myTags) {
		QWidget::setTabOrder(before, tag->Editor());
		QWidget::setTabOrder(tag->Editor(), tag->RemoveButton());
		before = tag->RemoveButton();
	}
	QWidget::setTabOrder(before, myInput);
}

void
TagField::PrivUpdate() {
	// A tag next to the text would contradict it.
	myInput->setPlaceholderText(myTags.empty() ? myTextWhenEmpty : QString());
	PrivArrange();
	UpdateBox();
}
