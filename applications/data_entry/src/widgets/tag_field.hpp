#pragma once

// A list of texts as tags, with an empty field after them to type the next one
// (docs/user_interface.md#main-window).

#include "command_factories.hpp"
#include "detail_field.hpp"

#include <QLineEdit>
#include <QPoint>
#include <QString>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class FlowLayout;
class LinePanel;
class Mediator;
class QDragEnterEvent;
class QDragLeaveEvent;
class QDragMoveEvent;
class QDropEvent;
class QWidget;
class Tag;

class TagField : public DetailField {
public:
	TagField(Mediator& aMediator, std::unique_ptr<TagsFactory> aFactory);

	void Show(const std::optional<std::vector<std::string>>& aTexts);
	void CommitPendingInput() override;
	[[nodiscard]] QWidget* Input() override { return myInput; }

protected:
	DetailFactory& Factory() override { return *myFactory; }
	[[nodiscard]] bool IsEmpty() const override;
	void ShowWhenEmpty(const QString& aText) override;

	void dragEnterEvent(QDragEnterEvent* aEvent) override;
	void dragMoveEvent(QDragMoveEvent* aEvent) override;
	void dragLeaveEvent(QDragLeaveEvent* aEvent) override;
	void dropEvent(QDropEvent* aEvent) override;

private:
	// Commits the text in the input, but no tag that is being changed.
	void PrivCommitInput();
	void PrivAddTag(const std::string& aText);
	void PrivRemoveTag(Tag* aTag);
	[[nodiscard]] std::size_t PrivIndex(const Tag* aTag) const;
	// The index of the tag under aPosition, or the nearest one, whose place a dropped tag takes.
	[[nodiscard]] std::size_t PrivDropIndex(const QPoint& aPosition) const;
	// Marks where a tag dragged from aFrom will be, if it takes the place of the one at aTarget.
	void PrivMarkTarget(std::size_t aFrom, std::size_t aTarget);
	// Lays out the tags, with the input after them.
	void PrivArrange();
	// Lets Tab reach them in the order they are shown.
	void PrivOrderTabs();
	void PrivUpdate();

	std::unique_ptr<TagsFactory> myFactory;
	LinePanel* myFrame;
	FlowLayout* myLayout;
	QLineEdit* myInput;
	// The height of the input and of every tag.
	int myLineHeight = 0;
	std::vector<Tag*> myTags;
	QString myTextWhenEmpty;
};
