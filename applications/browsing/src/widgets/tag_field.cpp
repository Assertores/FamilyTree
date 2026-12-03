#include "tag_field.hpp"

#include "flow_layout.hpp"
#include "line_panel.hpp"
#include "qt_conversions.hpp"
#include "tag.hpp"

#include <QFlags>
#include <QHBoxLayout>
#include <QLayoutItem>
#include <QLineEdit>
#include <QSizePolicy>
#include <QString>
#include <QToolButton>
#include <QWidget>
#include <Qt>
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

TagField::TagField(Actions aActions)
	: myActions(std::move(aActions))
	, myInput(new QLineEdit) {
	auto* frame = new LinePanel;
	myLayout = new FlowLayout(frame);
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
	layout->addWidget(frame);
	QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	policy.setHeightForWidth(true);
	setSizePolicy(policy);
	connect(myInput, &QLineEdit::returnPressed, this, [this] {
		if (myInput->text().isEmpty()) {
			myActions.onSearch();
			return;
		}
		CommitPendingInput();
	});
	PrivArrange();
}

void
TagField::CommitPendingInput() {
	const QString text = myInput->text();
	if (text.isEmpty()) {
		return;
	}
	myInput->clear();
	myTags.push_back(new Tag(text, [this](Tag* aTag) { PrivRemoveTag(aTag); }));
	PrivArrange();
	myActions.onChange();
}

void
TagField::Clear() {
	for (const Tag* tag : myTags) {
		delete tag;
	}
	myTags.clear();
	myInput->clear();
	PrivArrange();
	myActions.onChange();
}

std::vector<std::string>
TagField::Texts() const {
	std::vector<std::string> texts;
	texts.reserve(myTags.size());
	for (const Tag* tag : myTags) {
		texts.push_back(ToText(tag->Text()));
	}
	return texts;
}

QWidget*
TagField::Input() {
	return myInput;
}

void
TagField::PrivRemoveTag(Tag* aTag) {
	myTags.erase(std::remove(myTags.begin(), myTags.end(), aTag), myTags.end());
	myInput->setFocus();
	// Not at once, as this runs within the click on its button.
	aTag->hide();
	aTag->deleteLater();
	PrivArrange();
	myActions.onChange();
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
	for (const Tag* tag : myTags) {
		auto* remove = tag->findChild<QToolButton*>();
		QWidget::setTabOrder(before, remove);
		before = remove;
	}
	QWidget::setTabOrder(before, myInput);
}
