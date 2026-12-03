#pragma once

// Lays its items out in lines, like words, and gives the last one the rest of its line.

#include <QLayout>
#include <QLayoutItem>
#include <QRect>
#include <QSize>
#include <Qt>
#include <memory>
#include <vector>

class FlowLayout : public QLayout {
public:
	using QLayout::QLayout;

	void addItem(QLayoutItem* aItem) override;
	[[nodiscard]] int count() const override;
	[[nodiscard]] QLayoutItem* itemAt(int aIndex) const override;
	QLayoutItem* takeAt(int aIndex) override;

	[[nodiscard]] Qt::Orientations expandingDirections() const override { return {}; }
	[[nodiscard]] bool hasHeightForWidth() const override { return true; }
	[[nodiscard]] int heightForWidth(int aWidth) const override;
	[[nodiscard]] QSize minimumSize() const override;
	[[nodiscard]] QSize sizeHint() const override { return minimumSize(); }
	void setGeometry(const QRect& aRectangle) override;

private:
	// Returns the height that the items take. Only moves them if aMove.
	[[nodiscard]] int PrivArrange(const QRect& aRectangle, bool aMove) const;

	std::vector<std::unique_ptr<QLayoutItem>> myItems;
};
