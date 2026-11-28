#include "tag_field.hpp"

#include "command_factories.hpp"
#include "detail_field.hpp"
#include "flow_layout.hpp"
#include "mediator.hpp"
#include "qt_conversions.hpp"
#include "tag.hpp"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLayoutItem>
#include <QLineEdit>
#include <QMimeData>
#include <QPalette>
#include <QPoint>
#include <QRect>
#include <QSizePolicy>
#include <QString>
#include <QWidget>
#include <Qt>
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

TagField::TagField(Mediator& aMediator, std::unique_ptr<TagsFactory> aFactory)
	: DetailField(aMediator)
	, myFactory(std::move(aFactory))
	, myFrame(new QFrame)
	, myLayout(new FlowLayout(myFrame))
	, myInput(new QLineEdit) {
	// Looks like one field that holds the tags and the input.
	myFrame->setFrameShape(QFrame::StyledPanel);
	myFrame->setFrameShadow(QFrame::Sunken);
	myFrame->setBackgroundRole(QPalette::Base);
	myFrame->setAutoFillBackground(true);
	myInput->setFrame(false);
	constexpr int margin = 2;
	myLayout->setContentsMargins(margin, margin, margin, margin);
	myLayout->setSpacing(margin * 2);
	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins({});
	layout->addWidget(myFrame);
	QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	policy.setHeightForWidth(true);
	setSizePolicy(policy);
	setAcceptDrops(true);
	// Otherwise the input would take the drop of a tag.
	myInput->setAcceptDrops(false);
	connect(myInput, &QLineEdit::editingFinished, this, [this] { CommitPendingInput(); });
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
TagField::dropEvent(QDropEvent* aEvent) {
	auto* tag = dynamic_cast<Tag*>(aEvent->source());
	const std::size_t from = PrivIndex(tag);
	if (from == myTags.size()) {
		return;
	}
	const std::size_t before = PrivDropIndex(aEvent->position().toPoint());
	// Taking the tag out moves everything after it one place forward.
	const std::size_t newIndex = before > from ? before - 1 : before;
	aEvent->acceptProposedAction();
	if (newIndex == from) {
		return;
	}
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
	myTags.push_back(new Tag(
		ToQtText(aText),
		[this](const Tag* aTag, const QString& aNewText) {
			const auto command = myFactory->Change(PrivIndex(aTag), ToText(aNewText));
			Commands().Execute(*command);
			PrivArrange();
			myInput->setFocus();
		},
		[this](Tag* aTag) { PrivRemoveTag(aTag); }));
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
	return static_cast<std::size_t>(std::distance(myTags.begin(), position));
}

std::size_t
TagField::PrivDropIndex(const QPoint& aPosition) const {
	const QPoint position = myFrame->mapFrom(this, aPosition);
	for (std::size_t index = 0; index < myTags.size(); ++index) {
		const QRect place = myTags.at(index)->geometry();
		const bool isAbove = position.y() < place.top();
		const bool isLeft = position.y() <= place.bottom() && position.x() < place.center().x();
		if (isAbove || isLeft) {
			return index;
		}
	}
	return myTags.size();
}

void
TagField::PrivArrange() {
	// Ends, as each pass takes an item out.
	while (myLayout->count() > 0) {
		const std::unique_ptr<QLayoutItem> item(myLayout->takeAt(0));
	}
	for (Tag* tag : myTags) {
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
		   && (isAncestorOf(before) || (before->focusPolicy() & Qt::TabFocus) == 0)) {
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
