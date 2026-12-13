//	Note : 택스트 유틸리티.
//
//	(2002.12.02), [Seperator] 초기 제작. JDH.
//
//
#include "stdafx.h"
#include <atlcomcli.h>
#include <ATLComTime.h>

#include "./charset.h"
#include "./StringUtil.h"
#include "./StringUtils.h"

#include "../DebugInclude.h"


namespace STRUTIL
{
	typedef std::vector<char>	VEC_STR;
	VEC_STR g_Separator;

    HMODULE m_hCheckStrDLL = NULL;
    BOOL (_stdcall *m_pCheckString)(CString) = NULL;

	void RegisterSeparator(const CString& strSeparator)
	{
		if (strSeparator.IsEmpty())
            return;

		if (strSeparator.GetLength() > 1)
		{
			MessageBox(NULL, "separator must one char.", strSeparator, MB_OK);
		}
        else
        {
		    g_Separator.push_back(strSeparator.GetAt(0));
		    std::sort(g_Separator.begin(), g_Separator.end());
        }
	}

	void ClearSeparator()
	{
		g_Separator.clear();
	}

	const int ERR_POS = -1;

	inline char* lower_bound ( char *pFirst, DWORD dwCount, char cFIND )
	{
		for (; 0 < dwCount; )
		{
			// divide and conquer, find half that contains answer
			DWORD dwCount2 = dwCount / 2;
			char *pMiddle = pFirst;
			pMiddle += dwCount2;

			if ( *pMiddle < cFIND )
				pFirst = ++pMiddle, dwCount -= dwCount2 + 1;
			else
				dwCount = dwCount2;
		}

		return (pFirst);
	}

	inline bool binary_search ( char *pFirst, DWORD dwCount, char cFIND )
	{
		const char *pFound = lower_bound ( pFirst, dwCount, cFIND );
		return (pFound!=(pFirst+dwCount) && !(cFIND < *pFound));
	}

	inline BOOL IsSeparator ( const char *_szBuffer, int _nLength, int &_nSepLength )
	{
		_nSepLength = ERR_POS;
		if ( _szBuffer==NULL || _szBuffer[0]==NULL )		return FALSE;

		bool bFOUND = binary_search ( &g_Separator[0], (DWORD)g_Separator.size(), _szBuffer[0] );
		if ( bFOUND )
		{
			_nSepLength = 1;
			return TRUE;
		}

		_nSepLength = 0;
		return FALSE;
	}

	BOOL StringSeparate ( CString &Str, CStringArray &StrArray, bool bEmptyInclude )
	{
		StrArray.RemoveAll ();

		CString StrTemp;
		int nLength = Str.GetLength();
		LPCTSTR szBuffer = Str.GetString();

		for ( int i=0; i<nLength; )
		{
			char cAt = szBuffer[i];

			if ( CHARSET::IsLeadChar(cAt) )
			{
				StrTemp += cAt;
				i++;

				if ( i<nLength )
				{
					StrTemp += szBuffer[i];
					i++;
				}

				continue;
			}

			int nSepLength = ERR_POS;
			if ( IsSeparator ( szBuffer+i, nLength-i, nSepLength ) )
			{
				if ( nSepLength == ERR_POS )	return FALSE;

				i += nSepLength;

				//	분리된 스트링 추가.
				if ( StrTemp.GetLength() > 0 || bEmptyInclude )
				{
					StrArray.Add ( StrTemp );
					StrTemp = "";
				}
			}
			else
			{
				StrTemp += cAt;
				i++;
			}
		}

		//	분리된 스트링 추가.
		if ( StrTemp.GetLength() > 0 )
		{
			StrArray.Add ( StrTemp );
		}

		return FALSE;
	}

	void StringReplace(const std::string& s, const std::string& oldsub,
		const std::string& newsub, bool replace_all,
		std::string* res) 
	{
		if (oldsub.empty()) {
			res->append(s);  // if empty, append the given string.
			return;
		}

		std::string::size_type start_pos = 0;
		std::string::size_type pos;
		do {
			pos = s.find(oldsub, start_pos);
			if (pos == std::string::npos) {
				break;
			}
			res->append(s, start_pos, pos - start_pos);
			res->append(newsub);
			start_pos = pos + oldsub.size();  // start searching again after the "old"
		} while (replace_all);
		res->append(s, start_pos, s.length() - start_pos);
	}

	CString GetExtName( const CString& strFileName )
	{
		CString strFileExt = strFileName;

		strFileExt = strFileExt.Right( strFileExt.GetLength() - strFileExt.ReverseFind( '.' ) );
		strFileExt.MakeLower();

		return strFileExt;
	}

	BOOL ChangeExt ( const char* _szSrc, CString &strDes, const char* szDesExt )
	{
		char szSrcTemp[MAX_PATH] = "";
		StringCchCopy( szSrcTemp, MAX_PATH, _szSrc );

//		해당함수는 한국어 같은 언어에서 비정상 동작한다.
//		strDes.MakeLower(); 이걸로 교체했습니다.
//		_strlwr ( szSrcTemp );
		char* strExtension = strrchr(szSrcTemp,'.');
		if ( !strExtension )					return FALSE;

		int nLength = (int)(strExtension - szSrcTemp);
		
		for ( int i=0; i<nLength; i++ )
		{
			strDes += szSrcTemp[i];
		}
		strDes += szDesExt;
		strDes.MakeLower();

		return TRUE;
	}

	BOOL ChangeExt ( const char* _szSrc, const char* szSrcExt, CString &strDes, const char* szDesExt )
	{
		char szSrcTemp[MAX_PATH] = "";
		StringCchCopy( szSrcTemp, MAX_PATH, _szSrc );


//		해당함수는 한국어 같은 언어에서 비정상 동작한다.
//		strDes.MakeLower(); 이걸로 교체했습니다.
//		_strlwr ( szSrcTemp );
		char* strExtension = strrchr(szSrcTemp,'.');
		if ( !strExtension )					return FALSE;
		if ( _stricmp(strExtension,szSrcExt) )	return FALSE;

		int nLength = (int)(strExtension - szSrcTemp);
		
		for ( int i=0; i<nLength; i++ )
		{
			strDes += szSrcTemp[i];
		}

		strDes += szDesExt;
		strDes.MakeLower();

		return TRUE;
	}

	VOID OutputStrCsv( std::fstream &SFile, std::string &Str, bool bMargin )
	{
		// Csv 파일 로딩할 시 Separater는 구분자가 연속되면 무시하기때문에 공백 넣어둠
		if( Str.empty() )
		{
			SFile << " " << ",";
			return;
		}

		// 문자열에 쉼표 ','가 포함될 수 있기때문에 숫자1 옆의 문자 '`'로 교체함
		for( std::string::iterator ci = Str.begin(); ci != Str.end(); ++ci )
			if( ( *ci ) == ',' )
				*ci = '`';

		//  [11/12/2015 gbgim];
		// Str << ","; 를 통해 문자열 출력후 csv에서 로드시 
		// Str문자열 끝과 ","를 하나로 인식하는 경우가 생김;
		// 메모장이나 다른 편집기에서는 정상이므로 csv 오류로 판단하고;
		// 아래와 같이 처리함;
		if ( bMargin )
			SFile << Str << " ,";
		else
			SFile << Str << ",";
	}

	VOID InputStrCsv( CString &Src, std::string &Dest )
	{
		Dest.clear();

		// OutputStrCsv 때문에 공백이면 클리어하고 아니면 값을 저장
		if( CString::StringLength( Src ) == 0 )
			return;
		if( Src.GetAt( 0 ) == ' ' && CString::StringLength( Src ) < 2 )
			return;

		// 문자열에 '`'가 포함되어 있으면 쉼표 ','로 교체함
		Src.Replace( '`', ',' );
		Dest = Src;
	}

	BOOL CheckString(const CString& strChk)
	{
		if (strChk.FindOneOf("~!@#$%^&*+|:?><,.;[]{}()\n\t\v\b\r\a\\\?\'\" ") != -1)
			return TRUE;
        else
		    return FALSE;
	}

	BOOL CheckVietnamString(const CString& strChk)
	{
		int size = 0;
		char chBefore = '\0';
		size = strChk.GetLength();

		char strText[MAX_PATH] = {0};
		StringCchCopy(strText, MAX_PATH, strChk.GetString());

		for (int i=0; i<size; ++i)
		{
			if (CheckCharSunjo(strText[i])  &&  !CheckCharMoum(chBefore))
				return TRUE;
			chBefore = strText[i];
		}
		return FALSE;
	}

	BOOL CheckCharSunjo(const char chText)
	{
		const int nSungjo = 5;
		static const unsigned char szSungjo[nSungjo] = { 0xcc, 0xd2, 0xde, 0xec, 0xf2 }; // 성조

		for ( int i = 0; i< nSungjo; ++i )
		{
			if ( chText == szSungjo[i] )
				return TRUE;
		}
		return FALSE;
	}

	BOOL CheckCharMoum(const char chText)
	{
		const int nMoum = 24;				
		/* A, a, E, e, I, i , O, o, U, u Y, y 베트남 모음들 */
		static const unsigned char szMoum[nMoum] = { 0x41, 0x61, 0xc3, 0xe3, 0xc2, 0xe2, 0x45, 0x65, 0xca, 0xea,
											 0x49, 0x69, 0x4f, 0x6f, 0xd4, 0xf4, 0xd5, 0xf5, 0x55, 0x75,
											 0xdd, 0xfd, 0x59, 0x79 };

		for ( int i = 0; i< nMoum; ++i )
		{
			if ( chText == szMoum[i] )
				return TRUE;
		}
		return FALSE;
	}

	CTime CStringToCTime( CString &cs )
	{
		COleDateTime oleTime;
		CTime resultTime;

		if ( oleTime.ParseDateTime( cs ) )
		{
			SYSTEMTIME st;

			if(oleTime.GetAsSystemTime(st) )
			{
				resultTime = st;	// UTC, GMT time value
			}
			else
			{
				// ERROR HERE
				resultTime = 0;
			}
		}
		else
		{
			// ERROR HERE;
			resultTime = 0;
		}

		return resultTime;

	}

	BOOL CheckString_Special( const CString & strChk )
	{
		if( strChk.FindOneOf("_~!@#$%^&*+|:?><,.;[]{}()\n\t\v\b\r\a\\\?\'\" ") != -1 )
		{
			return TRUE;
		}

		return FALSE;
	}

	BOOL CheckString_Special2( const CString & strChk )
	{
		if( strChk.FindOneOf("~!#$%^&*+|:?><,;[]{}()\n\t\v\b\r\a\\\?\'\" ") != -1 )
		{
			return TRUE;
		}

		return FALSE;
	}

	BOOL CheckString_Letter( const CString & strChk )
	{
		if( strChk.FindOneOf("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ") != -1 )
		{
			return TRUE;
		}

		return FALSE;
	}

    // Shared by character/club/pet names and chat. Name punctuation and banned
    // words are checked separately by CheckString and CRanFilter at the callers.
    static BOOL CheckThaiUnicode(const std::wstring& text)
    {
        bool thaiBase = false;
        unsigned int marks = 0;
        for (size_t i = 0; i < text.length(); ++i)
        {
            const wchar_t c = text[i];
            if (c >= 0x0E01 && c <= 0x0E2E)
            {
                thaiBase = true;
                marks = 0;
                continue;
            }

            unsigned int mark = 0;
            if (c == 0x0E31 || (c >= 0x0E34 && c <= 0x0E39))
                mark = 1; // upper/lower vowel
            else if (c >= 0x0E48 && c <= 0x0E4B)
                mark = 2; // tone
            else if (c == 0x0E3A || c == 0x0E47 || (c >= 0x0E4C && c <= 0x0E4E))
                mark = 4; // diacritic
            if (mark != 0)
            {
                if (!thaiBase || (marks & mark) != 0)
                    return FALSE;
                marks |= mark;
                continue;
            }

            // Printable ASCII includes English, digits, spaces and chat punctuation.
            // Reject undefined Thai code points and replacement/control characters.
            if (!((c >= 0x0020 && c <= 0x007E) ||
                  (c >= 0x0E2F && c <= 0x0E33 && c != 0x0E31) ||
                  (c >= 0x0E3F && c <= 0x0E46) ||
                  (c >= 0x0E4F && c <= 0x0E5B)))
                return FALSE;
            thaiBase = false;
            marks = 0;
        }
        return TRUE;
    }

    static BOOL CheckThaiStringNative(const CString& text)
    {
        if (text.IsEmpty())
            return TRUE; // empty-name and length rules remain at the callers
#ifdef _UNICODE
        return CheckThaiUnicode(std::wstring(text.GetString(), text.GetLength()));
#else
        // The legacy UI/network uses Windows Thai (874); GS script UI can supply
        // UTF-8 before converting to the network encoding. Do not depend on OS ACP.
        const int utfLength = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
            text.GetString(), text.GetLength(), NULL, 0);
        if (utfLength > 0)
        {
            std::wstring unicode(utfLength, L'\0');
            if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                    text.GetString(), text.GetLength(), &unicode[0], utfLength) == utfLength &&
                CheckThaiUnicode(unicode))
                return TRUE;
        }
        const int thaiLength = MultiByteToWideChar(874, 0,
            text.GetString(), text.GetLength(), NULL, 0);
        if (thaiLength <= 0)
            return FALSE;
        std::wstring unicode(thaiLength, L'\0');
        if (MultiByteToWideChar(874, 0, text.GetString(), text.GetLength(),
                &unicode[0], thaiLength) != thaiLength)
            return FALSE;
        return CheckThaiUnicode(unicode);
#endif
    }

    BOOL InitThaiDLL()
    {
#ifdef _WIN64
        // ThaiCheck.dll in this distribution is x86 and exports an old CString ABI.
        // The x64 programs use the native checker in SigmaCore instead.
        return TRUE;
#else
        if (m_hCheckStrDLL && m_pCheckString)
            return TRUE;
        m_hCheckStrDLL = LoadLibrary("ThaiCheck.dll");
        if (!m_hCheckStrDLL)
            return FALSE;
        m_pCheckString = (BOOL (_stdcall*)(CString))
            GetProcAddress(m_hCheckStrDLL, "IsCompleteThaiChar");
        if (!m_pCheckString)
        {
            FreeLibrary(m_hCheckStrDLL);
            m_hCheckStrDLL = NULL;
            return FALSE;
        }
        return TRUE;
#endif
    }

    BOOL ReleaseThaiDLL()
    {
        if (m_hCheckStrDLL)
            FreeLibrary(m_hCheckStrDLL);
        m_hCheckStrDLL = NULL;
        m_pCheckString = NULL;
        return TRUE;
    }

    BOOL CheckThaiString(const CString& strChk)
    {
#ifndef _WIN64
        if (m_pCheckString)
            return m_pCheckString(strChk);
#endif
        return CheckThaiStringNative(strChk);
    }
} // namespace STRUTIL

void CSEPARATOR::Register ( char cSEP )
{
	m_Separator.push_back ( cSEP );
	std::sort ( m_Separator.begin(), m_Separator.end() );
}

void CSEPARATOR::Clear ()
{
	m_Separator.clear();
}

inline bool CSEPARATOR::IsSeparator ( char cVALUE )
{
	return STRUTIL::binary_search ( &m_Separator[0], (DWORD)m_Separator.size(), cVALUE );
}

bool CSEPARATOR::DoSeparate ( const std::string& strSource, std::vector<std::string> &strArray )
{
	strArray.clear();
	std::string strtemp;
	strtemp.reserve ( strSource.size() );

	//CString StrTemp;
	int nLength = (int)strSource.length();
	const char* szSOURCE = strSource.c_str();

	for ( int i=0; i<nLength; )
	{
		char cVAL = szSOURCE[i];

		if ( CHARSET::IsLeadChar(cVAL) )
		{
			strtemp += cVAL;
			++i;

			if ( i<nLength )
			{
				strtemp += szSOURCE[i];
				++i;
			}

			continue;
		}

		if ( !IsSeparator(cVAL) )
		{
			strtemp += cVAL;
			++i;
			continue;
		}

		++i;

		//	분리된 스트링 추가.
		if ( !strtemp.empty() )
		{
			strArray.push_back ( strtemp );
			strtemp = "";
		}
	}

	//	분리된 스트링 추가.
	if ( !strtemp.empty() )
	{
		strArray.push_back ( strtemp );
	}

	return FALSE;
}

