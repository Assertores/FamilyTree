#pragma once

// Colors that are mixed from the palette, so that they change together with it
// (docs/requirements/req_0058.md).

#include <QColor>

// aPart of aColor, from 0 to 1, and the rest of aOther.
inline QColor
Mixed(const QColor& aColor, const QColor& aOther, float aPart) {
	const float rest = 1 - aPart;
	return QColor::fromRgbF(
		(aColor.redF() * aPart) + (aOther.redF() * rest),
		(aColor.greenF() * aPart) + (aOther.greenF() * rest),
		(aColor.blueF() * aPart) + (aOther.blueF() * rest));
}
