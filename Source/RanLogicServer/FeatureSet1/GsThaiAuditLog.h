#pragma once
// Thai Audit Log (UTF-8 BOM daily CSV in <ExeDir>\LogTH\GSLogTH_YYYYMMDD.csv +
// optional async Unicode NVARCHAR insert into RanLogS1.dbo.GSServerLogTH).
// Pure ASCII source with UTF-8 escapes so MSVC codepage never corrupts Thai text.

#include "../Database/DBAction/DbAction.h"
#include "../Database/DbManager.h"
#include "../FieldServer/GLGaeaServer.h"
#include "../../RanLogic/Item/GLITEMLMT.h"
#include <windows.h>
#include <atomic>
#include <cstdio>
#include <ctime>
#include <mutex>
#include <string>
#include <vector>

namespace gsthaiaudit {

namespace txt {
inline const char* CSV_HEADER() { return "\xE0\xB9\x80\xE0\xB8\xA7\xE0\xB8\xA5\xE0\xB8\xB2,\xE0\xB8\xAB\xE0\xB8\xA1\xE0\xB8\xA7\xE0\xB8\x94\xE0\xB8\xAB\xE0\xB8\xA1\xE0\xB8\xB9\xE0\xB9\x88,\xE0\xB8\xA3\xE0\xB8\xAB\xE0\xB8\xB1\xE0\xB8\xAA\xE0\xB8\x95\xE0\xB8\xB1\xE0\xB8\xA7\xE0\xB8\xA5\xE0\xB8\xB0\xE0\xB8\x84\xE0\xB8\xA3,\xE0\xB8\x8A\xE0\xB8\xB7\xE0\xB9\x88\xE0\xB8\xAD\xE0\xB8\x95\xE0\xB8\xB1\xE0\xB8\xA7\xE0\xB8\xA5\xE0\xB8\xB0\xE0\xB8\x84\xE0\xB8\xA3,\xE0\xB9\x81\xE0\xB8\x9C\xE0\xB8\x99\xE0\xB8\x97\xE0\xB8\xB5\xE0\xB9\x88,\xE0\xB8\xA3\xE0\xB8\xB2\xE0\xB8\xA2\xE0\xB8\xA5\xE0\xB8\xB0\xE0\xB9\x80\xE0\xB8\xAD\xE0\xB8\xB5\xE0\xB8\xA2\xE0\xB8\x94"; }
inline const char* CAT_LOGIN() { return "\xE0\xB9\x80\xE0\xB8\x82\xE0\xB9\x89\xE0\xB8\xB2\xE0\xB9\x80\xE0\xB8\x81\xE0\xB8\xA1"; }
inline const char* CAT_LOGOUT() { return "\xE0\xB8\xAD\xE0\xB8\xAD\xE0\xB8\x81\xE0\xB8\x88\xE0\xB8\xB2\xE0\xB8\x81\xE0\xB9\x80\xE0\xB8\x81\xE0\xB8\xA1"; }
inline const char* CAT_AUTOSAVE() { return "\xE0\xB8\x81\xE0\xB8\xB1\xE0\xB8\x99\xE0\xB9\x82\xE0\xB8\xA3\xE0\xB8\xA5\xE0\xB9\x81\xE0\xB8\x9A\xE0\xB9\x87\xE0\xB8\x84"; }
inline const char* CAT_SAVE_ERR() { return "\xE0\xB9\x81\xE0\xB8\x88\xE0\xB9\x89\xE0\xB8\x87\xE0\xB9\x80\xE0\xB8\x95\xE0\xB8\xB7\xE0\xB8\xAD\xE0\xB8\x99\xE0\xB9\x80\xE0\xB8\x8B\xE0\xB8\x9F"; }
inline const char* CAT_ITEM() { return "\xE0\xB9\x84\xE0\xB8\xAD\xE0\xB9\x80\xE0\xB8\x97\xE0\xB9\x87\xE0\xB8\xA1"; }
inline const char* CAT_MONEY() { return "\xE0\xB9\x80\xE0\xB8\x87\xE0\xB8\xB4\xE0\xB8\x99\xE0\xB9\x83\xE0\xB8\x99\xE0\xB9\x80\xE0\xB8\x81\xE0\xB8\xA1"; }
inline const char* CAT_UPGRADE() { return "\xE0\xB8\x95\xE0\xB8\xB5\xE0\xB8\x9A\xE0\xB8\xA7\xE0\xB8\x81/\xE0\xB8\xAD\xE0\xB8\xB1\xE0\xB8\x9B\xE0\xB9\x80\xE0\xB8\x81\xE0\xB8\xA3\xE0\xB8\x94"; }
inline const char* CAT_REBIRTH() { return "\xE0\xB8\x88\xE0\xB8\xB8\xE0\xB8\x95\xE0\xB8\xB4"; }
inline const char* CAT_GM() { return "\xE0\xB8\x84\xE0\xB8\xB3\xE0\xB8\xAA\xE0\xB8\xB1\xE0\xB9\x88\xE0\xB8\x87 GM"; }
inline const char* CAT_AIFARM() { return "AI \xE0\xB8\x9F\xE0\xB8\xB2\xE0\xB8\xA3\xE0\xB9\x8C\xE0\xB8\xA1"; }
inline const char* ROUTE_CHAR() { return "\xE0\xB9\x81\xE0\xB8\xA5\xE0\xB8\x81\xE0\xB9\x80\xE0\xB8\x9B\xE0\xB8\xA5\xE0\xB8\xB5\xE0\xB9\x88\xE0\xB8\xA2\xE0\xB8\x99\xE0\xB8\x9C\xE0\xB8\xB9\xE0\xB9\x89\xE0\xB9\x80\xE0\xB8\xA5\xE0\xB9\x88\xE0\xB8\x99"; }
inline const char* ROUTE_GROUND() { return "\xE0\xB8\x97\xE0\xB8\xB4\xE0\xB9\x89\xE0\xB8\x87/\xE0\xB9\x80\xE0\xB8\x81\xE0\xB9\x87\xE0\xB8\x9A\xE0\xB8\x88\xE0\xB8\xB2\xE0\xB8\x81\xE0\xB8\x9E\xE0\xB8\xB7\xE0\xB9\x89\xE0\xB8\x99"; }
inline const char* ROUTE_SHOP() { return "\xE0\xB8\x8B\xE0\xB8\xB7\xE0\xB9\x89\xE0\xB8\xAD-\xE0\xB8\x82\xE0\xB8\xB2\xE0\xB8\xA2\xE0\xB8\xA3\xE0\xB9\x89\xE0\xB8\xB2\xE0\xB8\x99\xE0\xB8\x84\xE0\xB9\x89\xE0\xB8\xB2"; }
inline const char* ROUTE_USER_INVEN() { return "\xE0\xB8\x84\xE0\xB8\xA5\xE0\xB8\xB1\xE0\xB8\x87\xE0\xB8\x95\xE0\xB8\xB1\xE0\xB8\xA7\xE0\xB8\xA5\xE0\xB8\xB0\xE0\xB8\x84\xE0\xB8\xA3"; }
inline const char* ROUTE_DELETE() { return "\xE0\xB8\xA5\xE0\xB8\x9A/\xE0\xB9\x83\xE0\xB8\x8A\xE0\xB9\x89\xE0\xB8\x87\xE0\xB8\xB2\xE0\xB8\x99\xE0\xB9\x84\xE0\xB8\xAD\xE0\xB9\x80\xE0\xB8\x97\xE0\xB9\x87\xE0\xB8\xA1"; }
inline const char* ROUTE_CLUB() { return "\xE0\xB8\x84\xE0\xB8\xA5\xE0\xB8\xB1\xE0\xB8\x87\xE0\xB8\x81\xE0\xB8\xB4\xE0\xB8\xA5\xE0\xB8\x94\xE0\xB9\x8C"; }
inline const char* ROUTE_CLUB_INCOME() { return "\xE0\xB8\xA3\xE0\xB8\xB2\xE0\xB8\xA2\xE0\xB9\x84\xE0\xB8\x94\xE0\xB9\x89\xE0\xB8\x81\xE0\xB8\xB4\xE0\xB8\xA5\xE0\xB8\x94\xE0\xB9\x8C"; }
inline const char* ROUTE_MIX() { return "\xE0\xB8\x9C\xE0\xB8\xAA\xE0\xB8\xA1\xE0\xB9\x84\xE0\xB8\xAD\xE0\xB9\x80\xE0\xB8\x97\xE0\xB9\x87\xE0\xB8\xA1"; }
inline const char* ROUTE_PK_DROP() { return "\xE0\xB8\x94\xE0\xB8\xA3\xE0\xB8\xAD\xE0\xB8\x9B\xE0\xB8\x88\xE0\xB8\xB2\xE0\xB8\x81 PK"; }
inline const char* ROUTE_CONSIGN() { return "\xE0\xB8\x95\xE0\xB8\xA5\xE0\xB8\xB2\xE0\xB8\x94\xE0\xB8\x9D\xE0\xB8\xB2\xE0\xB8\x81\xE0\xB8\x82\xE0\xB8\xB2\xE0\xB8\xA2"; }
inline const char* ROUTE_POST() { return "\xE0\xB8\x88\xE0\xB8\x94\xE0\xB8\xAB\xE0\xB8\xA1\xE0\xB8\xB2\xE0\xB8\xA2"; }
inline const char* ROUTE_EXCHANGE() { return "\xE0\xB9\x81\xE0\xB8\xA5\xE0\xB8\x81\xE0\xB9\x80\xE0\xB8\x9B\xE0\xB8\xA5\xE0\xB8\xB5\xE0\xB9\x88\xE0\xB8\xA2\xE0\xB8\x99 NPC"; }
inline const char* ROUTE_DECOMPOSE() { return "\xE0\xB9\x81\xE0\xB8\xA2\xE0\xB8\x81\xE0\xB8\xAA\xE0\xB9\x88\xE0\xB8\xA7\xE0\xB8\x99\xE0\xB9\x84\xE0\xB8\xAD\xE0\xB9\x80\xE0\xB8\x97\xE0\xB9\x87\xE0\xB8\xA1"; }
inline const char* ROUTE_OTHER() { return "\xE0\xB8\xAD\xE0\xB8\xB7\xE0\xB9\x88\xE0\xB8\x99\xE0\xB9\x86"; }
inline const char* LBL_LEVEL() { return "\xE0\xB9\x80\xE0\xB8\xA5\xE0\xB9\x80\xE0\xB8\xA7\xE0\xB8\xA5"; }
inline const char* LBL_MONEY() { return "\xE0\xB9\x80\xE0\xB8\x87\xE0\xB8\xB4\xE0\xB8\x99"; }
inline const char* LBL_INVEN() { return "\xE0\xB8\x82\xE0\xB8\xAD\xE0\xB8\x87\xE0\xB9\x83\xE0\xB8\x99\xE0\xB8\x81\xE0\xB8\xA3\xE0\xB8\xB0\xE0\xB9\x80\xE0\xB8\x9B\xE0\xB9\x8B\xE0\xB8\xB2"; }
inline const char* LBL_ITEMS() { return "\xE0\xB8\x8A\xE0\xB8\xB4\xE0\xB9\x89\xE0\xB8\x99"; }
inline const char* LBL_AUTOSAVE_OK() { return "\xE0\xB8\x9A\xE0\xB8\xB1\xE0\xB8\x99\xE0\xB8\x97\xE0\xB8\xB6\xE0\xB8\x81\xE0\xB8\x82\xE0\xB9\x89\xE0\xB8\xAD\xE0\xB8\xA1\xE0\xB8\xB9\xE0\xB8\xA5\xE0\xB8\xAD\xE0\xB8\xB1\xE0\xB8\x95\xE0\xB9\x82\xE0\xB8\x99\xE0\xB8\xA1\xE0\xB8\xB1\xE0\xB8\x95\xE0\xB8\xB4\xE0\xB8\x97\xE0\xB8\xB8\xE0\xB8\x81 2 \xE0\xB8\x99\xE0\xB8\xB2\xE0\xB8\x97\xE0\xB8\xB5 (\xE0\xB8\x81\xE0\xB8\xB1\xE0\xB8\x99\xE0\xB9\x82\xE0\xB8\xA3\xE0\xB8\xA5\xE0\xB9\x81\xE0\xB8\x9A\xE0\xB9\x87\xE0\xB8\x84)"; }
inline const char* LBL_SAVE_FAIL() { return "\xE0\xB8\x9A\xE0\xB8\xB1\xE0\xB8\x99\xE0\xB8\x97\xE0\xB8\xB6\xE0\xB8\x81\xE0\xB8\x82\xE0\xB9\x89\xE0\xB8\xAD\xE0\xB8\xA1\xE0\xB8\xB9\xE0\xB8\xA5\xE0\xB8\x95\xE0\xB8\xB1\xE0\xB8\xA7\xE0\xB8\xA5\xE0\xB8\xB0\xE0\xB8\x84\xE0\xB8\xA3\xE0\xB8\xA5\xE0\xB8\x87 SQL \xE0\xB8\xA5\xE0\xB9\x89\xE0\xB8\xA1\xE0\xB9\x80\xE0\xB8\xAB\xE0\xB8\xA5\xE0\xB8\xA7!"; }
inline const char* LBL_JOIN_GAME() { return "\xE0\xB9\x80\xE0\xB8\x82\xE0\xB9\x89\xE0\xB8\xB2\xE0\xB8\xAA\xE0\xB8\xB9\xE0\xB9\x88\xE0\xB9\x80\xE0\xB8\x8B\xE0\xB8\xB4\xE0\xB8\xA3\xE0\xB9\x8C\xE0\xB8\x9F\xE0\xB9\x80\xE0\xB8\xA7\xE0\xB8\xAD\xE0\xB8\xA3\xE0\xB9\x8C\xE0\xB9\x80\xE0\xB8\x81\xE0\xB8\xA1"; }
inline const char* LBL_LEAVE_GAME() { return "\xE0\xB8\xAD\xE0\xB8\xAD\xE0\xB8\x81\xE0\xB8\x88\xE0\xB8\xB2\xE0\xB8\x81\xE0\xB9\x80\xE0\xB8\x8B\xE0\xB8\xB4\xE0\xB8\xA3\xE0\xB9\x8C\xE0\xB8\x9F\xE0\xB9\x80\xE0\xB8\xA7\xE0\xB8\xAD\xE0\xB8\xA3\xE0\xB9\x8C\xE0\xB9\x81\xE0\xB8\xA5\xE0\xB8\xB0\xE0\xB8\x9A\xE0\xB8\xB1\xE0\xB8\x99\xE0\xB8\x97\xE0\xB8\xB6\xE0\xB8\x81\xE0\xB8\x82\xE0\xB9\x89\xE0\xB8\xAD\xE0\xB8\xA1\xE0\xB8\xB9\xE0\xB8\xA5"; }
inline const char* LBL_ITEM_ID() { return "\xE0\xB9\x84\xE0\xB8\xAD\xE0\xB9\x80\xE0\xB8\x97\xE0\xB9\x87\xE0\xB8\xA1"; }
inline const char* LBL_QTY() { return "\xE0\xB8\x88\xE0\xB8\xB3\xE0\xB8\x99\xE0\xB8\xA7\xE0\xB8\x99"; }
inline const char* LBL_FROM() { return "\xE0\xB8\x88\xE0\xB8\xB2\xE0\xB8\x81"; }
inline const char* LBL_TO() { return "\xE0\xB9\x84\xE0\xB8\x9B\xE0\xB8\xA2\xE0\xB8\xB1\xE0\xB8\x87"; }
inline const char* LBL_AMOUNT() { return "\xE0\xB8\xA2\xE0\xB8\xAD\xE0\xB8\x94\xE0\xB9\x80\xE0\xB8\x87\xE0\xB8\xB4\xE0\xB8\x99"; }
inline const char* LBL_UPGRADE_DETAIL() { return "\xE0\xB8\xAD\xE0\xB8\xB1\xE0\xB8\x9B\xE0\xB9\x80\xE0\xB8\x81\xE0\xB8\xA3\xE0\xB8\x94/\xE0\xB8\x95\xE0\xB8\xB5\xE0\xB8\x9A\xE0\xB8\xA7\xE0\xB8\x81\xE0\xB9\x84\xE0\xB8\xAD\xE0\xB9\x80\xE0\xB8\x97\xE0\xB9\x87\xE0\xB8\xA1"; }
inline const char* LBL_ATK() { return "\xE0\xB8\x95\xE0\xB8\xB5\xE0\xB8\x9A\xE0\xB8\xA7\xE0\xB8\x81\xE0\xB9\x82\xE0\xB8\x88\xE0\xB8\xA1\xE0\xB8\x95\xE0\xB8\xB5"; }
inline const char* LBL_DEF() { return "\xE0\xB8\x95\xE0\xB8\xB5\xE0\xB8\x9A\xE0\xB8\xA7\xE0\xB8\x81\xE0\xB8\x9B\xE0\xB9\x89\xE0\xB8\xAD\xE0\xB8\x87\xE0\xB8\x81\xE0\xB8\xB1\xE0\xB8\x99"; }
inline const char* LBL_REBIRTH_CARD() { return "\xE0\xB8\x88\xE0\xB8\xB8\xE0\xB8\x95\xE0\xB8\xB4\xE0\xB8\x94\xE0\xB9\x89\xE0\xB8\xA7\xE0\xB8\xA2\xE0\xB8\x9A\xE0\xB8\xB1\xE0\xB8\x95\xE0\xB8\xA3\xE0\xB8\xAA\xE0\xB8\xB3\xE0\xB9\x80\xE0\xB8\xA3\xE0\xB9\x87\xE0\xB8\x88 \xE0\xB8\xA3\xE0\xB8\xAD\xE0\xB8\x9A\xE0\xB8\x97\xE0\xB8\xB5\xE0\xB9\x88"; }
inline const char* LBL_REBIRTH_PAID() { return "\xE0\xB8\x88\xE0\xB8\xB8\xE0\xB8\x95\xE0\xB8\xB4\xE0\xB8\x94\xE0\xB9\x89\xE0\xB8\xA7\xE0\xB8\xA2\xE0\xB8\x9E\xE0\xB9\x89\xE0\xB8\xAD\xE0\xB8\xA2\xE0\xB8\x95\xE0\xB9\x8C\xE0\xB8\xAA\xE0\xB8\xB3\xE0\xB9\x80\xE0\xB8\xA3\xE0\xB9\x87\xE0\xB8\x88 \xE0\xB8\xA3\xE0\xB8\xAD\xE0\xB8\x9A\xE0\xB8\x97\xE0\xB8\xB5\xE0\xB9\x88"; }
inline const char* LBL_GM_ITEM() { return "\xE0\xB9\x80\xE0\xB8\xAA\xE0\xB8\x81\xE0\xB9\x84\xE0\xB8\xAD\xE0\xB9\x80\xE0\xB8\x97\xE0\xB9\x87\xE0\xB8\xA1"; }
inline const char* LBL_GM_MONEY() { return "\xE0\xB9\x80\xE0\xB8\xAA\xE0\xB8\x81\xE0\xB9\x80\xE0\xB8\x87\xE0\xB8\xB4\xE0\xB8\x99"; }
inline const char* LBL_GM_KICK() { return "\xE0\xB9\x80\xE0\xB8\x95\xE0\xB8\xB0\xE0\xB8\x9C\xE0\xB8\xB9\xE0\xB9\x89\xE0\xB9\x80\xE0\xB8\xA5\xE0\xB9\x88\xE0\xB8\x99"; }
inline const char* LBL_AI_SPAWN() { return "\xE0\xB9\x80\xE0\xB8\xAA\xE0\xB8\x81 AI \xE0\xB8\x9F\xE0\xB8\xB2\xE0\xB8\xA3\xE0\xB9\x8C\xE0\xB8\xA1"; }
inline const char* LBL_AI_DESPAWN() { return "\xE0\xB9\x80\xE0\xB8\x81\xE0\xB9\x87\xE0\xB8\x9A AI \xE0\xB8\x9F\xE0\xB8\xB2\xE0\xB8\xA3\xE0\xB9\x8C\xE0\xB8\xA1"; }
inline const char* LBL_AI_SAVE_ERR() { return "\xE0\xB9\x80\xE0\xB8\x8B\xE0\xB8\x9F AI \xE0\xB8\x9F\xE0\xB8\xB2\xE0\xB8\xA3\xE0\xB9\x8C\xE0\xB8\xA1\xE0\xB8\xA5\xE0\xB9\x89\xE0\xB8\xA1\xE0\xB9\x80\xE0\xB8\xAB\xE0\xB8\xA5\xE0\xB8\xA7"; }
inline const char* LBL_AI_POTION() { return "\xE0\xB9\x80\xE0\xB8\x95\xE0\xB8\xB4\xE0\xB8\xA1\xE0\xB8\xA2\xE0\xB8\xB2\xE0\xB8\x96\xE0\xB8\xB2\xE0\xB8\xA7\xE0\xB8\xA3 (111/12) \xE0\xB8\xAD\xE0\xB8\xB1\xE0\xB8\x95\xE0\xB9\x82\xE0\xB8\x99\xE0\xB8\xA1\xE0\xB8\xB1\xE0\xB8\x95\xE0\xB8\xB4"; }
} // namespace txt

inline std::string Cp874ToUtf8(const char* text) {
    if (!text || !text[0]) return std::string();
    // If already valid UTF-8 with multibyte sequences, keep as-is; otherwise decode Windows-874 (Thai).
    int wlen = MultiByteToWideChar(874, 0, text, -1, NULL, 0);
    if (wlen <= 1) return std::string(text);
    std::vector<wchar_t> wide(static_cast<size_t>(wlen), 0);
    MultiByteToWideChar(874, 0, text, -1, wide.data(), wlen);
    int ulen = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wlen - 1, NULL, 0, NULL, NULL);
    if (ulen <= 0) return std::string(text);
    std::string out(static_cast<size_t>(ulen), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), wlen - 1, &out[0], ulen, NULL, NULL);
    return out;
}

inline std::string Utf8ToSqlNvarcharHex(const std::string& utf8, size_t maxChars) {
    if (utf8.empty()) return "N''";
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), NULL, 0);
    if (wlen <= 0) return "N''";
    std::vector<wchar_t> wide(static_cast<size_t>(wlen), 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), wide.data(), wlen);
    size_t count = static_cast<size_t>(wlen);
    if (count > maxChars) count = maxChars;
    static const char HEX[] = "0123456789ABCDEF";
    std::string sql;
    sql.reserve(32 + count * 4);
    sql += "CONVERT(NVARCHAR(";
    char buf[16];
    _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%u", static_cast<unsigned>(maxChars));
    sql += buf;
    sql += "),0x";
    for (size_t i = 0; i < count; ++i) {
        const unsigned short ch = static_cast<unsigned short>(wide[i]);
        const unsigned char lo = static_cast<unsigned char>(ch & 0xFF);
        const unsigned char hi = static_cast<unsigned char>((ch >> 8) & 0xFF);
        sql.push_back(HEX[(lo >> 4) & 0xF]);
        sql.push_back(HEX[lo & 0xF]);
        sql.push_back(HEX[(hi >> 4) & 0xF]);
        sql.push_back(HEX[hi & 0xF]);
    }
    sql += ")";
    return sql;
}

inline std::string EscapeCsv(const std::string& s) {
    bool needQuote = false;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == ',' || s[i] == '"' || s[i] == '\r' || s[i] == '\n') { needQuote = true; break; }
    }
    if (!needQuote) return s;
    std::string out;
    out.reserve(s.size() + 4);
    out.push_back('"');
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '"') out += "\"\"";
        else if (s[i] == '\r' || s[i] == '\n') out.push_back(' ');
        else out.push_back(s[i]);
    }
    out.push_back('"');
    return out;
}

inline const char* RouteLabelThai(EMITEM_ROUTE route) {
    switch (route) {
    case ITEM_ROUTE_CHAR: return txt::ROUTE_CHAR();
    case ITEM_ROUTE_GROUND: return txt::ROUTE_GROUND();
    case ITEM_ROUTE_SHOP: return txt::ROUTE_SHOP();
    case ITEM_ROUTE_USER_INVEN: return txt::ROUTE_USER_INVEN();
    case ITEM_ROUTE_DELETE: return txt::ROUTE_DELETE();
    case ITEM_ROUTE_CLUB: return txt::ROUTE_CLUB();
    case MONEY_ROUTE_CLUB_INCOME: return txt::ROUTE_CLUB_INCOME();
    case ITEM_ROUTE_ITEM_MIX: return txt::ROUTE_MIX();
    case ITEM_ROUTE_PK_DROP: return txt::ROUTE_PK_DROP();
    case ITEM_ROUTE_CONSIGMENT_SALE:
    case ITEM_ROUTE_CONSIGMENT_SENDBACK: return txt::ROUTE_CONSIGN();
    case ITEM_ROUTE_POST: return txt::ROUTE_POST();
    case ITEM_ROUTE_EXCHANGE: return txt::ROUTE_EXCHANGE();
    case ITEM_ROUTE_DECOMPOSE: return txt::ROUTE_DECOMPOSE();
    default: return txt::ROUTE_OTHER();
    }
}

class ThaiSqlLogAction : public db::DbAction {
    std::string m_category;
    DWORD m_chaNum;
    std::string m_chaName;
    std::string m_mapId;
    std::string m_detail;
public:
    ThaiSqlLogAction(const std::string& category, DWORD chaNum, const std::string& chaName,
                     const std::string& mapId, const std::string& detail)
        : m_category(category), m_chaNum(chaNum), m_chaName(chaName), m_mapId(mapId), m_detail(detail) {}

    int Execute(NetServer*) override {
        if (!m_pDbManager) return sc::db::DB_OK;
        std::string sql;
        sql.reserve(512);
        sql += "IF OBJECT_ID(N'dbo.GSServerLogTH',N'U') IS NOT NULL "
               "INSERT INTO dbo.GSServerLogTH(LogTime,Category,ChaNum,ChaName,MapID,Detail) VALUES(GETDATE(),";
        sql += Utf8ToSqlNvarcharHex(m_category, 40);
        sql += ",";
        char numBuf[32];
        _snprintf_s(numBuf, sizeof(numBuf), _TRUNCATE, "%lu", static_cast<unsigned long>(m_chaNum));
        sql += numBuf;
        sql += ",";
        sql += Utf8ToSqlNvarcharHex(m_chaName, 40);
        sql += ",";
        sql += Utf8ToSqlNvarcharHex(m_mapId, 24);
        sql += ",";
        sql += Utf8ToSqlNvarcharHex(m_detail, 450);
        sql += ");";
        m_pDbManager->ExecuteSqlLogDb(sql);
        return sc::db::DB_OK;
    }
};

class FileLogger {
    std::mutex m_lock;
    std::string m_dir;

    static std::string ResolveLogDir() {
        char exePath[MAX_PATH] = {};
        const DWORD len = GetModuleFileNameA(NULL, exePath, MAX_PATH);
        std::string dir(exePath, len);
        const size_t slash = dir.find_last_of("\\/");
        if (slash != std::string::npos) dir.resize(slash + 1);
        else dir.clear();
        dir += "LogTH";
        CreateDirectoryA(dir.c_str(), NULL);
        return dir;
    }

    FileLogger() { m_dir = ResolveLogDir(); }

public:
    static FileLogger& Get() {
        static FileLogger instance;
        return instance;
    }

    void Write(const std::string& category, DWORD chaNum, const std::string& chaNameUtf8,
               const std::string& mapId, const std::string& detailUtf8) {
        std::lock_guard<std::mutex> guard(m_lock);
        time_t now = std::time(NULL);
        struct tm localTm = {};
        localtime_s(&localTm, &now);

        char dateBuf[16];
        _snprintf_s(dateBuf, sizeof(dateBuf), _TRUNCATE, "%04d%02d%02d",
                    localTm.tm_year + 1900, localTm.tm_mon + 1, localTm.tm_mday);
        char timeBuf[32];
        _snprintf_s(timeBuf, sizeof(timeBuf), _TRUNCATE, "%04d-%02d-%02d %02d:%02d:%02d",
                    localTm.tm_year + 1900, localTm.tm_mon + 1, localTm.tm_mday,
                    localTm.tm_hour, localTm.tm_min, localTm.tm_sec);

        const std::string path = m_dir + "\\GSLogTH_" + dateBuf + ".csv";
        const bool existed = (GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES);

        HANDLE hFile = CreateFileA(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                   NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile == INVALID_HANDLE_VALUE) return;

        DWORD written = 0;
        if (!existed) {
            static const unsigned char BOM[3] = { 0xEF, 0xBB, 0xBF };
            WriteFile(hFile, BOM, 3, &written, NULL);
            std::string hdr = std::string(txt::CSV_HEADER()) + "\r\n";
            WriteFile(hFile, hdr.c_str(), static_cast<DWORD>(hdr.size()), &written, NULL);
        }

        char chaBuf[32];
        _snprintf_s(chaBuf, sizeof(chaBuf), _TRUNCATE, "%lu", static_cast<unsigned long>(chaNum));

        std::string line;
        line.reserve(256);
        line += timeBuf; line.push_back(',');
        line += EscapeCsv(category); line.push_back(',');
        line += chaBuf; line.push_back(',');
        line += EscapeCsv(chaNameUtf8); line.push_back(',');
        line += EscapeCsv(mapId); line.push_back(',');
        line += EscapeCsv(detailUtf8);
        line += "\r\n";
        WriteFile(hFile, line.c_str(), static_cast<DWORD>(line.size()), &written, NULL);
        CloseHandle(hFile);
    }
};

inline std::string FormatMapId(const SNATIVEID& mapId) {
    char buf[24];
    _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%u/%u",
                static_cast<unsigned>(mapId.Mid()), static_cast<unsigned>(mapId.Sid()));
    return std::string(buf);
}

inline void Record(GLGaeaServer* server, const char* categoryUtf8, DWORD chaNum,
                   const char* chaNameRawCp874, const SNATIVEID& mapId,
                   const std::string& detailUtf8, bool writeSql = true) {
    const std::string cat(categoryUtf8 ? categoryUtf8 : "");
    const std::string nameUtf8 = Cp874ToUtf8(chaNameRawCp874);
    const std::string mapStr = FormatMapId(mapId);
    FileLogger::Get().Write(cat, chaNum, nameUtf8, mapStr, detailUtf8);
    if (writeSql && server) {
        server->AddLogAdoJob(db::DbActionPtr(
            new ThaiSqlLogAction(cat, chaNum, nameUtf8, mapStr, detailUtf8)));
    }
}

inline void RecordUtf8Name(GLGaeaServer* server, const char* categoryUtf8, DWORD chaNum,
                           const std::string& chaNameUtf8, const SNATIVEID& mapId,
                           const std::string& detailUtf8, bool writeSql = true) {
    const std::string cat(categoryUtf8 ? categoryUtf8 : "");
    const std::string mapStr = FormatMapId(mapId);
    FileLogger::Get().Write(cat, chaNum, chaNameUtf8, mapStr, detailUtf8);
    if (writeSql && server) {
        server->AddLogAdoJob(db::DbActionPtr(
            new ThaiSqlLogAction(cat, chaNum, chaNameUtf8, mapStr, detailUtf8)));
    }
}

} // namespace gsthaiaudit
