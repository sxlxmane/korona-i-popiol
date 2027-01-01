#pragma once

#include "Widgets/SCompoundWidget.h"

class AKoronaSterowanie;

/** Mapa królestwa na pergaminie (M): królowie, budowle, krainy i bogactwa. Kółko zbliża, przeciągnięcie przesuwa. */
class SKoronaMapa : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKoronaMapa) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AKoronaSterowanie>, Sterowanie)
	SLATE_END_ARGS()
	void Construct(const FArguments& A);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& K) override;
private:
	TWeakObjectPtr<AKoronaSterowanie> S;
};
