#include "main_window.hpp"

#include "commands.hpp"
#include "context_adapter.hpp"
#include "mediator.hpp"
#include "person.hpp"
#include "selection.hpp"
#include "widgets/details_part.hpp"
#include "widgets/family_tree_part.hpp"
#include "widgets/focus_scroller.hpp"
#include "widgets/navigation_part.hpp"
#include "widgets/notice_part.hpp"
#include "widgets/relations_part.hpp"
#include "widgets/search_part.hpp"

#include <QKeySequence>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QSplitter>
#include <QStackedWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>
#include <Qt>
#include <optional>
#include <vector>

MainWindow::MainWindow(Mediator& aMediator)
	: myMediator(aMediator)
	, myNotice(new NoticePart(aMediator))
	, myNavigation(new NavigationPart(aMediator))
	, mySearch(new SearchPart(aMediator))
	, myRelations(new RelationsPart(aMediator))
	, myFamilyTree(new FamilyTreePart(aMediator))
	, myDetails(new DetailsPart)
	, myTabs(new QTabWidget)
	, myPages(new QStackedWidget) {
	new FocusScroller(this);
	setWindowTitle(tr("Family Tree"));
	PrivAddMenus();
	myPages->addWidget(PrivNewStart());
	myPages->addWidget(PrivNewContent());
	setCentralWidget(myPages);
	constexpr int width = 1200;
	constexpr int height = 800;
	resize(width, height);
}

void
MainWindow::ShowDataFolder(const std::vector<QuestionReport>& aReports) {
	myNotice->Show(aReports);
	mySearch->Clear();
	myFamilyTree->Clear();
	myTabs->setCurrentWidget(mySearch);
	myPages->setCurrentIndex(1);
	// Where the user goes on; the button of the start, which had the focus, is gone.
	mySearch->setFocus();
}

void
MainWindow::Show(const Selection& aSelection) {
	myNavigation->Show(aSelection);
	mySearch->ShowSelected(aSelection);
	myRelations->Show(aSelection.selected);
	myFamilyTree->Show(
		aSelection.selected.has_value() ? std::optional<PersonId>(aSelection.selected->person.id)
										: std::nullopt);
	myDetails->Show(aSelection.selected);
}

void
MainWindow::PrivAddMenus() {
	QMenu* file = menuBar()->addMenu(tr("File"));
	file->addAction(tr("Open Data Folder …"), QKeySequence(Qt::CTRL | Qt::Key_O), this, [this] {
		OpenCommand command;
		myMediator.Execute(command);
	});
	QMenu* help = menuBar()->addMenu(tr("Help"));
	help->addAction(tr("About …"), this, [this] {
		AboutCommand command;
		myMediator.Execute(command);
	});
}

QWidget*
MainWindow::PrivNewStart() {
	auto* start = new QWidget;
	auto* layout = new QVBoxLayout(start);
	auto* open = new QPushButton(tr("Open Data Folder …"));
	connect(open, &QPushButton::clicked, this, [this] {
		OpenCommand command;
		myMediator.Execute(command);
	});
	layout->addWidget(open, 0, Qt::AlignCenter);
	return start;
}

QWidget*
MainWindow::PrivNewContent() {
	myTabs->addTab(mySearch, tr("Search"));
	myTabs->addTab(myRelations, tr("Relations"));
	myTabs->addTab(myFamilyTree, tr("Family Tree"));
	auto* beside = new QSplitter(Qt::Horizontal);
	beside->addWidget(myTabs);
	beside->addWidget(myDetails);
	// The tabs get the room that becomes free.
	beside->setStretchFactor(0, 1);
	beside->setStretchFactor(1, 0);
	beside->setChildrenCollapsible(false);
	constexpr int tabsWidth = 820;
	constexpr int detailsWidth = 360;
	beside->setSizes({tabsWidth, detailsWidth});

	auto* content = new QWidget;
	auto* layout = new QVBoxLayout(content);
	layout->addWidget(myNotice);
	layout->addWidget(myNavigation);
	layout->addWidget(beside, 1);
	return content;
}
