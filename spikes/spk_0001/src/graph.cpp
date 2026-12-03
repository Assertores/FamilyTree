#include "graph.hpp"

#include <algorithm>
#include <map>
#include <set>

static constexpr double theCardWidth = 130;
static constexpr double theConnectionWidth = 20;

Graph
BuildGraph(Tree aTree) {
	Graph graph;
	graph.tree = std::move(aTree);
	const Tree& tree = graph.tree;
	graph.rows.resize(tree.rowCount);
	graph.sectionNets.resize(tree.rowCount);
	std::map<long long, int> nodeOf;
	for (const auto& [person, row] : tree.rows) {
		Node node;
		node.person = person;
		node.row = row;
		node.width = theCardWidth;
		nodeOf[person] = static_cast<int>(graph.nodes.size());
		graph.rows[row].push_back(nodeOf[person]);
		graph.nodes.push_back(node);
	}
	std::set<std::pair<int, int>> partners;
	for (int f = 0; f < static_cast<int>(tree.families.size()); ++f) {
		const Family& family = tree.families[f];
		const int top = tree.rows.at(family.parents.front());
		int bottom = top + 1;
		for (long long child : family.children) {
			bottom = std::max(bottom, tree.rows.at(child));
		}
		std::vector<int> upper;
		for (long long parent : family.parents) {
			upper.push_back(nodeOf.at(parent));
		}
		for (std::size_t i = 0; i < upper.size(); ++i) {
			for (std::size_t j = i + 1; j < upper.size(); ++j) {
				partners.insert(std::minmax(upper[i], upper[j]));
			}
		}
		for (int section = top; section < bottom; ++section) {
			Net net;
			net.family = f;
			net.section = section;
			net.upper = upper;
			for (long long child : family.children) {
				if (tree.rows.at(child) == section + 1) {
					net.lower.push_back(nodeOf.at(child));
				}
			}
			upper.clear();
			if (section + 1 < bottom) {
				Node node;
				node.family = f;
				node.row = section + 1;
				node.width = theConnectionWidth;
				const int index = static_cast<int>(graph.nodes.size());
				graph.rows[node.row].push_back(index);
				graph.nodes.push_back(node);
				net.lower.push_back(index);
				upper.push_back(index);
			}
			const int index = static_cast<int>(graph.nets.size());
			for (int node : net.upper) {
				graph.nodes[node].netsBelow.push_back(index);
			}
			for (int node : net.lower) {
				graph.nodes[node].netsAbove.push_back(index);
			}
			graph.sectionNets[section].push_back(index);
			graph.nets.push_back(net);
		}
	}
	graph.partners.assign(partners.begin(), partners.end());
	return graph;
}
