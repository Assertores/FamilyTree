#pragma once

// The window Warnings (docs/user_interface.md#warnings): the Questions that warned or failed while
// a Data Folder was opened, each with its Trace.

#include "context_adapter.hpp"

#include <QCoreApplication>
#include <QDialog>
#include <vector>

class QWidget;

class WarningsWindow : public QDialog {
	Q_DECLARE_TR_FUNCTIONS(WarningsWindow)

public:
	WarningsWindow(const std::vector<QuestionReport>& aReports, QWidget* aParent);
};
