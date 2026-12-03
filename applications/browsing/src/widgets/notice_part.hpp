#pragma once

// The notice that not everything could be read (docs/user_interface.md#main-window-1).

#include "context_adapter.hpp"

#include <QCoreApplication>
#include <QWidget>
#include <vector>

class Mediator;
class QPaintEvent;

class NoticePart : public QWidget {
	Q_DECLARE_TR_FUNCTIONS(NoticePart)

public:
	explicit NoticePart(Mediator& aMediator);

	// Hides itself if nothing was reported.
	void Show(const std::vector<QuestionReport>& aReports);

protected:
	void paintEvent(QPaintEvent* aEvent) override;

private:
	Mediator& myMediator;
	std::vector<QuestionReport> myReports;
};
