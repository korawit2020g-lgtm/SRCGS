#include "pch.h"
#include <boost/function.hpp>
#include "../../SigmaCore/Log/LogMan.h"
#include "../../SigmaCore/String/basestring.h"
#include "../../SigmaCore/String/StringFormat.h"
#include "../../SigmaCore/String/StringUtil.h"
#include "../../SigmaCore/String/StringUtils.h"
#include "../DxTools/DxFontDefine.h"
#include "../DxTools/DxFontMan.h"
#include "../DxTools/RENDERPARAM.h"
#include "../../RanLogic/RANPARAM.h"
#include "../G-Logic/GLogic.h"
#include "./GameTextControl.h"
#include "RanXMLParser.h"
#include "RanXMLTextSafe.h"
#include "../../SigmaCore/gassert.h"

using namespace NS_TEXT_LOADER;
using namespace TIXMLOLD;

// ----------------------------------------------------------------------------
#include "../../SigmaCore/DebugInclude.h"
// ----------------------------------------------------------------------------

CRanXMLParser::CRanXMLParser(const CString & strLang, BOOL bDECODE/*=FALSE*/ )
	: m_strLang(strLang)
{
	m_XmlDoc.SetXMLCrypt( bDECODE? true:false );
}

CRanXMLParser::~CRanXMLParser()
{
	m_XmlDoc.Clear();
}

BOOL CRanXMLParser::IsValidData( const void * szValue, const TCHAR * szMsg, int nCount, const TCHAR * szID )
{
	if( szValue == NULL )
	{
        std::string ErrorMsg(
            sc::string::format(
                "[TEXT/%1%]Count:%2%, ID:%3% Data is not valid",
                szMsg, nCount, szID));
		sc::writeLogError(ErrorMsg);
		return FALSE;
	}

	return TRUE;
}

BOOL CRanXMLParser::IsValidData( const TCHAR * szValue, const TCHAR * szMsg, int nCount, const TCHAR * szID )
{
	if( !szValue || szValue[0] ==_T('\0') )
	{
        std::string ErrorMsg(
            sc::string::format(
                "[TEXT/%1%]Count:%2%, ID:%3% Data is not valid",
                szMsg, nCount, szID));
        sc::writeLogError(ErrorMsg);
		return FALSE;
	}

	return TRUE;
}

BOOL CRanXMLParser::Parse_XML( void* pData, const char* lpszFilename, DWORD dwParseOP )
{
	GASSERT( lpszFilename );
	if (!pData || !lpszFilename || RANPARAM::emProvideLangFlag < 0 ||
		RANPARAM::emProvideLangFlag >= language::LANGFLAG_TOTAL_NUM) return FALSE;

	if( !m_XmlDoc.LoadFile(lpszFilename) )
	{
		sc::writeLogError(sc::string::format("Xml Load Failed \"%1%\"", lpszFilename));
		return FALSE;
	}

	try
	{	
		if ( !_ParseWORD( pData, dwParseOP ) ) return FALSE;
		if ( !_ParseSENTENSE( pData, dwParseOP ) ) return FALSE;
		if ( !_ParseNUMBER( pData, dwParseOP ) ) return FALSE;

		return TRUE;
	}
	catch(...)
	{
		sc::writeLogError(sc::string::format("Xml Parse Failed \"%1%\"", lpszFilename));
		return FALSE;
	}	
}

BOOL CRanXMLParser::Parse_XMLInZip( void* pInData, const char* szZipFileFullPath, const char* szPath, const char* szFile, const BOOL bPack)
{
	GASSERT( szZipFileFullPath );
	GASSERT( szPath );
	GASSERT( szFile );
	if (!pInData || !szZipFileFullPath || !szPath || !szFile ||
		RANPARAM::emProvideLangFlag < 0 || RANPARAM::emProvideLangFlag >= language::LANGFLAG_TOTAL_NUM) return FALSE;

	std::auto_ptr<sc::CBaseString> pBString(
		GLOGIC::openfile_basestring(
		TRUE, 
		szZipFileFullPath, 
		szPath, 
		szFile, 
		false, 
		bPack));

	if (!pBString.get())
	{
		std::string ErrorMsg(
			sc::string::format(
			"XML Parser::LOAD %1%", szFile));
		sc::writeLogError(ErrorMsg);
		return FALSE;
	}
	char* pText = (char*)pBString->GetText();

	//  [6/11/2014 gbgim];
	// - 무조건 컨버팅해줘야함;
	// - TinyXml에서 문자열을 통한 컨버팅이나, 일반 xml file을 읽어오더라도;
	//   UTF-8의 읽을 수 없는 코드셋의 문자열이 있다면 로드 실패한다;
	std::wstring wszUTF8 = sc::string::multiToWide(pText, -1, CP_UTF8);
	std::string strUTF8 = sc::string::wideToMulti(wszUTF8.c_str(), -1, CP_UTF8/*CD3DFontPar::nCodePage[iCodesetIdx]*/);
	
	if ( !m_XmlDoc.LoadString(strUTF8.c_str()/*, TIXMLOLD::TiXmlEncoding::TIXML_ENCODING_UTF8*/) )
	{
		sc::writeLogError(sc::string::format("Xml Load Failed \"%1%\" in zip: %2% (row %3%, column %4%, code %5%)",
            szPath, m_XmlDoc.ErrorDesc(), m_XmlDoc.ErrorRow(), m_XmlDoc.ErrorCol(), m_XmlDoc.ErrorId()));
		return FALSE;
	}

	try
	{	
		if ( !_ParseWORD( pInData, FALSE ) ) return FALSE;
		if ( !_ParseSENTENSE( pInData, FALSE ) ) return FALSE;
		if ( !_ParseNUMBER( pInData, FALSE ) ) return FALSE;

		return TRUE;
	}
	catch(...)
	{
		sc::writeLogError(sc::string::format("Xml Parse Failed \"%1%\" in zip", szPath));
		return FALSE;
	}	
}

BOOL CRanXMLParser::_ParseSENTENSE( void* pInData, DWORD dwParseOP )
{
	TCHAR				szValue[MAX_TEXTLEN]={0};
	TCHAR				szId[MAX_TEXTLEN]={0};
	WCHAR				szTemp[MAX_TEXTLEN]={0};
	LONG				nCount(0), nCount2(0);
	TIXMLOLD::TiXmlNode* TextNode;
	TIXMLOLD::TiXmlElement* SentenseElem;	
	const int iCodesetIdx = language::ProvidelangToLangflag(RANPARAM::emProvideLangFlag);
	
	try
	{
		CONST CString strCRLF("\r\n");
		CONST CString strCommon("Common");
		
		TextNode = m_XmlDoc.FirstChild("TEXT");

		if( !TextNode ) return FALSE;

		STRFLAG* pData = static_cast<STRFLAG*>(pInData);
		SentenseElem = TextNode->FirstChildElement("SENTENSE");
		
		while(SentenseElem){			
			if( !IsValidData( SentenseElem, "SENTENSE", nCount ) ){
				SentenseElem = SentenseElem->NextSiblingElement("SENTENSE");
				nCount++;
				continue;
			}

			GSRanText::CopyAttribute(szValue, SentenseElem->Attribute("Ver"));
			if( !IsValidData( szValue, "SENTENSE/Ver", nCount ) ){
				SentenseElem = SentenseElem->NextSiblingElement("SENTENSE");
				nCount++;
				continue;
			}

			GSRanText::CopyAttribute(szId, SentenseElem->Attribute("Id"));
			if( !IsValidData( szId, "SENTENSE/Id", nCount ) ){
				SentenseElem = SentenseElem->NextSiblingElement("SENTENSE");
				nCount++;
				continue;
			}

			if ( dwParseOP & RANXMLPARSER_PARSEOP_CONVUTF8 )
			{
				std::string convertedId;
				if (!GSRanText::ConvertUTF8(szId, CD3DFontPar::nCodePage[iCodesetIdx], convertedId) ||
					!GSRanText::CopyAttribute(szId, convertedId.c_str())) return FALSE;
			}
			
			if ( dwParseOP & RANXMLPARSER_PARSEOP_ALLLANG )
			{
				for ( int i = 0; i < language::LANGFLAG_TOTAL_NUM; ++i )
				{
					CStringArray* pStringArray = NULL;
					if ( _ParseSENTENCEExtract( &pStringArray, SentenseElem, static_cast<language::EMPROVIDE_LANGFLAG>(i), szId ) )
					{
						STRFLAG_IT iter = pData[i].find( std::string(szId) );
						if ( iter == pData[i].end() )
						{
							pData[i][std::string(szId)] = pStringArray;
						}
						else
						{
							sc::writeLogWarn( sc::string::format( "CRanXMLParser::_ParseSENTENSE : %1% 중복입니다.", szId ) );
						delete pStringArray;
						}
					}
				}
			}
			else
			{
				CStringArray* pStringArray = NULL;
				if ( _ParseSENTENCEExtract( &pStringArray, SentenseElem, RANPARAM::emProvideLangFlag, szId ) )
				{
					if ( pStringArray == NULL || pStringArray->GetSize() == 0 )
					{
						sc::writeLogInfo(sc::string::format("\"%1%\" xml keyword is invaild",szId));
					}
					else
					{
						STRFLAG_IT iter = pData[RANPARAM::emProvideLangFlag].find( std::string(szId) );
						if ( iter == pData[RANPARAM::emProvideLangFlag].end() )
						{
							pData[RANPARAM::emProvideLangFlag][std::string(szId)] = pStringArray;
						}
						else
						{
							sc::writeLogWarn( sc::string::format( "CRanXMLParser::_ParseSENTENSE : %1% 중복입니다.", szId ) );
						delete pStringArray;
						}
					}
				}
			}
			SentenseElem = SentenseElem->NextSiblingElement("SENTENSE");
			++nCount;
		}

		return TRUE;
	}

	catch(...)
	{
		return FALSE;
	}
}

BOOL CRanXMLParser::_ParseWORD( void * pInData, DWORD dwParseOP )
{
	TCHAR				szValue[MAX_TEXTLEN]={0};
	TCHAR				szId[MAX_TEXTLEN]={0};
	WCHAR				szTemp[MAX_TEXTLEN]={0};
	LONG				nCount(0), nCount2(0);
	TIXMLOLD::TiXmlNode* TextNode;
	TIXMLOLD::TiXmlElement* WordElem, *ValueElem;
	INT					nIndex(0);
	const int iCodesetIdx = language::ProvidelangToLangflag(RANPARAM::emProvideLangFlag);

	try
	{
		CONST CString strCommon("Common");
		
		TextNode = m_XmlDoc.FirstChild("TEXT");

		if( !TextNode ) return FALSE;

		STRFLAG* pData = static_cast<STRFLAG*>(pInData);
		WordElem = TextNode->FirstChildElement("WORD");
		
		while(WordElem){
			
			if( !IsValidData( WordElem, "WORD", nCount ) ){
				WordElem = WordElem->NextSiblingElement("WORD");
				nCount++;
				continue;
			}

			GSRanText::CopyAttribute(szValue, WordElem->Attribute("Ver"));
			if( !IsValidData( szValue, "WORD/Ver", nCount ) ){
				WordElem = WordElem->NextSiblingElement("WORD");
				nCount++;
				continue;
			}

			GSRanText::CopyAttribute(szId, WordElem->Attribute("Id"));
			if( !IsValidData( szId, "WORD/Id", nCount ) ){
				WordElem = WordElem->NextSiblingElement("WORD");
				nCount++;
				continue;
			}

			if ( dwParseOP & RANXMLPARSER_PARSEOP_CONVUTF8 )
			{
				std::string convertedId;
				if (!GSRanText::ConvertUTF8(szId, CD3DFontPar::nCodePage[iCodesetIdx], convertedId) ||
					!GSRanText::CopyAttribute(szId, convertedId.c_str())) return FALSE;
			}

			ValueElem = WordElem->FirstChildElement("VALUE");
			if( !ValueElem ){
				WordElem = WordElem->NextSiblingElement("WORD");
				nCount++;
				continue;
			}

			if ( dwParseOP & RANXMLPARSER_PARSEOP_ALLLANG )
			{
				for ( int i = 0; i < language::LANGFLAG_TOTAL_NUM; ++i )
				{
					CStringArray* pStringArray = NULL;
					if ( _ParseWORDExtract( &pStringArray, WordElem, static_cast<language::EMPROVIDE_LANGFLAG>(i), szId ) )
					{
						STRFLAG_IT iter = pData[i].find( std::string(szId) );
						if ( iter == pData[i].end() )
						{
							pData[i][std::string(szId)] = pStringArray;
						}
						else
						{
							sc::writeLogWarn( sc::string::format( "CRanXMLParser::_ParseSENTENSE : %1% 중복입니다.", szId ) );
						delete pStringArray;
						}
					}
				}
			}
			else
			{
				CStringArray* pStringArray = NULL;
				if ( _ParseWORDExtract( &pStringArray, WordElem, RANPARAM::emProvideLangFlag, szId ) )
				{
					if ( pStringArray == NULL || pStringArray->GetSize() == 0 )
					{
						sc::writeLogInfo(sc::string::format("\"%1%\" xml keyword is invaild",szId));
					}
					else
					{
						STRFLAG_IT iter = pData[RANPARAM::emProvideLangFlag].find( std::string(szId) );
						if ( iter == pData[RANPARAM::emProvideLangFlag].end() )
						{
							pData[RANPARAM::emProvideLangFlag][std::string(szId)] = pStringArray;
						}
						else
						{
							sc::writeLogWarn( sc::string::format( "CRanXMLParser::_ParseSENTENSE : %1% 중복입니다.", szId ) );
						delete pStringArray;
						}
					}
				}
			}
			WordElem = WordElem->NextSiblingElement("WORD");
			++nCount;			
		}

		return TRUE;
	}

	catch(...)
	{
		return FALSE;
	}	
}

BOOL CRanXMLParser::_ParseNUMBER( void* pInData, DWORD dwParseOP )
{
	TCHAR				szValue[MAX_TEXTLEN]={0};
	TCHAR				szId[MAX_TEXTLEN]={0};
	LONG				nCount(0), nCount2(0);
	TIXMLOLD::TiXmlNode* TextNode;
	TIXMLOLD::TiXmlElement* NumberElem, *ValueElem;

	try
	{
		CONST CString strCRLF("\r\n");
		CONST CString strCommon("Common");
		
		TextNode = m_XmlDoc.FirstChild("TEXT");

		if( !TextNode ) return FALSE;

		STRFLAG* pData = static_cast<STRFLAG*>(pInData);
		NumberElem = TextNode->FirstChildElement("NUMBER");
		
		while(NumberElem){
			
			if( !IsValidData( NumberElem, "SENTENSE", nCount ) ){
				NumberElem = NumberElem->NextSiblingElement("NUMBER");
				nCount++;
				continue;
			}

			GSRanText::CopyAttribute(szValue, NumberElem->Attribute("Ver"));
			if( !IsValidData( szValue, "SENTENSE/Ver", nCount ) ){
				NumberElem = NumberElem->NextSiblingElement("NUMBER");
				nCount++;
				continue;
			}

			GSRanText::CopyAttribute(szId, NumberElem->Attribute("Id"));
			if( !IsValidData( szId, "SENTENSE/Id", nCount ) ){
				NumberElem = NumberElem->NextSiblingElement("NUMBER");
				nCount++;
				continue;
			}

			ValueElem = NumberElem->FirstChildElement("VALUE");
			if( !ValueElem ){
				NumberElem = NumberElem->NextSiblingElement("NUMBER");
				nCount++;
				continue;
			}

			if ( dwParseOP & RANXMLPARSER_PARSEOP_ALLLANG )
			{
				for ( int i = 0; i < language::LANGFLAG_TOTAL_NUM; ++i )
				{
					CStringArray* pStringArray = NULL;
					if ( _ParseNUMBERExtract( &pStringArray, NumberElem, static_cast<language::EMPROVIDE_LANGFLAG>(i), szId ) )
					{
						STRFLAG_IT iter = pData[i].find( std::string(szId) );
						if ( iter == pData[i].end() )
						{
							pData[i][std::string(szId)] = pStringArray;
						}
						else
						{
							sc::writeLogWarn( sc::string::format( "CRanXMLParser::_ParseSENTENSE : %1% 중복입니다.", szId ) );
						delete pStringArray;
						}
					}
				}
			}
			else
			{
				CStringArray* pStringArray = NULL;
				if ( _ParseNUMBERExtract( &pStringArray, NumberElem, static_cast<language::EMPROVIDE_LANGFLAG>(RANPARAM::emProvideLangFlag), szId ) )
				{
					STRFLAG_IT iter = pData[RANPARAM::emProvideLangFlag].find( std::string(szId) );
					if ( iter == pData[RANPARAM::emProvideLangFlag].end() )
					{
						pData[RANPARAM::emProvideLangFlag][std::string(szId)] = pStringArray;
					}
					else
					{
						sc::writeLogWarn( sc::string::format( "CRanXMLParser::_ParseSENTENSE : %1% 중복입니다.", szId ) );
						delete pStringArray;
					}
				}
			}
			NumberElem = NumberElem->NextSiblingElement("NUMBER");
			++nCount;
 		}

		return TRUE;
	}

	catch(...)
	{
		return FALSE;
	}	
}

const BOOL CRanXMLParser::_ParseSENTENCEExtract( CStringArray** ppResStringArr, TIXMLOLD::TiXmlElement* pSentense, const language::EMPROVIDE_LANGFLAG emProvideLang, const TCHAR* const szId )
{
	TIXMLOLD::TiXmlElement* pValueElem = pSentense->FirstChildElement("VALUE");
	if( !pValueElem )
		return FALSE;

	CString strCountry = language::strProvideLanguage[emProvideLang];
	if ( strCountry.IsEmpty() )
		return FALSE;

	WCHAR	szTemp[MAX_TEXTLEN]={0};
	TCHAR	szValue[MAX_TEXTLEN]={0};
	INT		nCount = 0;
	
	CONST CString strCRLF("\r\n");
	CONST CString strCommon("Common");
	CString strBuffer;
	const int iCodesetIdx = language::ProvidelangToLangflag(emProvideLang);

	CStringArray strArr;
	while( pValueElem )
	{
		GSRanText::CopyAttribute(szValue, pValueElem->Attribute("Lang"));
		if( !IsValidData( szValue, "SENTENSE/VALUE/Lang", nCount , szId ) )
		{
			pValueElem = pValueElem->NextSiblingElement("VALUE");
			nCount++;
			continue;
		}

		if ( strCountry == szValue || strCommon == szValue )
		{
			if ( !pValueElem->FirstChild() )
			{
				sc::writeLogInfo(sc::string::format("The %1% keyword is Invaild", szId));
			}
			else
			{
				std::string convertedValue;
				if (!GSRanText::ConvertUTF8(pValueElem->FirstChild()->Value(), CD3DFontPar::nCodePage[iCodesetIdx], convertedValue) ||
					!IsValidData(convertedValue.c_str(), "SENTENSE/VALUE", nCount, szId))
				{
					pValueElem = pValueElem->NextSiblingElement("VALUE");
					nCount++;
					continue;
				}

				std::string strOrign(convertedValue), strResult;
				STRUTIL::StringReplace(strOrign, "\\r\\n", "\r\n", true, &strResult);
				strArr.Add(strResult.c_str());
				//strBuffer += strResult.c_str();//szValue;
				//strBuffer += strCRLF;
			}
		}
		pValueElem = pValueElem->NextSiblingElement("VALUE");
		nCount++;
	}

	const INT nArrSize = strArr.GetCount();
	if ( nArrSize != 1 )
	{
		for (INT i = 0; i < nArrSize; ++i)
		{
			CString str = strArr[i];
			// 중문에서 아래 크래쉬난다;
			// str = str.MakeLower();
			if ( str == "Skip" || str == "skip" )
			{
				strArr[i] = "\n";
			}
		}
	}

	for ( int i = 0; i < nArrSize; ++i )
	{
		CString str(strArr[i].GetString());
		strBuffer += str;
		if ( str != "\n" )
			strBuffer += strCRLF;
	}


	int nLen = strBuffer.GetLength();

	if (nLen >= 2 && strBuffer.Right(2) == strCRLF)
	{
		strBuffer.Truncate(nLen - 2);
	}

	if ( strBuffer.IsEmpty() == FALSE )
	{
		//	데이타 만들기
		CStringArray* pStringArr = new CStringArray;
		pStringArr->Add( strBuffer );
		*ppResStringArr = pStringArr;
	}
	return strBuffer.IsEmpty() ? FALSE : TRUE;

	// pData[RENDERPARAM::emLangSet][std::string(szId)] = pNewStrArray;

	// SentenseElem = SentenseElem->NextSiblingElement("SENTENSE");
}

const BOOL CRanXMLParser::_ParseWORDExtract( CStringArray** ppResStringArr, TIXMLOLD::TiXmlElement* pSentense, const language::EMPROVIDE_LANGFLAG emProvideLang, const TCHAR* const szId )
{
	TIXMLOLD::TiXmlElement* pValueElem = pSentense->FirstChildElement("VALUE");
	if( !pValueElem )
		return FALSE;

	CString strCountry = language::strProvideLanguage[emProvideLang];
	if ( strCountry.IsEmpty() )
		return FALSE;

	WCHAR	szTemp[MAX_TEXTLEN]={0};
	TCHAR	szValue[MAX_TEXTLEN]={0};
	INT		nCount = 0, nIndex;
	const int iCodesetIdx = language::ProvidelangToLangflag(emProvideLang);

	CONST CString strCommon("Common");

	CStringArray* pStringData = new CStringArray;
	while( pValueElem )
	{
		GSRanText::CopyAttribute(szValue, pValueElem->Attribute("Lang"));
		if( !IsValidData( szValue, "WORD/VALUE/Lang", nCount , szId ) )
		{
			pValueElem = pValueElem->NextSiblingElement("VALUE");
			++nCount;
			continue;
		}

		if ( strCountry == szValue || strCommon == szValue )
		{
			if ( !pValueElem->FirstChild() )
			{
				sc::writeLogInfo(sc::string::format("The %1% keyword is Invaild", szId));
				pValueElem = pValueElem->NextSiblingElement("VALUE");
				++nCount;
				continue;
			}
			else
			{
				GSRanText::CopyAttribute(szValue, pValueElem->Attribute("Index"));
				if (!IsValidData(szValue, "WORD/VALUE/Index", nCount, szId) || !GSRanText::ReadIndex(szValue, nIndex))
				{
					pValueElem = pValueElem->NextSiblingElement("VALUE");
					++nCount;
					continue;
				}
				if( !IsValidData( pValueElem->FirstChild()->Value(), "WORD/VALUE", nCount, szId ) ){
					++nCount;
					pValueElem = pValueElem->NextSiblingElement("VALUE");
					continue;
				}
			}

			std::string convertedValue;
			if (!GSRanText::ConvertUTF8(pValueElem->FirstChild()->Value(), CD3DFontPar::nCodePage[iCodesetIdx], convertedValue))
			{
				sc::writeLogError(sc::string::format("Invalid UTF-8 text: %1%", szId));
				pValueElem = pValueElem->NextSiblingElement("VALUE");
				++nCount;
				continue;
			}
			std::string strOrign(convertedValue), strResult;
			STRUTIL::StringReplace(strOrign, "\\r\\n", "\r\n", true, &strResult);
			pStringData->SetAtGrow( nIndex, strResult.c_str() );
		}

		++nCount;
		pValueElem = pValueElem->NextSiblingElement("VALUE");
	}

	if ( pStringData->IsEmpty() )
	{
		delete pStringData;
		return FALSE;
	}
	*ppResStringArr = pStringData;
	return TRUE;
}

const BOOL CRanXMLParser::_ParseNUMBERExtract( CStringArray** ppResStringArr, TIXMLOLD::TiXmlElement* pSentense, const language::EMPROVIDE_LANGFLAG emProvideLang, const TCHAR* const szId )
{
	TIXMLOLD::TiXmlElement* pValueElem = pSentense->FirstChildElement("VALUE");
	if( !pValueElem )
		return FALSE;

	CString strCountry = language::strProvideLanguage[emProvideLang];
	if ( strCountry.IsEmpty() )
		return FALSE;

	WCHAR	szTemp[MAX_TEXTLEN]={0};
	TCHAR	szValue[MAX_TEXTLEN]={0};
	INT		nCount = 0;
	const int iCodesetIdx = language::ProvidelangToLangflag(emProvideLang);

	CONST CString strCommon("Common");
	CONST CString strBuffer;

	CStringArray* pStringData = new CStringArray;
	while( pValueElem )
	{
		GSRanText::CopyAttribute(szValue, pValueElem->Attribute("Lang"));
		if( !IsValidData( szValue, "NUMBER/VALUE/Lang", nCount , szId ) )
		{
			pValueElem = pValueElem->NextSiblingElement("VALUE");
			++nCount;
			continue;
		}

		if ( strCountry == szValue || strCommon == szValue )
		{
			std::string convertedValue;
			if (!pValueElem->FirstChild() ||
				!GSRanText::ConvertUTF8(pValueElem->FirstChild()->Value(), CD3DFontPar::nCodePage[iCodesetIdx], convertedValue) ||
				!IsValidData(convertedValue.c_str(), "NUMBER/VALUE", nCount, szId))
			{
				pValueElem = pValueElem->NextSiblingElement("VALUE");
				nCount++;
				continue;
			}

			pStringData->Add(convertedValue.c_str());
		}
		pValueElem = pValueElem->NextSiblingElement("VALUE");
		nCount++;
	}

	if ( pStringData->IsEmpty() )
	{
		delete pStringData;
		return FALSE;
	}
	*ppResStringArr = pStringData;
	return TRUE;
}
