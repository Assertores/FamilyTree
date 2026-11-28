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
class Mediator;
class QDragEnterEvent;
class QDropEvent;
class QFrame;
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
	void dropEvent(QDropEvent* aEvent) override;

private:
	void PrivAddTag(const std::string& aText);
	void PrivRemoveTag(Tag* aTag);
	[[nodiscard]] std::size_t PrivIndex(const Tag* aTag) const;
	// The index in front of which an entry dropped at aPosition goes.
	[[nodiscard]] std::size_t PrivDropIndex(const QPoint& aPosition) const;
	// Lays out the tags, with the input after them.
	void PrivArrange();
	// Lets Tab reach them in the order they are shown.
	void PrivOrderTabs();
	void PrivUpdate();

	std::unique_ptr<TagsFactory> myFactory;
	QFrame* myFrame;
	FlowLayout* myLayout;
	QLineEdit* myInput;
	std::vector<Tag*> myTags;
	QString myTextWhenEmpty;
};
