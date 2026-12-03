#pragma once

// The main window of the Browsing Application (docs/user_interface.md#start,
// docs/user_interface.md#main-window-1): the only part of it that the Mediator knows. Owns the
// other parts, and hands them what the Mediator tells it to show.

#include "context_adapter.hpp"
#include "selection.hpp"

#include <QCoreApplication>
#include <QMainWindow>
#include <vector>

class DetailsPart;
class FamilyTreePart;
class MediaPart;
class Mediator;
class NavigationPart;
class NoticePart;
class PlayerPart;
class QStackedWidget;
class QTabWidget;
class QWidget;
class RelationsPart;
class SearchPart;

class MainWindow : public QMainWindow {
	Q_DECLARE_TR_FUNCTIONS(MainWindow)

public:
	explicit MainWindow(Mediator& aMediator);

	// Everything of the Data Folder before is gone.
	void ShowDataFolder(const std::vector<QuestionReport>& aReports);
	void Show(const Selection& aSelection);

private:
	void PrivAddMenus();
	QWidget* PrivNewStart();
	QWidget* PrivNewContent();

	Mediator& myMediator;
	NoticePart* myNotice;
	NavigationPart* myNavigation;
	SearchPart* mySearch;
	RelationsPart* myRelations;
	FamilyTreePart* myFamilyTree;
	DetailsPart* myDetails;
	PlayerPart* myPlayer;
	MediaPart* myMedia;
	// The parts that share the space beside the Details.
	QTabWidget* myTabs;
	// The start, until a Data Folder is open, and then the parts.
	QStackedWidget* myPages;
};
