// The prototype of SPK 0001. Without --png or --measure it opens a window:
//   Spike0001 DATA_FOLDER [--person ID] [--distance N|all|data] [--order NAME] [--keep]
//             [--keep-swapped] [--previous ID] [--previous-distance N] [--png FILE] [--rings] [--measure] [--rearrange] [--walk] [--distances]
// --distance data shows the whole data, also what is not connected. --keep takes the order from the
// whole data, --keep-swapped swaps from there.

#include "data.hpp"
#include "drawing.hpp"
#include "graph.hpp"
#include "ordering.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QGraphicsItem>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <chrono>
#include <clocale>
#include <functional>
#include <cstdio>
#include <cmath>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>

namespace {

constexpr int theAll = -1;
constexpr int theData = -2;

struct Wish {
	long long person = 0;
	int distance = theAll;
	Ordering ordering = Ordering::RelaxedSwapWeighted;
	bool keep = false;
	bool swap = false; // after keep
	bool shared = false;
};

struct Picture {
	Graph graph;
	Order order;
	Route route;
	Measures measures;
	OrderingStatistics statistics;
	double milliseconds = 0;
};

class Maker {
public:
	explicit Maker(const Data& aData): myData(aData) {}

	// After the weights changed.
	void Forget() { myWhole.clear(); }

	Picture Make(const Wish& aWish) {
		Picture picture;
		picture.graph = BuildGraph(
			aWish.distance == theData ? myData.WholeData()
									  : myData.FamilyTree(aWish.person, aWish.distance));
		picture.graph.tree.selected = aWish.person;
		if (aWish.keep) {
			PrivWhole(aWish.ordering); // not part of the time
		}
		const auto start = std::chrono::steady_clock::now();
		if (aWish.keep) {
			const auto& [whole, order] = PrivWhole(aWish.ordering);
			picture.order = PartOf(whole, order, picture.graph);
			if (aWish.swap) {
				picture.order = SwapFrom(picture.graph, picture.order);
			}
		} else {
			picture.order = MakeOrder(picture.graph, aWish.ordering, &picture.statistics);
		}
		picture.route = MakeRoute(picture.graph, picture.order, aWish.shared);
		const auto end = std::chrono::steady_clock::now();
		picture.milliseconds = std::chrono::duration<double, std::milli>(end - start).count();
		picture.measures = Measure(picture.graph, picture.order, picture.route);
		return picture;
	}

private:
	const std::pair<Graph, Order>& PrivWhole(Ordering aOrdering) {
		const auto found = myWhole.find(aOrdering);
		if (found != myWhole.end()) {
			return found->second;
		}
		Graph graph = BuildGraph(myData.WholeData());
		Order order = MakeOrder(graph, aOrdering);
		return myWhole[aOrdering] = {std::move(graph), std::move(order)};
	}

	const Data& myData;
	std::map<Ordering, std::pair<Graph, Order>> myWhole;
};

void
PrivPrint(const std::string& aName, const Picture& aPicture) {
	const Measures& m = aPicture.measures;
	std::printf(
		"| %-26s | %7.1f | %4d | %4d | %3d of %3d | %6.0f | %5.0f | %6d | %3d | %8.1f | %d | %d | %.2f | %d |\n",
		aName.c_str(), m.length, m.crossings, m.overlaps, m.partnersApart, m.partners, m.width,
		m.height, aPicture.statistics.swaps, aPicture.statistics.passes, aPicture.milliseconds,
		m.crossingsOfBestTracks, m.sectionsSearched,
		WeightedSum(aPicture.graph, aPicture.order), m.separated);
}

void
PrivPrintHead() {
	std::printf("| order                      |  length | crss | over | apart      |  width | heigh |  swaps | pas |       ms |\n");
	std::printf("| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |\n");
}

void
PrivSave(const QString& aFile, const Picture& aPicture, bool aRings) {
	QGraphicsScene scene;
	Draw(aPicture.graph, aPicture.route, aRings, scene);
	const double scale = std::min(1.5, 6000 / scene.sceneRect().width());
	QImage image((scene.sceneRect().size() * scale).toSize(), QImage::Format_RGB32);
	image.fill(QColor(250, 250, 250));
	QPainter painter(&image);
	painter.setRenderHint(QPainter::Antialiasing);
	scene.render(&painter);
	painter.end();
	if (!image.save(aFile)) {
		std::cerr << "cannot save " << aFile.toStdString() << '\n';
	}
}

// How much the picture changes when another member of a Family in it is selected.
void
PrivRearrange(const Data& aData, int aDistance) {
	std::printf("distance %d: pairs of Persons in a row of both pictures that change their order\n", aDistance);
	for (Ordering ordering : {Ordering::Simple, Ordering::Averaging, Ordering::Dot, Ordering::DotSwapPartners, Ordering::Layered, Ordering::LayeredSwapWeighted}) {
		for (bool keep : {false, true}) {
			Maker maker(aData);
			long long pairs = 0;
			long long changed = 0;
			double worst = 0;
			int crossings = 0;
			double length = 0;
			int pictures = 0;
			std::map<long long, Picture> made;
			for (long long person : aData.Persons()) {
				made[person] = maker.Make({person, aDistance, ordering, keep});
				crossings += made[person].measures.crossings;
				length += made[person].measures.length;
				++pictures;
			}
			for (const auto& [person, picture] : made) {
				const auto positions = [](const Picture& aPicture) {
					std::map<long long, std::pair<int, double>> result;
					for (std::size_t n = 0; n < aPicture.graph.nodes.size(); ++n) {
						const Node& node = aPicture.graph.nodes[n];
						if (!node.IsConnection()) {
							result[node.person] = {node.row, aPicture.route.x[n]};
						}
					}
					return result;
				};
				const auto before = positions(picture);
				std::set<long long> near;
				for (const Family& family : picture.graph.tree.families) {
					std::set<long long> members(family.parents.begin(), family.parents.end());
					members.insert(family.children.begin(), family.children.end());
					if (members.count(person) != 0) {
						near.insert(members.begin(), members.end());
					}
				}
				near.erase(person);
				for (long long other : near) {
					const auto after = positions(made.at(other));
					long long p = 0;
					long long c = 0;
					for (auto a = before.begin(); a != before.end(); ++a) {
						const auto a2 = after.find(a->first);
						if (a2 == after.end()) {
							continue;
						}
						for (auto b = std::next(a); b != before.end(); ++b) {
							const auto b2 = after.find(b->first);
							if (b2 == after.end() || a->second.first != b->second.first
								|| a2->second.first != b2->second.first) {
								continue;
							}
							++p;
							c += static_cast<int>(
								(a->second.second < b->second.second)
								!= (a2->second.second < b2->second.second));
						}
					}
					pairs += p;
					changed += c;
					if (p > 0) {
						worst = std::max(worst, static_cast<double>(c) / static_cast<double>(p));
					}
				}
			}
			std::string name;
			for (const auto& [o, n] : Orderings()) {
				if (o == ordering) {
					name = n;
				}
			}
			std::printf(
				"| %-26s | %s | %5.1f %% of %lld | worst %3.0f %% | crossings per picture %.2f | length per picture %.2f |\n",
				name.c_str(), keep ? "whole data" : "fresh     ",
				pairs > 0 ? 100.0 * static_cast<double>(changed) / static_cast<double>(pairs) : 0.0,
				pairs, 100 * worst, static_cast<double>(crossings) / pictures, length / pictures);
		}
	}
}

// Where the Persons of two pictures stand.
struct Moved {
	long long pairs = 0;
	long long changed = 0; // pairs in one row of both pictures that change their order

	double Share() const {
		return pairs > 0 ? static_cast<double>(changed) / static_cast<double>(pairs) : 0;
	}
};

Moved
PrivCompare(const Picture& aBefore, const Picture& aAfter, double aSign) {
	std::map<long long, std::pair<int, double>> before;
	for (std::size_t n = 0; n < aBefore.graph.nodes.size(); ++n) {
		const Node& node = aBefore.graph.nodes[n];
		if (!node.IsConnection()) {
			before[node.person] = {node.row, aBefore.route.x[n]};
		}
	}
	std::map<int, std::vector<std::pair<double, double>>> rows;
	for (std::size_t n = 0; n < aAfter.graph.nodes.size(); ++n) {
		const Node& node = aAfter.graph.nodes[n];
		const auto found = before.find(node.person);
		if (!node.IsConnection() && found != before.end()) {
			rows[node.row].emplace_back(found->second.second, aSign * aAfter.route.x[n]);
		}
	}
	Moved moved;
	for (const auto& [row, persons] : rows) {
		for (std::size_t i = 0; i < persons.size(); ++i) {
			for (std::size_t j = i + 1; j < persons.size(); ++j) {
				++moved.pairs;
				moved.changed += static_cast<int>(
					(persons[i].first < persons[j].first) != (persons[i].second < persons[j].second));
			}
		}
	}
	return moved;
}

// Walks from Person to Person, each a member of a Family of the one before, as a family member would;
// what each way to make the next picture rearranges, and how good its pictures are.
void
PrivWalk(const Data& aData, int aDistance, Ordering aOrdering) {
	const std::vector<std::string> names = {
		"fresh", "fresh, mirrored if that fits", "whole data", "previous, only inserted",
		"previous, swap-weighted", "previous, or fresh if 20 % better",
		"whole data, swapped"};
	const std::vector<long long> persons = aData.Persons();
	constexpr int theWalks = 5;
	constexpr int theSteps = 20;
	for (std::size_t way = 0; way < names.size(); ++way) {
		Maker maker(aData);
		std::mt19937 random(7);
		double shares = 0;
		double worst = 0;
		long long crossings = 0;
		long long apart = 0;
		double length = 0;
		double sum = 0;
		double milliseconds = 0;
		double slowest = 0;
		int steps = 0;
		double lastSums = 0; // of the last five steps of the walks
		int lastSteps = 0;
		for (int walk = 0; walk < theWalks; ++walk) {
			long long person = persons[random() % persons.size()];
			Picture picture = maker.Make({person, aDistance, aOrdering, way == 2 || way == 6, way == 6});
			for (int step = 0; step < theSteps; ++step) {
				std::set<long long> near;
				for (const Family& family : picture.graph.tree.families) {
					std::set<long long> members(family.parents.begin(), family.parents.end());
					members.insert(family.children.begin(), family.children.end());
					if (members.count(person) != 0) {
						near.insert(members.begin(), members.end());
					}
				}
				near.erase(person);
				if (near.empty()) {
					break;
				}
				person = *std::next(near.begin(), static_cast<long>(random() % near.size()));
				Picture next = maker.Make(
					{person, aDistance, aOrdering, way == 2 || way == 6, way == 6});
				if (way >= 3 && way <= 5) {
					const auto start = std::chrono::steady_clock::now();
					const Order order = way == 3
						? StartFromPrevious(picture.graph, picture.route.x, next.graph)
						: SwapFromPrevious(picture.graph, picture.route.x, next.graph);
					const auto end = std::chrono::steady_clock::now();
					const double took =
						std::chrono::duration<double, std::milli>(end - start).count();
					const bool keepsFresh = way == 5
						&& WeightedSum(next.graph, next.order)
							< 0.8 * WeightedSum(next.graph, order);
					next.milliseconds = way == 5 ? next.milliseconds + took : took;
					if (!keepsFresh) {
						next.order = order;
						next.route = MakeRoute(next.graph, next.order);
						next.measures = Measure(next.graph, next.order, next.route);
					}
				}
				Moved moved = PrivCompare(picture, next, 1);
				if (way == 1) {
					const Moved mirrored = PrivCompare(picture, next, -1);
					if (mirrored.changed < moved.changed) {
						moved = mirrored;
						for (std::vector<int>& row : next.order) {
							std::reverse(row.begin(), row.end());
						}
						next.route = MakeRoute(next.graph, next.order);
						next.measures = Measure(next.graph, next.order, next.route);
					}
				}
				shares += moved.Share();
				worst = std::max(worst, moved.Share());
				crossings += next.measures.crossings;
				apart += next.measures.partnersApart;
				length += next.measures.length;
				const double weighted = WeightedSum(next.graph, next.order);
				sum += weighted;
				if (step >= theSteps - 5) {
					lastSums += weighted;
					++lastSteps;
				}
				milliseconds += next.milliseconds;
				slowest = std::max(slowest, next.milliseconds);
				++steps;
				picture = std::move(next);
			}
		}
		std::printf(
			"| %s | %.2f | %.0f | %.3f | %.3f | %.2f | %.2f | %.2f | %.1f | %.0f |\n",
			names[way].c_str(), 100 * shares / steps, 100 * worst,
			static_cast<double>(crossings) / steps, static_cast<double>(apart) / steps,
			length / steps, sum / steps, lastSums / lastSteps, milliseconds / steps, slowest);
	}
}

// How far the Persons near the selected one move to the side in the window, when the selected one
// stays where it is. Near is what a window shows that is zoomed in, a few boxes to each side.
std::pair<double, int>
PrivShift(const Picture& aBefore, const Picture& aAfter) {
	constexpr double thePitch = 156;
	constexpr double theNear = 5;
	const auto positions = [](const Picture& aPicture) {
		std::map<long long, std::pair<double, int>> result;
		for (std::size_t n = 0; n < aPicture.graph.nodes.size(); ++n) {
			const Node& node = aPicture.graph.nodes[n];
			if (!node.IsConnection()) {
				result[node.person] = {aPicture.route.x[n] / thePitch, node.row};
			}
		}
		return result;
	};
	const auto before = positions(aBefore);
	const auto after = positions(aAfter);
	const long long selected = aAfter.graph.tree.selected;
	double sum = 0;
	int count = 0;
	for (const auto& [person, place] : before) {
		const auto found = after.find(person);
		const double from = place.first - before.at(selected).first;
		if (person == selected || found == after.end() || std::abs(from) > theNear
			|| std::abs(place.second - before.at(selected).second) > 2) {
			continue;
		}
		sum += std::abs(found->second.first - after.at(selected).first - from);
		++count;
	}
	return {sum, count};
}

// The Distance of one Person goes up from 0 until the whole Family Graph is shown, and down again;
// what each way to make the next picture rearranges, and how good its pictures are.
void
PrivDistances(const Data& aData, Ordering aOrdering) {
	const std::vector<std::string> names = {"fresh", "fresh, mirrored if that fits", "previous, swapped", "whole data",
		"whole data, swapped"};
	struct Sum {
		int steps = 0;
		double changed = 0;
		double worst = 0;
		double shift = 0;
		long long shifted = 0;
		long long crossings = 0;
		long long apart = 0;
		double length = 0;
		double milliseconds = 0;
		double slowest = 0;
		long long persons = 0;
		double returned = 0; // the pairs that differ from the picture of the same Distance on the way up
	};
	constexpr int theLast = 30;
	for (std::size_t way = 0; way < names.size(); ++way) {
		std::map<std::pair<bool, int>, Sum> sums; // down, the Distance after the step
		Maker maker(aData);
		const std::vector<long long> persons = aData.Persons();
		for (std::size_t p = 0; p < persons.size(); p += 10) {
			std::vector<Picture> up = {maker.Make({persons[p], 0, aOrdering, way >= 3, way == 4})};
			Picture current = up.front();
			const auto step = [&](int aDistance, bool aDown) {
				Picture next = maker.Make({persons[p], aDistance, aOrdering, way >= 3, way == 4});
				if (!aDown && next.graph.nodes.size() == current.graph.nodes.size()) {
					return false;
				}
				if (way == 2) {
					const auto start = std::chrono::steady_clock::now();
					next.order = SwapFromPrevious(current.graph, current.route.x, next.graph);
					next.route = MakeRoute(next.graph, next.order);
					const auto end = std::chrono::steady_clock::now();
					next.milliseconds =
						std::chrono::duration<double, std::milli>(end - start).count();
					next.measures = Measure(next.graph, next.order, next.route);
				}
				Moved moved = PrivCompare(current, next, 1);
				if (way == 1) {
					const Moved mirrored = PrivCompare(current, next, -1);
					if (mirrored.changed < moved.changed) {
						moved = mirrored;
						for (std::vector<int>& row : next.order) {
							std::reverse(row.begin(), row.end());
						}
						next.route = MakeRoute(next.graph, next.order);
						next.measures = Measure(next.graph, next.order, next.route);
					}
				}
				Sum& sum = sums[{aDown, aDistance}];
				++sum.steps;
				sum.changed += moved.Share();
				sum.worst = std::max(sum.worst, moved.Share());
				const auto [shift, shifted] = PrivShift(current, next);
				sum.shift += shift;
				sum.shifted += shifted;
				sum.crossings += next.measures.crossings;
				sum.apart += next.measures.partnersApart;
				sum.length += next.measures.length;
				sum.milliseconds += next.milliseconds;
				sum.slowest = std::max(sum.slowest, next.milliseconds);
				sum.persons += static_cast<long long>(next.graph.tree.rows.size());
				if (aDown) {
					sum.returned += PrivCompare(up[aDistance], next, 1).Share();
				}
				current = std::move(next);
				return true;
			};
			for (int distance = 1; distance <= theLast && step(distance, false); ++distance) {
				up.push_back(current);
			}
			for (int distance = static_cast<int>(up.size()) - 2; distance >= 0; --distance) {
				step(distance, true);
			}
		}
		for (const auto& [key, s] : sums) {
			const double n = s.steps;
			std::printf(
				"| %s | %s | %d | %d | %.1f | %.2f | %.0f | %.2f | %.2f | %.2f | %.1f | %.1f | %.0f | %.2f |\n",
				names[way].c_str(), key.first ? "down" : "up", key.second, s.steps,
				static_cast<double>(s.persons) / n, 100 * s.changed / n, 100 * s.worst,
				s.shifted > 0 ? s.shift / static_cast<double>(s.shifted) : 0.0,
				static_cast<double>(s.crossings) / n, static_cast<double>(s.apart) / n,
				s.length / n, s.milliseconds / n, s.slowest, 100 * s.returned / n);
		}
	}
}

class View : public QGraphicsView {
public:
	using QGraphicsView::QGraphicsView;
	std::function<void(long long)> onPerson;

protected:
	void wheelEvent(QWheelEvent* aEvent) override {
		const double factor = std::pow(1.0015, aEvent->angleDelta().y());
		scale(factor, factor);
	}
	void mousePressEvent(QMouseEvent* aEvent) override {
		myPress = aEvent->pos();
		QGraphicsView::mousePressEvent(aEvent);
	}
	void mouseReleaseEvent(QMouseEvent* aEvent) override {
		QGraphicsView::mouseReleaseEvent(aEvent);
		if ((aEvent->pos() - myPress).manhattanLength() > 5) {
			return;
		}
		const QGraphicsItem* item = itemAt(aEvent->pos());
		if (item != nullptr && item->data(0).isValid()) {
			const long long person = item->data(0).toLongLong();
			// The items are gone as soon as the picture changes.
			QMetaObject::invokeMethod(this, [this, person] { onPerson(person); }, Qt::QueuedConnection);
		}
	}

private:
	QPoint myPress;
};

int
PrivShow(QApplication& aApplication, Maker& aMaker, Wish aWish) {
	QWidget window;
	window.setWindowTitle("SPK 0001");
	auto* layout = new QVBoxLayout(&window);
	auto* bar = new QHBoxLayout;
	layout->addLayout(bar);
	auto* orders = new QComboBox;
	for (const auto& [ordering, name] : Orderings()) {
		orders->addItem(QString::fromStdString(name));
	}
	orders->setCurrentIndex(static_cast<int>(aWish.ordering));
	auto* distance = new QSpinBox;
	distance->setRange(theData, 20);
	distance->setValue(aWish.distance);
	auto* keep = new QCheckBox("order of the whole data");
	keep->setChecked(aWish.keep);
	auto* shared = new QCheckBox("one line per Person");
	shared->setChecked(aWish.shared);
	auto* partners = new QDoubleSpinBox;
	partners->setValue(TheWeights().partners);
	auto* crossings = new QDoubleSpinBox;
	crossings->setValue(TheWeights().crossings);
	auto* rings = new QCheckBox("mark crossings");
	auto* fit = new QCheckBox("fit into the window");
	fit->setChecked(true);
	auto* numbers = new QLabel;
	bar->addWidget(new QLabel("Order"));
	bar->addWidget(orders);
	bar->addWidget(new QLabel("Distance (-1: all connected, -2: whole data)"));
	bar->addWidget(distance);
	bar->addWidget(keep);
	bar->addWidget(shared);
	bar->addWidget(new QLabel("Weights: Partners"));
	bar->addWidget(partners);
	bar->addWidget(new QLabel("crossings"));
	bar->addWidget(crossings);
	bar->addWidget(rings);
	bar->addWidget(fit);
	bar->addWidget(numbers, 1);
	QGraphicsScene scene;
	auto* view = new View(&scene);
	view->setRenderHint(QPainter::Antialiasing);
	view->setDragMode(QGraphicsView::ScrollHandDrag);
	layout->addWidget(view, 1);
	const auto show = [&] {
		aWish.ordering = static_cast<Ordering>(orders->currentIndex());
		aWish.distance = distance->value();
		aWish.keep = keep->isChecked();
		aWish.shared = shared->isChecked();
		TheWeights() = {partners->value(), crossings->value()};
		aMaker.Forget();
		const Picture picture = aMaker.Make(aWish);
		Draw(picture.graph, picture.route, rings->isChecked(), scene);
		numbers->setText(QString("length %1, crossings %2, %3 ms")
							 .arg(picture.measures.length, 0, 'f', 1)
							 .arg(picture.measures.crossings)
							 .arg(picture.milliseconds, 0, 'f', 0));
		if (fit->isChecked()) {
			view->fitInView(scene.sceneRect(), Qt::KeepAspectRatio);
		}
	};
	view->onPerson = [&](long long aPerson) {
		aWish.person = aPerson;
		show();
	};
	QObject::connect(orders, &QComboBox::currentIndexChanged, &window, show);
	QObject::connect(distance, &QSpinBox::valueChanged, &window, show);
	QObject::connect(keep, &QCheckBox::toggled, &window, show);
	QObject::connect(shared, &QCheckBox::toggled, &window, show);
	QObject::connect(partners, &QDoubleSpinBox::valueChanged, &window, show);
	QObject::connect(crossings, &QDoubleSpinBox::valueChanged, &window, show);
	QObject::connect(rings, &QCheckBox::toggled, &window, show);
	QObject::connect(fit, &QCheckBox::toggled, &window, show);
	window.resize(1500, 900);
	window.show();
	QMetaObject::invokeMethod(&window, show, Qt::QueuedConnection);
	return aApplication.exec();
}

int
PrivRun(int aCount, char** aArguments) {
	QApplication application(aCount, aArguments);
	std::setlocale(LC_NUMERIC, "C");
	const QStringList arguments = QApplication::arguments();
	if (arguments.size() < 2) {
		std::cerr << "the Data Folder is missing\n";
		return 1;
	}
	const Data data(arguments[1].toStdString());
	Maker maker(data);
	Wish wish;
	wish.person = data.Persons().front();
	QString png;
	bool measure = false;
	QStringList only;
	long long previous = -1;
	int previousDistance = -1;
	bool rearrange = false;
	bool walk = false;
	bool distances = false;
	bool rings = false;
	for (int i = 2; i < arguments.size(); ++i) {
		const QString name = arguments[i];
		const auto value = [&] { return arguments.value(++i); };
		if (name == "--person") {
			wish.person = value().toLongLong();
		} else if (name == "--distance") {
			const QString text = value();
			wish.distance = text == "all" ? theAll : text == "data" ? theData : text.toInt();
		} else if (name == "--order") {
			const std::string text = value().toStdString();
			bool found = false;
			for (const auto& [ordering, orderingName] : Orderings()) {
				if (orderingName == text) {
					wish.ordering = ordering;
					found = true;
				}
			}
			if (!found) {
				std::cerr << "unknown order " << text << '\n';
				return 1;
			}
		} else if (name == "--partners") {
			TheWeights().partners = value().toDouble();
		} else if (name == "--crossings") {
			TheWeights().crossings = value().toDouble();
		} else if (name == "--moves") {
			TheAnnealingEffort().moves = value().toLongLong();
		} else if (name == "--previous") {
			previous = value().toLongLong();
		} else if (name == "--walk") {
			walk = true;
		} else if (name == "--distances") {
			distances = true;
		} else if (name == "--interlaced") {
			Ports() = PortStyle::Interlaced;
		} else if (name == "--centered") {
			Ports() = PortStyle::Centered;
		} else if (name == "--shared") {
			wish.shared = true;
		} else if (name == "--only") {
			only = value().split(',');
		} else if (name == "--keep") {
			wish.keep = true;
		} else if (name == "--keep-swapped") {
			wish.keep = true;
			wish.swap = true;
		} else if (name == "--previous-distance") {
			previousDistance = value().toInt();
		} else if (name == "--png") {
			png = value();
		} else if (name == "--rings") {
			rings = true;
		} else if (name == "--measure") {
			measure = true;
		} else if (name == "--rearrange") {
			rearrange = true;
		} else {
			std::cerr << "unknown argument " << name.toStdString() << '\n';
			return 1;
		}
	}
	if (walk) {
		PrivWalk(data, wish.distance, wish.ordering);
		return 0;
	}
	if (distances) {
		PrivDistances(data, wish.ordering);
		return 0;
	}
	if (rearrange) {
		PrivRearrange(data, wish.distance);
		return 0;
	}
	if (measure) {
		PrivPrintHead();
		for (const auto& [ordering, name] : Orderings()) {
			if (!only.isEmpty() && !only.contains(QString::fromStdString(name))) {
				continue;
			}
			wish.ordering = ordering;
			PrivPrint(name, maker.Make(wish));
		}
		return 0;
	}
	if (!png.isEmpty()) {
		Picture picture = maker.Make(wish);
		if (previous >= 0 || previousDistance >= 0) {
			Wish before = wish;
			if (previous >= 0) {
				before.person = previous;
			} else {
				before.distance = previousDistance;
			}
			const Picture old = maker.Make(before);
			picture.order = SwapFromPrevious(old.graph, old.route.x, picture.graph);
			picture.route = MakeRoute(picture.graph, picture.order);
			picture.measures = Measure(picture.graph, picture.order, picture.route);
			std::printf("changed %.1f %%\n", 100 * PrivCompare(old, picture, 1).Share());
		}
		PrivPrintHead();
		PrivPrint(png.toStdString(), picture);
		PrivSave(png, picture, rings);
		return 0;
	}
	return PrivShow(application, maker, wish);
}

} // namespace

int
main(int aCount, char** aArguments) {
	try {
		return PrivRun(aCount, aArguments);
	} catch (const std::exception& error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
