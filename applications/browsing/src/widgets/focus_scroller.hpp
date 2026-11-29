#pragma once

// Scrolls what gets the focus into view (docs/user_interface.md#principles), also where the scroll
// areas of Qt do not, e.g. when the letter of a label moves the focus.

#include <QObject>

class QEvent;

// Works for all windows, as long as it exists.
class FocusScroller : public QObject {
public:
	explicit FocusScroller(QObject* aParent);

	bool eventFilter(QObject* aObject, QEvent* aEvent) override;
};
