#include "remarks_field.hpp"

#include "command_factories.hpp"
#include "detail_field.hpp"
#include "mediator.hpp"
#include "qt_conversions.hpp"

#include <QChar>
#include <QFocusEvent>
#include <QHBoxLayout>
#include <QPlainTextEdit>
#include <QString>
#include <QTextDocument>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace {

// Tells when it loses the focus, which commits the text.
class Editor : public QPlainTextEdit {
public:
	explicit Editor(std::function<void()> aOnFocusLost)
		: myOnFocusLost(std::move(aOnFocusLost)) {}

protected:
	void focusOutEvent(QFocusEvent* aEvent) override {
		QPlainTextEdit::focusOutEvent(aEvent);
		myOnFocusLost();
	}

private:
	std::function<void()> myOnFocusLost;
};

// The text with its line breaks. Not toPlainText, which turns non-breaking spaces into others.
QString
PrivText(const QPlainTextEdit& aEditor) {
	return aEditor.document()
		->toRawText()
		.replace(QChar(QChar::ParagraphSeparator), QLatin1Char('\n'))
		.replace(QChar(QChar::LineSeparator), QLatin1Char('\n'));
}

} // namespace

RemarksField::RemarksField(Mediator& aMediator, std::unique_ptr<TextFactory> aFactory)
	: DetailField(aMediator)
	, myFactory(std::move(aFactory))
	, myEditor(new Editor([this] { CommitPendingInput(); })) {
	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins({});
	layout->addWidget(myEditor);
	// Tab goes on to the next field; the Remarks hold no tabs.
	myEditor->setTabChangesFocus(true);
	connect(myEditor, &QPlainTextEdit::textChanged, this, [this] { UpdateBox(); });
}

void
RemarksField::Show(const std::optional<std::string>& aText) {
	myEditor->setPlainText(ToQtText(aText.value_or(std::string())));
	// As the editor holds it, so that a text it holds differently does not count as changed.
	myShown = PrivText(*myEditor);
	ShowMarked(aText.has_value() && aText->empty());
}

void
RemarksField::CommitPendingInput() {
	const QString text = PrivText(*myEditor);
	if (text == myShown) {
		return;
	}
	myShown = text;
	const auto command = myFactory->Enter(ToText(text));
	Commands().Execute(*command);
}

bool
RemarksField::IsEmpty() const {
	return myEditor->document()->isEmpty();
}
