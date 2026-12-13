#pragma once
#include "ThaiText.h"
namespace gsfeature {
inline std::string PointUnit(){return Thai(L"\u0e1e\u0e49\u0e2d\u0e22");}
inline std::string TopupPointName(){return Thai(L"\u0e1e\u0e49\u0e2d\u0e22\u0e40\u0e15\u0e34\u0e21\u0e40\u0e07\u0e34\u0e19");}
inline std::string OnlinePointName(){return Thai(L"\u0e1e\u0e49\u0e2d\u0e22\u0e2d\u0e2d\u0e19\u0e44\u0e25\u0e19\u0e4c");}
inline bool PointCurrencyMatches(unsigned filter,unsigned currency){return filter==0||filter==currency;}
}
