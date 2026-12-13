#include "pch.h"
#include "../../SigmaCore/Xml/2.5.2/tinyxml.h"
//#include "../../SigmaCore/Xml/2.5.3/tinyxml.h"
#include "../../SigmaCore/String/StringUtils.h"
#include "../../SigmaCore/File/StringFile.h"
#include "../../SigmaCore/Log/LogMan.h"
#include "../../RanLogic/RANPARAM.h"
#include "GameTextLoader.h"

#include <algorithm>
#include <set>
#include "../Common/StlFunctions.h"

#include "RanXMLParser.h"
#include "RanXMLTextSafe.h"


// ----------------------------------------------------------------------------
#include "../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

namespace NS_TEXT_LOADER
{
	BOOL bServer = FALSE;
	int	g_nTestMsgBox = 0;	// Test Code

//////////////////////////////////////////////////////////////////////////////////////
//	private
	BOOL Analyze_Sentense ( const CHAR * szFileName, sc::CStringFile& StrFile, CString& strLine,
							CStringArray& StrArray, STRFLAG& mapFlags )
	{
		GASSERT( szFileName );

		//	무결성 검사
		if ( StrArray.GetCount () < 2 )
		{
			CString str;
			str.Format ( "Syntax Error : [%s]", strLine );
			MessageBox ( NULL, str, szFileName, MB_OK );
			return FALSE;
		}

		//	카운트
		CString strLineCount = StrArray.GetAt ( 2 );
		const int LineCount = atoi ( strLineCount.GetString() );
		const CString strCRLF = "\r\n";
		CString strBuffer;
        int i = 0;
		for ( ; i < LineCount && StrFile.GetNextLine(strLine); i++ )
		{
			strBuffer += strLine;

			//	마지막줄이 아닌경우,
			//	자동으로 개행문자를 붙여준다.
			if ( (LineCount - 1) != i ) strBuffer += strCRLF;
		}

		if ( i != LineCount )
		{
			CString str;
			str.Format ( "It's short of data for lines you made : [%s]", strLine );
			MessageBox ( NULL, str, szFileName, MB_OK );
			return FALSE;
		}

		//	데이타 만들기
		CStringArray* pNewStrArray = new CStringArray;
		pNewStrArray->Add ( strBuffer );

		//	알맞은 id위치에 데이터 집어 넣기
		CString StrMark = StrArray.GetAt ( 1 );
		mapFlags[std::string(StrMark.GetString())] = pNewStrArray;	

		return TRUE;
	}

	BOOL Analyze_Numeric ( const CHAR * szFileName, sc::CStringFile& StrFile, CString& strLine,
							CStringArray& StrArray, STRFLAG& mapFlags )
	{
		GASSERT( szFileName );

		//	무결성 검사
		if ( StrArray.GetCount () < 2 )
		{
			CString str;
			str.Format ( "Syntax Error : [%s]", strLine );
			MessageBox ( NULL, str, szFileName, MB_OK );
			return FALSE;
		}

		StrFile.GetNextLine(strLine);

		//	데이타 만들기
		CStringArray* pNewStrArray = new CStringArray;

		STRUTIL::ClearSeparator ();
		STRUTIL::RegisterSeparator ( "," );
		STRUTIL::StringSeparate ( strLine, *pNewStrArray );

		//	카운트
		CString strColumnCount = StrArray.GetAt ( 2 );
		const int ColumnCount = atoi ( strColumnCount.GetString() );	

		if ( pNewStrArray->GetCount() != ColumnCount )
		{
			CString str;
			str.Format ( "It's short of data for lines you made : [%s]", strLine );
			MessageBox ( NULL, str, szFileName, MB_OK );
			SAFE_DELETE ( pNewStrArray );
			return FALSE;
		}

		//	알맞은 id위치에 데이터 집어 넣기
		CString StrMark = StrArray.GetAt ( 1 );
		mapFlags.insert(STRFLAG_VALUE(std::string(StrMark.GetString()), pNewStrArray));

		return TRUE;
	}
								
	BOOL Analyze_Word ( const CHAR * szFileName, sc::CStringFile& StrFile, CString& strLine,
						CStringArray& StrArray, STRFLAG& mapFlags )
	{
		GASSERT( szFileName );

		//	무결성 검사
		if ( StrArray.GetCount () < 2 )
		{
			CString str;
			str.Format ( "Syntax Error : [%s]", strLine );
			MessageBox ( NULL, str, szFileName, MB_OK );
			return FALSE;
		}

		StrFile.GetNextLine(strLine);

		//	데이타 만들기
		CStringArray* pNewStrArray = new CStringArray;

		STRUTIL::ClearSeparator ();
		STRUTIL::RegisterSeparator ( "," );
		STRUTIL::StringSeparate ( strLine, *pNewStrArray );

		//	카운트
		CString strColumnCount = StrArray.GetAt ( 2 );
		const int ColumnCount = atoi ( strColumnCount.GetString() );	

		if ( pNewStrArray->GetCount() != ColumnCount )
		{
			CString str;
			str.Format ( "It's short of data for lines you made : [%s]", strLine );
			MessageBox ( NULL, str, szFileName, MB_OK );
			SAFE_DELETE ( pNewStrArray );
			return FALSE;
		}

		//	알맞은 id위치에 데이터 집어 넣기
		CString StrMark = StrArray.GetAt ( 1 );
		mapFlags.insert(STRFLAG_VALUE(std::string(StrMark.GetString()), pNewStrArray));

		return TRUE;
	}

	BOOL IsValid_Syntax ( const CHAR * szFileName, CStringArray& StrArray, STRFLAG& mapFlags )
	{
		GASSERT( szFileName );

		if ( StrArray.GetSize() < 2 )
		{
			CString str;
			str.Format ( "Syntax Error : [%s]", StrArray.GetAt(0) );
			MessageBox ( NULL, str, szFileName, MB_OK );
			return FALSE;
		}

		CString StrMark = StrArray.GetAt ( 1 );

		STRFLAG_IT found;			
		found = mapFlags.find ( std::string(StrMark.GetString()) );

		if ( found == mapFlags.end() )	return TRUE;		
		else
		{
			CString str;
			str.Format ( "Duplicated Keyword : [%s]", StrArray.GetAt(1) );
			MessageBox ( NULL, str, StrArray.GetAt(0), MB_OK );
			return FALSE;
		}
	}

//////////////////////////////////////////////////////////////////////////////////////
//	public
	BOOL LoadTextInZip( const char* szZipFileFullPath, const char* szPath, const char* szFile, const BOOL bPack, void* mapFlags, BOOL bServerExe, const CString& country )
	{
		GASSERT( szZipFileFullPath );
		GASSERT( szPath );
		GASSERT( szFile );
		bServer = bServerExe;

		if ( g_nTestMsgBox == 0 )
		{
			g_nTestMsgBox = 1;
		}

		CRanXMLParser xmlParser( country );
		if (!xmlParser.Parse_XMLInZip( mapFlags, szZipFileFullPath, szPath, szFile, bPack))
		{
			CRanXMLParser xmlParser( country, TRUE );
			if (!xmlParser.Parse_XMLInZip( mapFlags, szZipFileFullPath, szPath, szFile, bPack))
			{
				CString strErrorText;
				strErrorText.Format("[GAME TEXT LOADER IN ZIP]Xml Load Failed %s", szFile);

				if ( bServer )
				{
					sc::writeInfo(strErrorText.GetString());
				}
				else
				{
					AfxMessageBox(strErrorText, MB_OK|MB_ICONSTOP);
					g_nTestMsgBox = 2;
				}

				return FALSE;
			}
		}

		return TRUE;
	}

	BOOL LoadText ( const char* szFileName, WORD progVersion, void* mapInFlags, const CString& country, DWORD dwLoadOP )
	{
		GASSERT( szFileName );

		bServer = dwLoadOP&NS_TEXT_LOADOP_SERVEREXE;

		if ( g_nTestMsgBox == 0 )
		{
			g_nTestMsgBox = 1;
		}

		if( dwLoadOP&NS_TEXT_LOADOP_REFACT )
		{
			CRanXMLParser xmlParser( country );
			DWORD dwParseOP = dwLoadOP&NS_TEXT_LOADOP_CONVUTF8?CRanXMLParser::RANXMLPARSER_PARSEOP_CONVUTF8:0;
			dwParseOP |= dwLoadOP&NS_TEXT_LOADOP_ALLLANG?CRanXMLParser::RANXMLPARSER_PARSEOP_ALLLANG:0;
			if( !xmlParser.Parse( mapInFlags, szFileName, dwParseOP ))
			{
				CRanXMLParser xmlParser( country, TRUE );
				DWORD dwParseOP = dwLoadOP&NS_TEXT_LOADOP_CONVUTF8?CRanXMLParser::RANXMLPARSER_PARSEOP_CONVUTF8:0;
				dwParseOP |= dwLoadOP&NS_TEXT_LOADOP_ALLLANG?CRanXMLParser::RANXMLPARSER_PARSEOP_ALLLANG:0;
				if( !xmlParser.Parse( mapInFlags, szFileName, dwParseOP ))
				{
					CString strErrorText;
					strErrorText.Format("[GAME TEXT LOADER]Xml Load Failed %s", szFileName);

					if ( bServer )
					{
						sc::writeInfo(strErrorText.GetString());
					}
					else
					{
						AfxMessageBox(strErrorText, MB_OK|MB_ICONSTOP);
						g_nTestMsgBox = 2;
					}

					return FALSE;
				}
			}
		}
		else
		{
			STRFLAG* mapFlags = static_cast<STRFLAG*>( mapInFlags );
			sc::CStringFile StrFile;
			if ( !StrFile.Open ( szFileName ) )
                return FALSE;		

			STRUTIL::ClearSeparator ();
			STRUTIL::RegisterSeparator ( "\t" );
			STRUTIL::RegisterSeparator ( "," );

			WORD fileVersion = 0x0000;
			CString strLine;
			while ( StrFile.GetNextLine(strLine) )
			{
				CStringArray *pStrArray = new CStringArray;

				STRUTIL::ClearSeparator ();
				STRUTIL::RegisterSeparator ( "\t" );
				STRUTIL::RegisterSeparator ( "," );
				STRUTIL::StringSeparate ( strLine, *pStrArray );

				//	최초 개수 체크
				int nArraySize = 0;
				nArraySize = (int)pStrArray->GetSize ();
				if ( !nArraySize )
				{
					SAFE_DELETE(pStrArray);
					continue;
				}

				//	주석 처리 체크
				//	만약 존재한다면, '//'이후에 존재하는 부분 모두 삭제
				for ( int i = 0; i < nArraySize; i++ )
				{				
					CString strCheckSlash = pStrArray->GetAt(i);
					if ( strCheckSlash.GetLength() >= 2 && strCheckSlash.GetAt(0)=='/' && strCheckSlash.GetAt(1)=='/' )
					{
						for ( int j = nArraySize - 1; i <= j; j-- )
						{
							pStrArray->RemoveAt (i);
						}
						break;
					}
				}

				//	다시 개수 체크 ( 주석처리되어 지워졌다면, 메모리 해제를 위함 )
				nArraySize = (int)pStrArray->GetSize ();
				if ( !nArraySize )
				{
					SAFE_DELETE(pStrArray);
					continue;
				}


				CString StrMark = pStrArray->GetAt(0);
				if ( StrMark == "VERSION" )
				{
					CString strVersion = pStrArray->GetAt ( 1 );
					fileVersion = (WORD) atoi ( strVersion.GetString() );
					SAFE_DELETE(pStrArray);
				}
				else
				{
					if ( IsValid_Syntax ( szFileName, *pStrArray, mapFlags[RENDERPARAM::emLangSet] ) )
					{
						//	숫자 처리, 간단한 단어 처리, 여러줄의 글 처리
						if( StrMark=="NUMERIC" )		Analyze_Numeric( szFileName, StrFile, strLine, *pStrArray, mapFlags[RENDERPARAM::emLangSet] );
						else if( StrMark=="WORD" )		Analyze_Word( szFileName, StrFile, strLine, *pStrArray, mapFlags[RENDERPARAM::emLangSet] );
						else if( StrMark=="SENTENSE" )	Analyze_Sentense( szFileName, StrFile, strLine, *pStrArray, mapFlags[RENDERPARAM::emLangSet] );
					}
					SAFE_DELETE(pStrArray);
				}	
			}

			if ( progVersion < fileVersion )
			{
				//	Note : 모든 CStringArray* 를 지워준다.
				ClearText ( mapFlags );			
				return FALSE;
			}
		}

		return TRUE;
	}

	BOOL ClearText ( STRFLAG* mapFlags )
	{
		if (!mapFlags) return FALSE;
		for ( int i = 0; i < language::LANGFLAG_TOTAL_NUM; ++i )
		{
			std::for_each ( mapFlags[i].begin(), mapFlags[i].end(), std_afunc::DeleteMapObject() );
			mapFlags[i].clear();
		}
		return TRUE;
	}

	const CString & GetText(const std::string& strKey, int Index, STRFLAG& mapFlags )
	{
		if ( g_nTestMsgBox == 0 )
		{
			g_nTestMsgBox = 1;
		}

		STRFLAG_IT found;
		found = mapFlags.find ( strKey );		
		if ( found == mapFlags.end() )
		{
			if( bServer )
			{
                std::string ErrorMsg(
                    sc::string::format(
                        "[GAME TEXT ERROR]Not exist text keyword : %1%", strKey));
				sc::writeLogError(ErrorMsg);
			}
			else
			{
				CString strTemp;
				strTemp.Format( "[GAME TEXT ERROR]Not Exist Text Keyword : %s", strKey.c_str() );
				AfxMessageBox( strTemp, MB_OK|MB_ICONSTOP );
				g_nTestMsgBox = 2;
				//sc::writeLogError(strTemp.GetString());
			}

			static CString strEmpty("skip-empty"); // MEMO : 에러시 반환되는 빈 스트링
			return strEmpty;
		}	

		CStringArray *pStrArray = (*found).second;

		if ( !pStrArray || Index < 0 || pStrArray->GetCount () <= Index )
		{
			if( bServer )
			{
                std::string ErrorMsg(
                    sc::string::format(
                        "[GAME TEXT ERROR] Overflow index range : %1% %2%", strKey, Index));
				sc::writeLogError(ErrorMsg);
			}
			else
			{
				CString strTemp;
				strTemp.Format( "[GAME TEXT ERROR]Overflow Index Range : %s %d", strKey.c_str(), Index );
				AfxMessageBox( strTemp, MB_OK|MB_ICONSTOP );
				g_nTestMsgBox = 2;
 				//sc::writeLogError(strTemp.GetString());
			}

			static CString strEmpty("skip-empty"); // MEMO : 에러시 반환되는 빈 스트링
			return strEmpty;
		}
		const CString& str = pStrArray->GetAt ( Index );

//		return pStrArray->GetAt ( Index );
		return str;
	}

	int GetNumber(const std::string& strKey, int Index, STRFLAG& mapFlags )
	{
		if ( g_nTestMsgBox == 0 )
		{
			g_nTestMsgBox = 1;
		}

		STRFLAG_IT found;
		found = mapFlags.find ( strKey );		
		if ( found == mapFlags.end() )
		{
			if( bServer )
			{
                std::string ErrorMsg(
                    sc::string::format(
                        "[GAME TEXT ERROR] Not exist text keyword : %1%", strKey));
				sc::writeLogError(ErrorMsg);			}
			else
			{	
				CString strTemp;
				strTemp.Format( "[GAME TEXT ERROR]Not Exist Text Keyword : %s", strKey.c_str() );
				AfxMessageBox( strTemp, MB_OK|MB_ICONSTOP );
				g_nTestMsgBox = 2;
			}

			return 0; // MEMO : 0이 반환되는것이 오류표시가 될수 있는지 모름.
		}	

		CStringArray *pStrArray = (*found).second;

		if ( !pStrArray || Index < 0 || pStrArray->GetCount () <= Index )
		{
			if( bServer )
			{
                std::string ErrorMsg(
                    sc::string::format(
                        "[GAME TEXT ERROR] Overflow index range : %1%", strKey));
				sc::writeLogError(ErrorMsg);
			}
			else
			{
				CString strTemp;
				strTemp.Format( "[GAME TEXT ERROR]Overflow Index Range : %s", strKey.c_str() );
				AfxMessageBox( strTemp, MB_OK|MB_ICONSTOP );
				g_nTestMsgBox = 2;
			}

			return 0; // MEMO : 0이 반환되는것이 오류표시가 될수 있는지 모름.
		}

		return atoi( pStrArray->GetAt( Index ).GetString() );
	}

	bool CheckText(const std::string& strKey, int Index, STRFLAG& mapFlags )
	{
		STRFLAG_IT found;
		found = mapFlags.find ( strKey );		
		if ( found == mapFlags.end() )
		{
			return false;
		}	

		CStringArray *pStrArray = (*found).second;
		if ( !pStrArray )
			return false;

		if ( Index < 0 || pStrArray->GetCount () <= Index )
		{
			return false;
		}

		return true;
	}

	const BOOL SaveStringTableXML( const char* const szFileName, STRFLAG* mapFlags, const BOOL bAllLang )
	{
		if (!szFileName || !*szFileName || !mapFlags ||
			RANPARAM::emProvideLangFlag < 0 || RANPARAM::emProvideLangFlag >= language::LANGFLAG_TOTAL_NUM)
			return FALSE;
		const int selected = static_cast<int>(RANPARAM::emProvideLangFlag);
		const int first = bAllLang ? 0 : selected;
		const int last = bAllLang ? language::LANGFLAG_TOTAL_NUM : selected + 1;
		std::set<std::string> keys;
		for (int i = first; i < last; ++i)
			for (STRFLAG_IT it = mapFlags[i].begin(); it != mapFlags[i].end(); ++it)
				if (it->second && !it->second->IsEmpty()) keys.insert(it->first);

		TIXMLOLD::TiXmlDocument doc;
		doc.LinkEndChild(new TIXMLOLD::TiXmlDeclaration("1.0", "utf-8", ""));
		TIXMLOLD::TiXmlElement* root = new TIXMLOLD::TiXmlElement("TEXT");
		doc.LinkEndChild(root);
		for (std::set<std::string>::const_iterator key = keys.begin(); key != keys.end(); ++key)
		{
			bool word = false;
			for (int i = first; i < last; ++i)
			{
				STRFLAG_IT it = mapFlags[i].find(*key);
				if (it != mapFlags[i].end() && it->second && it->second->GetCount() > 1) word = true;
			}
			TIXMLOLD::TiXmlElement* entry = new TIXMLOLD::TiXmlElement(word ? "WORD" : "SENTENSE");
			entry->SetAttribute("Ver", 1);
			entry->SetAttribute("Id", key->c_str());
			root->LinkEndChild(entry);
			for (int i = first; i < last; ++i)
			{
				STRFLAG_IT it = mapFlags[i].find(*key);
				if (it == mapFlags[i].end() || !it->second) continue;
				CStringArray* values = it->second;
				for (INT_PTR j = 0; j < values->GetCount(); ++j)
				{
					std::string text;
					if (!GSRanText::ConvertBytes(values->GetAt(j).GetString(),
						CD3DFontPar::nCodePage[language::ProvidelangToLangflag(static_cast<language::EMPROVIDE_LANGFLAG>(i))], CP_UTF8, text))
						return FALSE;
					// Normal TinyXML text encodes CR/LF as numeric entities, preserving both.
					TIXMLOLD::TiXmlElement* value = new TIXMLOLD::TiXmlElement("VALUE");
					value->SetAttribute("Lang", language::strProvideLanguage[i]);
					if (word) value->SetAttribute("Index", static_cast<int>(j));
					TIXMLOLD::TiXmlText* xmlText = new TIXMLOLD::TiXmlText(text.c_str());
					value->LinkEndChild(xmlText);
					entry->LinkEndChild(value);
				}
			}
		}
		return doc.SaveFile(szFileName) ? TRUE : FALSE;
	}
}
