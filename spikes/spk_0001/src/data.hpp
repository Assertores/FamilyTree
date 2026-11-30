#pragma once

// Reads a Data Folder with the Library, and gives out Family Trees.

#include <map>
#include <string>
#include <vector>

struct FT_Context;

struct Family {
	std::vector<long long> parents;
	std::vector<long long> children;
};

struct Tree {
	long long selected = 0;
	std::map<long long, std::string> names;
	// From 0 at the top, without gaps.
	std::map<long long, int> rows;
	std::vector<Family> families;
	int rowCount = 0;
};

class Data {
public:
	explicit Data(const std::string& aFolder);
	~Data();
	Data(const Data&) = delete;
	Data& operator=(const Data&) = delete;

	std::vector<long long> Persons() const;
	// A negative Distance is unlimited.
	Tree FamilyTree(long long aPerson, int aDistance) const;
	// Every Person and every Family, also those that are not connected.
	Tree WholeData() const;

private:
	void PrivAdd(Tree& aTree, long long aPerson) const;
	void PrivFinish(Tree& aTree) const;

	FT_Context* myContext = nullptr;
};
