#include "notice_part.hpp"

#include "colors.hpp"
#include "commands.hpp"
#include "context_adapter.hpp"
#include "mediator.hpp"
#include "remove_button.hpp"

#include <QColor>
#include <QHBoxLayout>
#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QPushButton>
#include <QRectF>
#include <QToolButton>
#include <QWidget>
#include <QtTypes>
#include <vector>

NoticePart::NoticePart(Mediator& aMediator)
	: myMediator(aMediator) {
	auto* show = new QPushButton(tr("Show …"));
	auto* close = NewRemoveButton(nullptr);
	close->setToolTip(tr("Close"));
	auto* layout = new QHBoxLayout(this);
	constexpr int margin = 6;
	layout->setContentsMargins(margin, margin, margin, margin);
	layout->addWidget(new QLabel(tr("Not everything in the Data Folder could be read.")));
	// In the order of Tab.
	layout->addWidget(show);
	layout->addStretch(1);
	layout->addWidget(close);
	connect(show, &QPushButton::clicked, this, [this] {
		ShowWarningsCommand command(myReports);
		myMediator.Execute(command);
	});
	connect(close, &QToolButton::clicked, this, [this] { hide(); });
	hide();
}

void
NoticePart::Show(const std::vector<QuestionReport>& aReports) {
	myReports = aReports;
	setVisible(!myReports.empty());
}

void
NoticePart::paintEvent(QPaintEvent* /*aEvent*/) {
	// A palette has no color for warnings. Most of the background is the one of the window, so that
	// the text stays readable in every color scheme.
	constexpr QColor warning(246, 180, 0);
	constexpr float backgroundPart = 0.25F;
	constexpr float outlinePart = 0.8F;
	constexpr qreal radius = 4;
	constexpr qreal halfALine = 0.5;
	const QColor window = palette().color(QPalette::Window);
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.setPen(Mixed(warning, window, outlinePart));
	painter.setBrush(Mixed(warning, window, backgroundPart));
	painter.drawRoundedRect(
		QRectF(rect()).adjusted(halfALine, halfALine, -halfALine, -halfALine),
		radius,
		radius);
}
