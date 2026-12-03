#include "recording_field.hpp"

#include "command_factories.hpp"
#include "mediator.hpp"
#include "qt_conversions.hpp"
#include "remove_button.hpp"

#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QToolButton>
#include <QWidget>
#include <memory>
#include <string>
#include <utility>

RecordingField::RecordingField(Mediator& aMediator, std::unique_ptr<RecordingFactory> aFactory)
	: myMediator(aMediator)
	, myFactory(std::move(aFactory))
	, myLine(new QLineEdit)
	, myClearButton(NewRemoveButton(this)) {
	auto* chooseButton = new QPushButton(QStringLiteral("…"));
	// Only the buttons change it.
	myLine->setReadOnly(true);
	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins({});
	layout->addWidget(myLine);
	layout->addWidget(myClearButton);
	layout->addWidget(chooseButton);
	QWidget::setTabOrder(myLine, myClearButton);
	QWidget::setTabOrder(myClearButton, chooseButton);
	connect(myClearButton, &QToolButton::clicked, this, [this] {
		Show(std::string());
		const auto command = myFactory->Clear();
		myMediator.Execute(*command);
	});
	// The command shows the Recording itself, as it asks for the file.
	connect(chooseButton, &QPushButton::clicked, this, [this] {
		const auto command = myFactory->Choose();
		myMediator.Execute(*command);
	});
}

void
RecordingField::Show(const std::string& aRecording) {
	myLine->setText(ToQtText(aRecording));
	myClearButton->setEnabled(!aRecording.empty());
}
