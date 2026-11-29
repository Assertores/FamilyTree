#pragma once

// The slider that sets how many of the entries of a search must match
// (docs/user_interface.md#main-window-1).

#include <QCoreApplication>
#include <QString>
#include <QWidget>
#include <cstddef>

class QLabel;
class QSlider;

class MustMatch : public QWidget {
	Q_DECLARE_TR_FUNCTIONS(MustMatch)

public:
	explicit MustMatch(const QString& aLabel);

	// Stays at the last step if it stands there.
	void SetEntryCount(std::size_t aCount);
	// How many entries must match at least.
	[[nodiscard]] std::size_t Minimum() const;

private:
	void PrivUpdateText();

	std::size_t myCount = 0;
	QLabel* myText;
	QSlider* mySlider;
};
