#include "warnings_window.hpp"

#include "context_adapter.hpp"
#include "qt_conversions.hpp"

#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>
#include <Qt>
#include <QtContainerFwd>
#include <vector>

WarningsWindow::WarningsWindow(const std::vector<QuestionReport>& aReports, QWidget* aParent)
	: QDialog(aParent) {
	setWindowTitle(tr("Warnings"));
	setAttribute(Qt::WA_DeleteOnClose);

	auto* list = new QListWidget;
	QStringList traces;
	for (const QuestionReport& report : aReports) {
		list->addItem(QDir::toNativeSeparators(ToQtText(report.path)));
		traces.append(ToQtText(report.trace));
	}
	auto* trace = new QPlainTextEdit;
	trace->setReadOnly(true);
	trace->setLineWrapMode(QPlainTextEdit::NoWrap);
	// Each depth of the Trace is a tab.
	constexpr int tabCharacters = 4;
	trace->setTabStopDistance(
		tabCharacters * trace->fontMetrics().horizontalAdvance(QStringLiteral("x")));
	connect(list, &QListWidget::currentRowChanged, trace, [trace, traces](int aRow) {
		trace->setPlainText(traces.value(aRow));
	});
	list->setCurrentRow(0);

	auto* beside = new QSplitter(Qt::Horizontal);
	beside->addWidget(list);
	beside->addWidget(trace);
	beside->setStretchFactor(0, 0);
	beside->setStretchFactor(1, 1);
	beside->setChildrenCollapsible(false);
	constexpr int listWidth = 260;
	constexpr int traceWidth = 640;
	beside->setSizes({listWidth, traceWidth});
	auto* buttons = new QDialogButtonBox;
	const QPushButton* close = buttons->addButton(tr("Close"), QDialogButtonBox::RejectRole);
	connect(close, &QPushButton::clicked, this, [this] { this->close(); });
	auto* layout = new QVBoxLayout(this);
	layout->addWidget(beside);
	layout->addWidget(buttons);
	constexpr int height = 480;
	resize(listWidth + traceWidth, height);
}
