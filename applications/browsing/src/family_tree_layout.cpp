#include "family_tree_layout.hpp"

#include "family_tree_layout/graph.hpp"
#include "family_tree_layout/lines.hpp"
#include "family_tree_layout/ordering.hpp"
#include "family_tree_layout/spacing.hpp"

#include <functional>
#include <optional>
#include <vector>

std::optional<FamilyTreeLayout>
LayOutFamilyTree(const FamilyTreeInput& aTree, const std::function<bool()>& aIsCancelled) {
	if (aTree.persons.empty()) {
		return FamilyTreeLayout();
	}
	const family_tree_layout::Graph graph = family_tree_layout::BuildGraph(aTree);
	const std::optional<family_tree_layout::Order> order =
		family_tree_layout::MakeOrder(graph, aIsCancelled);
	if (!order) {
		return std::nullopt;
	}
	const std::vector<double> centers = family_tree_layout::Space(graph, *order);
	return family_tree_layout::Draw(aTree, graph, centers);
}
