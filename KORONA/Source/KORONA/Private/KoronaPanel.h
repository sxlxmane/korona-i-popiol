#pragma once

#include "Widgets/SCompoundWidget.h"

class AKoronaSterowanie;
class AKoronaPogoda;

/** Panel pogody i pory dnia (klawisz P). Pisze wprost do AKoronaPogoda, więc działa w trakcie gry. */
class SKoronaPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKoronaPanel) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AKoronaPogoda>, Pogoda)
		SLATE_ARGUMENT(TWeakObjectPtr<AKoronaSterowanie>, Sterowanie)
		SLATE_EVENT(FSimpleDelegate, Zamknij)
	SLATE_END_ARGS()
	void Construct(const FArguments& A);

private:
	TSharedRef<SWidget> Miejsca(TWeakObjectPtr<AKoronaSterowanie> S);
	TWeakObjectPtr<AKoronaPogoda> Pogoda;
};
