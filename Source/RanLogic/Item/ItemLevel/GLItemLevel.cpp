
#include "pch.h"

#include "../../../SigmaCore/Lua/MinLua.h"
#include "../../../SigmaCore/Util/SystemInfo.h"

#include "../../../EngineLib/Common/SUBPATH.h"
#include "../../../EngineLib/G-Logic/GLogic.h"

#include "../../../RanLogic/GLogicDataMan.h"

#include "./GLItemLevel.h"
#include "GLItemLevelValidate.h"

#include <atomic>
#include <vector>

namespace {
std::atomic<unsigned long long> itemLevelGeneration(0);
unsigned long long nextItemLevelGeneration = 0;
}

unsigned long long GLItemLevelMan::ValidatedGeneration() const
{
    return itemLevelGeneration.load(std::memory_order_acquire);
}

bool GLItemLevelMan::LoadData ()
{
	// Initialize Lua;
	itemLevelGeneration.store(0, std::memory_order_release);
    sc::lua_init();
    struct LuaCleanup
    {
        ~LuaCleanup() { sc::lua_destroyState(); }
    } cleanup;
    int loadedItemLevels = 0;
    bool tiersSeen[EMITEM_LEVEL_NSIZE] = {};
    SINFO_BYITEMLEVEL staged[EMITEM_LEVEL_NSIZE];

	std::string strFullPath( GLOGIC::GetPath() );
	strFullPath.append( GLogicData::GetInstance().GetItemLevelFileName() );

	std::auto_ptr< sc::BaseStream > pStream(
		GLOGIC::openfile_basestream(
		GLOGIC::UseLogicZipFile(),
		GLogicData::GetInstance().GetGlogicZipFile(),
		strFullPath.c_str(), 
		GLogicData::GetInstance().GetItemLevelFileName().c_str(), 
		EMBYTECRYPT_NONE,
		GLOGIC::UseLogicPackFile() ) );

	if ( NULL == pStream.get() )		
	{
		sc::writeLogError(
			sc::string::format(
			"GLItemLevelMan::LoadFile(), File Open %1%", strFullPath ) );

		return false;
	}

	const DWORD size = pStream->GetFileSize();
    const DWORD defaultOffset = pStream->GetDefaltOffSet();
    if (!size || size > 4u * 1024u * 1024u || defaultOffset > size)
        return false;

    // Read exactly the measured range from the beginning of the file.
    const long startOffset = -static_cast<long>(defaultOffset);
    std::vector<char> buffer(size);
    if (!pStream->SetOffSet(startOffset) ||
        !pStream->ReadBuffer(buffer.data(), size) ||
        pStream->GetfTell() != startOffset + static_cast<long>(size) ||
        !sc::lua_doBuffer(buffer.data(), buffer.size(), NULL))
        return false;


	{
		LuaPlus::LuaObject sBasicGroup =
			sc::lua_getGlobalFromName( "ItemLevel" );
		if ( !sBasicGroup.IsTable() )
			return false;

		int nItemLevel = 0;
		for ( LuaPlus::LuaTableIterator iter( sBasicGroup );
			iter; iter.Next() )
		{
			if (!iter.GetKey().IsInteger())
                return false;
            const int tier = iter.GetKey().GetInteger();
            if (tier < 1 || tier > EMITEM_LEVEL_NSIZE || tiersSeen[tier - 1])
                return false;
            nItemLevel = tier - 1;
            tiersSeen[nItemLevel] = true;

			LuaPlus::LuaObject sTempMember(iter.GetValue());
            if (!itemlevel::ValidateTier(sTempMember))
                return false;

			staged[ nItemLevel ].wMaxGrade = sc::GetIntegerByName( sTempMember, "wMaxGrade" );
			staged[ nItemLevel ].wDamageByGrade = sc::GetIntegerByName( sTempMember, "wDamageByGrade" );
			staged[ nItemLevel ].wDefenceByGrade = sc::GetIntegerByName( sTempMember, "wDefenceByGrade" );

			staged[ nItemLevel ].fDamageRateByGrade = sc::GetNumberByName( sTempMember, "fDamageRateByGrade" );
			staged[ nItemLevel ].fDefenceRateByGrade = sc::GetNumberByName( sTempMember, "fDefenceRateByGrade" );

			staged[ nItemLevel ].wMaxResist = sc::GetIntegerByName( sTempMember, "wMaxResist" );
			staged[ nItemLevel ].wFireResistByGrade = sc::GetIntegerByName( sTempMember, "wFireResistByGrade" );
			staged[ nItemLevel ].wIceResistByGrade = sc::GetIntegerByName( sTempMember, "wIceResistByGrade" );
			staged[ nItemLevel ].wElectricResistByGrade = sc::GetIntegerByName( sTempMember, "wElectricResistByGrade" );
			staged[ nItemLevel ].wPoisonResistByGrade = sc::GetIntegerByName( sTempMember, "wPoisonResistByGrade" );
			staged[ nItemLevel ].wSpiritResistByGrade = sc::GetIntegerByName( sTempMember, "wSpiritResistByGrade" );

			int i = 0;
			for ( LuaPlus::LuaTableIterator tempIter( sTempMember.GetByName( "wArrUseItemCountByHighGrade" ) );
				tempIter; tempIter.Next() )
			{
                i = tempIter.GetKey().GetInteger() - 1;
				if ( GRADE_LIMIT_MAX-GRADE_HIGH <= i )
					break;

				staged[ nItemLevel ].wArrUseItemCountByHighGrade[ i ] = sc::GetIntegerByObject( tempIter.GetValue() );
			}

			i = 0;
			for ( LuaPlus::LuaTableIterator tempIter( sTempMember.GetByName( "fArrDamageRateByHighGrade" ) );
				tempIter; tempIter.Next() )
			{
                i = tempIter.GetKey().GetInteger() - 1;
				if ( GRADE_LIMIT_MAX-GRADE_HIGH <= i )
					break;

				staged[ nItemLevel ].fArrDamageRateByHighGrade[ i ] = sc::GetNumberByObject( tempIter.GetValue() );
			}

			i = 0;
			for ( LuaPlus::LuaTableIterator tempIter( sTempMember.GetByName( "fArrDefenceRateByHighGrade" ) );
				tempIter; tempIter.Next() )
			{
                i = tempIter.GetKey().GetInteger() - 1;
				if ( GRADE_LIMIT_MAX-GRADE_HIGH <= i )
					break;

				staged[ nItemLevel ].fArrDefenceRateByHighGrade[ i ] = sc::GetNumberByObject( tempIter.GetValue() );
			}

			i = 0;
			for ( LuaPlus::LuaTableIterator tempIter( sTempMember.GetByName( "fArrSuccessRateByGrade" ) );
				tempIter; tempIter.Next() )
			{
                i = tempIter.GetKey().GetInteger() - 1;
				if ( GRADE_LIMIT_MAX <= i )
					break;

				staged[ nItemLevel ].fArrSuccessRateByGrade[ i ] = sc::GetNumberByObject( tempIter.GetValue() );
			}

			i = 0;
			for ( LuaPlus::LuaTableIterator tempIter( sTempMember.GetByName( "fArrResetRateByGrade" ) );
				tempIter; tempIter.Next() )
			{
                i = tempIter.GetKey().GetInteger() - 1;
				if ( GRADE_LIMIT_MAX <= i )
					break;

				staged[ nItemLevel ].fArrResetRateByGrade[ i ] = sc::GetNumberByObject( tempIter.GetValue() );
			}

			i = 0;
			for ( LuaPlus::LuaTableIterator tempIter( sTempMember.GetByName( "fArrTerminateRateByGrade" ) );
				tempIter; tempIter.Next() )
			{
                i = tempIter.GetKey().GetInteger() - 1;
				if ( GRADE_LIMIT_MAX <= i )
					break;

				staged[ nItemLevel ].fArrTerminateRateByGrade[ i ] = sc::GetNumberByObject( tempIter.GetValue() );
			}

			i = 0;
			for ( LuaPlus::LuaTableIterator tempIter( sTempMember.GetByName( "fArrItemOptionIncreaseRateByGrade" ) );
				tempIter; tempIter.Next() )
			{
                i = tempIter.GetKey().GetInteger() - 1;
				if ( GRADE_LIMIT_MAX <= i )
					break;

				staged[ nItemLevel ].fArrItemOptionIncreaseRateByGrade[ i ] = sc::GetNumberByObject( tempIter.GetValue() );
			}

			i = 0;
			for ( LuaPlus::LuaTableIterator tempIter( sTempMember.GetByName( "fArrItemOptionAntiResetRateByGrade" ) );
				tempIter; tempIter.Next() )
			{
                i = tempIter.GetKey().GetInteger() - 1;
				if ( GRADE_LIMIT_MAX <= i )
					break;

				staged[ nItemLevel ].fArrItemOptionAntiResetRateByGrade[ i ] = sc::GetNumberByObject( tempIter.GetValue() );
			}

			staged[ nItemLevel ].bTerminateItem = sc::GetBooleanByName( sTempMember, "bTerminateItem" );

			++loadedItemLevels;
		}
	}

	// Destroy Lua;
	if (loadedItemLevels != EMITEM_LEVEL_NSIZE)
        return false;

    for (int i = 0; i < EMITEM_LEVEL_NSIZE; ++i)
        m_sArrInfoByItemLevel[i] = staged[i];

    if (++nextItemLevelGeneration == 0)
        ++nextItemLevelGeneration;
    itemLevelGeneration.store(nextItemLevelGeneration, std::memory_order_release);
    return true;
}

const SINFO_BYITEMLEVEL& GLItemLevelMan::GetInfoByItemLevel ( const EMITEMLEVEL _emItemLevel ) const
{
	static SINFO_BYITEMLEVEL sDefault;

	if ( _emItemLevel < EMITEM_LEVEL_NORMAL || EMITEM_LEVEL_NSIZE <= _emItemLevel )
		return sDefault;

	return m_sArrInfoByItemLevel[ _emItemLevel ];
}