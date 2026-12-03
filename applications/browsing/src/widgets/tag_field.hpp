#pragma once

// A search field of tags, with an empty field after them to type the next one
// (docs/user_interface.md#main-window-1).

#include <QWidget>
#include <functional>
#include <string>
#include <vector>

class FlowLayout;
class QLineEdit;
class Tag;

class TagField : public QWidget {
public:
	struct Actions {
		// The tags changed.
		std::function<void()> onChange;
		// Enter was pressed without a text to make a tag of.
		std::function<void()> onSearch;
	};

	explicit TagField(Actions aActions);

	// Makes a tag of the text that is not one yet.
	void CommitPendingInput();
	void Clear();
	// The tags, without the text that is not one yet.
	[[nodiscard]] std::vector<std::string> Texts() const;
	// The widget that its label names as its buddy.
	[[nodiscard]] QWidget* Input();

private:
	void PrivRemoveTag(Tag* aTag);
	// Lays out the tags, with the input after them.
	void PrivArrange();
	// Lets Tab reach them in the order they are shown.
	void PrivOrderTabs();

	Actions myActions;
	FlowLayout* myLayout;
	QLineEdit* myInput;
	// The height of the input and of every tag.
	int myLineHeight = 0;
	std::vector<Tag*> myTags;
};
