#include "focus_scroller.hpp"

#include <QCoreApplication>
#include <QEvent>
#include <QFocusEvent>
#include <QObject>
#include <QScrollArea>
#include <QWidget>
#include <Qt>

namespace {

// Not for a click, which would miss what moves away while the mouse button is pressed, nor for a
// window that becomes active again, which stays as the user left it.
bool
PrivScrollsFor(Qt::FocusReason aReason) {
	switch (aReason) {
	case Qt::TabFocusReason:
	case Qt::BacktabFocusReason:
	case Qt::ShortcutFocusReason:
	case Qt::OtherFocusReason:
		return true;
	case Qt::MouseFocusReason:
	case Qt::ActiveWindowFocusReason:
	case Qt::PopupFocusReason:
	case Qt::MenuBarFocusReason:
	case Qt::NoFocusReason:
		return false;
	}
	return false;
}

void
PrivScrollTo(QWidget& aWidget) {
	// Ends at the window at the latest, or at the one it belongs to.
	for (QWidget* parent = aWidget.parentWidget(); parent != nullptr;
		 parent = parent->parentWidget()) {
		auto* area = qobject_cast<QScrollArea*>(parent);
		if (area != nullptr) {
			area->ensureWidgetVisible(&aWidget);
		}
	}
}

} // namespace

FocusScroller::FocusScroller(QObject* aParent)
	: QObject(aParent) {
	QCoreApplication::instance()->installEventFilter(this);
}

bool
FocusScroller::eventFilter(QObject* aObject, QEvent* aEvent) {
	if (aEvent->type() == QEvent::FocusIn && aObject->isWidgetType()) {
		const auto* focus = dynamic_cast<const QFocusEvent*>(aEvent);
		if (focus != nullptr && PrivScrollsFor(focus->reason())) {
			PrivScrollTo(*qobject_cast<QWidget*>(aObject));
		}
	}
	return QObject::eventFilter(aObject, aEvent);
}
