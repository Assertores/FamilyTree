#include "dot.hpp"

#include <QProcess>
#include <QStringList>

#include <algorithm>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

static std::string
PrivSource(const Graph& aGraph) {
	constexpr double thePixelsPerInch = 72;
	std::ostringstream out;
	// More effort than by default.
	out << "digraph {\nnode [shape=box, label=\"\", fixedsize=true, height=0.5];\n"
		<< "splines=false; nodesep=0.3; mclimit=20; nslimit=20; searchsize=200;\n";
	for (std::size_t n = 0; n < aGraph.nodes.size(); ++n) {
		out << "n" << n << " [width=" << aGraph.nodes[n].width / thePixelsPerInch << "];\n";
	}
	for (std::size_t row = 0; row < aGraph.rows.size(); ++row) {
		// An invisible chain of one node per row keeps the rows where they are.
		out << "r" << row << " [style=invis, width=0.01];\n{ rank=same; r" << row << ";";
		for (int node : aGraph.rows[row]) {
			out << " n" << node << ";";
		}
		out << " }\n{ rank=same;";
		for (int net : aGraph.sectionNets[row]) {
			out << " f" << net << " [shape=point, width=0.05];";
		}
		out << " }\n";
		if (row > 0) {
			out << "r" << row - 1 << " -> r" << row << " [style=invis, weight=0, minlen=2];\n";
		}
	}
	for (std::size_t net = 0; net < aGraph.nets.size(); ++net) {
		for (int node : aGraph.nets[net].upper) {
			out << "n" << node << " -> f" << net << ";\n";
		}
		for (int node : aGraph.nets[net].lower) {
			out << "f" << net << " -> n" << node << ";\n";
		}
	}
	out << "}\n";
	return out.str();
}

Order
MakeDotOrder(const Graph& aGraph) {
	QProcess dot;
	dot.start("dot", {"-Tplain"});
	if (!dot.waitForStarted()) {
		throw std::runtime_error("Graphviz dot is missing");
	}
	dot.write(QByteArray::fromStdString(PrivSource(aGraph)));
	dot.closeWriteChannel();
	constexpr int theLimit = 60000;
	if (!dot.waitForFinished(theLimit) || dot.exitStatus() != QProcess::NormalExit
		|| dot.exitCode() != 0) {
		throw std::runtime_error("Graphviz dot failed");
	}
	std::istringstream in(dot.readAllStandardOutput().toStdString());
	std::map<int, double> x;
	std::string line;
	while (std::getline(in, line)) {
		std::istringstream words(line);
		std::string kind;
		std::string name;
		double at = 0;
		words >> kind >> name >> at;
		if (kind == "node" && name[0] == 'n') {
			x[std::stoi(name.substr(1))] = at;
		}
	}
	Order order = aGraph.rows;
	for (std::vector<int>& row : order) {
		std::sort(row.begin(), row.end(), [&](int a, int b) { return x.at(a) < x.at(b); });
	}
	return order;
}
