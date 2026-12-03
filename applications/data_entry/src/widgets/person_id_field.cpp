#include "person_id_field.hpp"

#include "command_factories.hpp"
#include "mediator.hpp"

#include <QChar>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QString>
#include <QValidator>
#include <QtTypes>
#include <memory>
#include <optional>
#include <utility>

namespace {

// Lets only a Person Id the Library reads be typed, or nothing at all.
class PersonIdValidator : public QValidator {
public:
	using QValidator::QValidator;

	State validate(QString& aText, int& /*aPosition*/) const override {
		if (aText.isEmpty()) {
			return Acceptable;
		}
		if (aText == QLatin1Char('-')) {
			return Intermediate;
		}
		for (qsizetype index = 0; index < aText.size(); ++index) {
			const QChar character = aText.at(index);
			const bool isDigit = character >= QLatin1Char('0') && character <= QLatin1Char('9');
			const bool isSign = index == 0 && character == QLatin1Char('-');
			if (!isDigit && !isSign) {
				return Invalid;
			}
		}
		bool fits = false;
		(void)aText.toLongLong(&fits);
		return fits ? Acceptable : Invalid;
	}

	// A lone "-" is no Person Id.
	void fixup(QString& aText) const override { aText.clear(); }
};

std::optional<long long>
PrivPersonId(const QString& aText) {
	bool isNumber = false;
	const long long personId = aText.toLongLong(&isNumber);
	if (!isNumber) {
		return std::nullopt;
	}
	return personId;
}

} // namespace

PersonIdField::PersonIdField(Mediator& aMediator, std::unique_ptr<PersonIdFactory> aFactory)
	: myMediator(aMediator)
	, myFactory(std::move(aFactory)) {
	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins({});
	layout->addWidget(&myLine);
	myLine.setValidator(new PersonIdValidator(&myLine));
	connect(&myLine, &QLineEdit::editingFinished, this, [this] { CommitPendingInput(); });
}

void
PersonIdField::Show(std::optional<long long> aPersonId) {
	myShown = aPersonId;
	myLine.setText(aPersonId.has_value() ? QString::number(*aPersonId) : QString());
}

void
PersonIdField::CommitPendingInput() {
	const auto personId = PrivPersonId(myLine.text());
	if (personId == myShown) {
		// Also takes away what is no part of the number, e.g. a leading zero.
		Show(personId);
		return;
	}
	Show(personId);
	const auto command = myFactory->Set(personId);
	myMediator.Execute(*command);
}
