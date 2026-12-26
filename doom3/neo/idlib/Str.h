/*
===========================================================================

Doom 3 GPL Source Code
Copyright (C) 1999-2011 id Software LLC, a ZeniMax Media company.

This file is part of the Doom 3 GPL Source Code (?Doom 3 Source Code?).

Doom 3 Source Code is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Doom 3 Source Code is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Doom 3 Source Code.  If not, see <http://www.gnu.org/licenses/>.

In addition, the Doom 3 Source Code is also subject to certain additional terms. You should have received a copy of these additional terms immediately following the terms and conditions of the GNU General Public License which accompanied the Doom 3 Source Code.  If not, please request a copy in writing from id Software at the address below.

If you have questions concerning this license or the applicable additional terms, you may contact in writing id Software LLC, c/o ZeniMax Media Inc., Suite 120, Rockville, Maryland 20850 USA.

===========================================================================
*/

#ifndef __STR_H__
#define __STR_H__

/*
===============================================================================

	Character string

===============================================================================
*/

// these library functions should not be used for cross platform compatibility
#define strcmp			idStr::Cmp		// use_idStr_Cmp
#define strncmp			use_idStr_Cmpn

#if defined( StrCmpN )
#undef StrCmpN
#endif
#define StrCmpN			use_idStr_Cmpn

#if defined( strcmpi )
#undef strcmpi
#endif
#define strcmpi			use_idStr_Icmp

#if defined( StrCmpI )
#undef StrCmpI
#endif
#define StrCmpI			use_idStr_Icmp

#if defined( StrCmpNI )
#undef StrCmpNI
#endif
#define StrCmpNI		use_idStr_Icmpn

#define stricmp			idStr::Icmp		// use_idStr_Icmp
#define _stricmp		use_idStr_Icmp
#define strcasecmp		use_idStr_Icmp
#define strnicmp		use_idStr_Icmpn
#define _strnicmp		use_idStr_Icmpn
#define _memicmp		use_idStr_Icmpn
#define snprintf		use_idStr_snPrintf
#define _snprintf		use_idStr_snPrintf
#define vsnprintf		use_idStr_vsnPrintf
#define _vsnprintf		use_idStr_vsnPrintf

class idVec4;

#ifndef FILE_HASH_SIZE
#define FILE_HASH_SIZE		1024
#endif

#ifdef _SPLASHDAMAGE
const int COLOR_BITS				= 31;
#endif

// color escape character
const int C_COLOR_ESCAPE			= '^';
const int C_COLOR_DEFAULT			= '0';
const int C_COLOR_RED				= '1';
const int C_COLOR_GREEN				= '2';
const int C_COLOR_YELLOW			= '3';
const int C_COLOR_BLUE				= '4';
const int C_COLOR_CYAN				= '5';
const int C_COLOR_MAGENTA			= '6';
const int C_COLOR_WHITE				= '7';
const int C_COLOR_GRAY				= '8';
const int C_COLOR_BLACK				= '9';
#ifdef _SPLASHDAMAGE
const int C_COLOR_LTGREY			= ':';
const int C_COLOR_MDGREEN			= '<';
const int C_COLOR_MDYELLOW			= '=';
const int C_COLOR_MDBLUE			= '>';
const int C_COLOR_MDRED				= '?';
const int C_COLOR_LTORANGE			= 'A';
const int C_COLOR_MDCYAN			= 'B';
const int C_COLOR_MDPURPLE			= 'C';
const int C_COLOR_ORANGE			= 'D';
#endif

// color escape string
#define S_COLOR_DEFAULT				"^0"
#define S_COLOR_RED					"^1"
#define S_COLOR_GREEN				"^2"
#define S_COLOR_YELLOW				"^3"
#define S_COLOR_BLUE				"^4"
#define S_COLOR_CYAN				"^5"
#define S_COLOR_MAGENTA				"^6"
#define S_COLOR_WHITE				"^7"
#define S_COLOR_GRAY				"^8"
#define S_COLOR_BLACK				"^9"

#ifdef _RAVEN
// RAVEN BEGIN
// bdube: added
const int C_COLOR_CONSOLE			= ':';
// RAVEN END

// bdube: added
#define S_COLOR_CONSOLE				"^:"
// ddynerman: team colors
#define S_COLOR_MARINE				"^c683"
#define S_COLOR_STROGG				"^c950"
#define S_COLOR_ALERT				"^c920"
// ddynerman: MP icons
#define I_VOICE_ENABLED				"^ivce"
#define I_VOICE_DISABLED			"^ivcd"
#define I_FRIEND_ENABLED			"^ifde"
#define I_FRIEND_DISABLED			"^ifdd"
#define I_FLAG_MARINE				"^iflm"
#define I_FLAG_STROGG				"^ifls"
#define I_READY						"^iyrd"
#define I_NOT_READY					"^inrd"
// ddynerman: MP icons
#define I_VOICE_ENABLED				"^ivce"
#define I_VOICE_DISABLED			"^ivcd"
#define I_FRIEND_ENABLED			"^ifde"
#define I_FRIEND_DISABLED			"^ifdd"
#define I_FLAG_MARINE				"^iflm"
#define I_FLAG_STROGG				"^ifls"
#define I_READY						"^iyrd"
#define I_NOT_READY					"^inrd"

// RAVEN BEGIN
// bdube: string escape codes
#define S_ESCAPE_UNKNOWN			BIT(0)
#define S_ESCAPE_COLOR				BIT(1)
#define S_ESCAPE_COLORINDEX			BIT(2)
#define S_ESCAPE_ICON				BIT(3)
#define S_ESCAPE_COMMAND			BIT(4)
#define	S_ESCAPE_ALL				( S_ESCAPE_COLOR | S_ESCAPE_COLORINDEX | S_ESCAPE_ICON | S_ESCAPE_COMMAND )
// RAVEN END
#elif defined(_SPLASHDAMAGE)
#define S_COLOR_LTGREY				"^:"
#define S_COLOR_MDGREEN				"^<"
#define S_COLOR_MDYELLOW			"^="
#define S_COLOR_MDBLUE				"^>"
#define S_COLOR_MDRED				"^?"
#define S_COLOR_LTORANGE			"^A"
#define S_COLOR_MDCYAN				"^B"
#define S_COLOR_MDPURPLE			"^C"
#define S_COLOR_ORANGE				"^D"
#endif

// make idStr a multiple of 16 bytes long
// don't make too large to keep memory requirements to a minimum
const int STR_ALLOC_BASE			= 20;
const int STR_ALLOC_GRAN			= 32;

typedef enum {
	MEASURE_SIZE = 0,
	MEASURE_BANDWIDTH
} Measure_t;
#ifdef _SPLASHDAMAGE
#ifdef ID_THREAD_SAFE_STR
typedef idDynamicBlockAlloc< char, 1<<18, 128, true >	stringDataAllocator_t;
#else
typedef idDynamicBlockAlloc< char, 1<<18, 128, false >	stringDataAllocator_t;
#endif
#endif

#ifdef _WCHAR_LANG
enum utf8Encoding_t
{
    UTF8_PURE_ASCII,		// no characters with values > 127
    UTF8_ENCODED_BOM,		// characters > 128 encoded with UTF8, but no byte-order-marker at the beginning
    UTF8_ENCODED_NO_BOM,	// characters > 128 encoded with UTF8, with a byte-order-marker at the beginning
    UTF8_INVALID,			// has values > 127 but isn't valid UTF8
    UTF8_INVALID_BOM		// has a byte-order-marker at the beginning, but isn't valuid UTF8 -- it's messed up
};
#endif

class idStr
{

	public:
#ifdef _SPLASHDAMAGE
	    struct hmsFormat_t {
	        hmsFormat_t() : showZeroMinutes( false ), showZeroHours( false ), showZeroSeconds( true ) {}
	        bool showZeroMinutes;
	        bool showZeroHours;
	        bool showZeroSeconds;
	    };
#endif

		idStr(void);
		idStr(const idStr &text);
		idStr(const idStr &text, int start, int end);
		idStr(const char *text);
		idStr(const char *text, int start, int end);
		explicit idStr(const bool b);
		explicit idStr(const char c);
		explicit idStr(const int i);
		explicit idStr(const unsigned u);
		explicit idStr(const float f);
		~idStr(void);

		size_t				Size(void) const;
		const char 		*c_str(void) const;
		operator			const char *(void) const;
		operator			const char *(void);

		char				operator[](int index) const;
		char 				&operator[](int index);

		void				operator=(const idStr &text);
		void				operator=(const char *text);

		friend idStr		operator+(const idStr &a, const idStr &b);
		friend idStr		operator+(const idStr &a, const char *b);
		friend idStr		operator+(const char *a, const idStr &b);

		friend idStr		operator+(const idStr &a, const float b);
		friend idStr		operator+(const idStr &a, const int b);
		friend idStr		operator+(const idStr &a, const unsigned b);
		friend idStr		operator+(const idStr &a, const bool b);
		friend idStr		operator+(const idStr &a, const char b);

		idStr 				&operator+=(const idStr &a);
		idStr 				&operator+=(const char *a);
		idStr 				&operator+=(const float a);
		idStr 				&operator+=(const char a);
		idStr 				&operator+=(const int a);
		idStr 				&operator+=(const unsigned a);
		idStr 				&operator+=(const bool a);

		// case sensitive compare
		friend bool			operator==(const idStr &a, const idStr &b);
		friend bool			operator==(const idStr &a, const char *b);
		friend bool			operator==(const char *a, const idStr &b);

		// case sensitive compare
		friend bool			operator!=(const idStr &a, const idStr &b);
		friend bool			operator!=(const idStr &a, const char *b);
		friend bool			operator!=(const char *a, const idStr &b);

		// case sensitive compare
		int					Cmp(const char *text) const;
		int					Cmpn(const char *text, int n) const;
		int					CmpPrefix(const char *text) const;

		// case insensitive compare
		int					Icmp(const char *text) const;
		int					Icmpn(const char *text, int n) const;
		int					IcmpPrefix(const char *text) const;
#ifdef _RAVEN
// RAVEN BEGIN
// bdube: changed to escapes
        int                 IcmpNoEscape( const char *text ) const;
// RAVEN END
// RAVEN BEGIN
// bdube: escape codes
	    static int			IsEscape( const char *s, int* type = NULL );
// bdube: escapes
	    int					IsEscape( int* type = NULL ) const;
        static int          IcmpNoEscape( const char *s1, const char *s2 );

	    static char *		RemoveEscapes( char *s, int escapes = S_ESCAPE_ALL );
	    idStr &				RemoveEscapes ( int escapes = S_ESCAPE_ALL );
// RAVEN END
//
	    idStr &				ReplaceChar( const char from, const char to );
#endif
#ifdef _RAVEN
// jmarshall: bot
	    void				StripDoubleQuotes(void);
#endif


		// case insensitive compare ignoring color
		int					IcmpNoColor(const char *text) const;

		// compares paths and makes sure folders come first
		int					IcmpPath(const char *text) const;
		int					IcmpnPath(const char *text, int n) const;
		int					IcmpPrefixPath(const char *text) const;

		int					Length(void) const;
		int					Allocated(void) const;
		void				Empty(void);
		bool				IsEmpty(void) const;
		void				Clear(void);
		void				Append(const char a);
		void				Append(const idStr &text);
		void				Append(const char *text);
		void				Append(const char *text, int len);
		void				Insert(const char a, int index);
		void				Insert(const char *text, int index);
		void				ToLower(void);
		void				ToUpper(void);
		bool				IsNumeric(void) const;
		bool				IsColor(void) const;
#ifdef _SPLASHDAMAGE
    	bool				IsHexColor( void ) const;
#endif
		bool				HasLower(void) const;
		bool				HasUpper(void) const;
		int					LengthWithoutColors(void) const;
		idStr 				&RemoveColors(void);
#ifdef _RAVEN
// RAVEN BEGIN
// abahr
	    void				Split( idList<idStr>& list, const char delimiter = ',', const char groupDelimiter = '\''  ) { Split( c_str(), list, delimiter, groupDelimiter ); }
	    static void			Split( const char* source, idList<idStr>& list, const char delimiter = ',', const char groupDelimiter = '\''  );
// RAVEN END
		bool				Filter(const char *filter) const { return Filter(filter, true); }
#endif
		void				CapLength(int);
		void				Fill(const char ch, int newlen);

		int					Find(const char c, int start = 0, int end = -1) const;
		int					Find(const char *text, bool casesensitive = true, int start = 0, int end = -1) const;
		bool				Filter(const char *filter, bool casesensitive) const;
		int					Last(const char c) const;						// return the index to the last occurance of 'c', returns -1 if not found
		const char 		*Left(int len, idStr &result) const;			// store the leftmost 'len' characters in the result
		const char 		*Right(int len, idStr &result) const;			// store the rightmost 'len' characters in the result
		const char 		*Mid(int start, int len, idStr &result) const;	// store 'len' characters starting at 'start' in result
		idStr				Left(int len) const;							// return the leftmost 'len' characters
		idStr				Right(int len) const;							// return the rightmost 'len' characters
		idStr				Mid(int start, int len) const;				// return 'len' characters starting at 'start'
		void				StripLeading(const char c);					// strip char from front as many times as the char occurs
		void				StripLeading(const char *string);				// strip string from front as many times as the string occurs
		bool				StripLeadingOnce(const char *string);			// strip string from front just once if it occurs
		void				StripTrailing(const char c);					// strip char from end as many times as the char occurs
		void				StripTrailing(const char *string);			// strip string from end as many times as the string occurs
		bool				StripTrailingOnce(const char *string);		// strip string from end just once if it occurs
		void				Strip(const char c);							// strip char from front and end as many times as the char occurs
		void				Strip(const char *string);					// strip string from front and end as many times as the string occurs
		void				StripTrailingWhitespace(void);				// strip trailing white space characters
		idStr 				&StripQuotes(void);							// strip quotes around string
		void				Replace(const char *old, const char *nw);
#ifdef _SPLASHDAMAGE
    	void				StripLeadingWhiteSpace( void );					// strip leading white space characters
   	 	void				StripTrailingWhiteSpace( void );				// strip trailing white space characters
    	void				ReplaceFirst( const char *old, const char *nw );
    	void				ReplaceChar( char oldChar, char newChar );
    	void				EraseRange( int start, int len = INVALID_POSITION );
#endif

		// file name methods
		int					FileNameHash(void) const;						// hash key for the filename (skips extension)
#ifdef _SPLASHDAMAGE
		int					FileNameHash( const int hashSize ) const;						// hash key for the filename (skips extension)
    	idStr &				CollapsePath( void );							// where possible removes /../ and /./ from path
    	idStr &				SlashesToBackSlashes( void );					// convert slashes
#endif
		idStr 				&BackSlashesToSlashes(void);					// convert slashes
		idStr 				&SetFileExtension(const char *extension);		// set the given file extension
		idStr 				&StripFileExtension(void);						// remove any file extension
		idStr 				&StripAbsoluteFileExtension(void);				// remove any file extension looking from front (useful if there are multiple .'s)
		idStr 				&DefaultFileExtension(const char *extension);	// if there's no file extension use the default
		idStr 				&DefaultPath(const char *basepath);			// if there's no path use the default
		void				AppendPath(const char *text);					// append a partial path
		idStr 				&StripFilename(void);							// remove the filename from a path
		idStr 				&StripPath(void);								// remove the path from the filename
		void				ExtractFilePath(idStr &dest) const;			// copy the file path to another string
		void				ExtractFileName(idStr &dest) const;			// copy the filename to another string
		void				ExtractFileBase(idStr &dest) const;			// copy the filename minus the extension to another string
		void				ExtractFileExtension(idStr &dest) const;		// copy the file extension to another string
		bool				CheckExtension(const char *ext);
#ifdef _SPLASHDAMAGE
    	idStr&				CleanFilename( void );							// strips bad characters
    	bool				IsValidEmailAddress( void );
    	idStr&				CollapseColors( void );							// removes redundant color codes
#endif

		// char * methods to replace library functions
		static int			Length(const char *s);
		static char 		*ToLower(char *s);
		static char 		*ToUpper(char *s);
		static bool			IsNumeric(const char *s);
		static bool			IsColor(const char *s);
#ifdef _SPLASHDAMAGE
    	static bool			IsHexColor( const char *s );
#endif
		static bool			HasLower(const char *s);
		static bool			HasUpper(const char *s);
		static int			LengthWithoutColors(const char *s);
		static char 		*RemoveColors(char *s);
#ifdef _SPLASHDAMAGE
    	static bool			IsBadFilenameChar( char c );
    	static char *		CleanFilename( char *s );
#endif
		static int			Cmp(const char *s1, const char *s2);
		static int			Cmpn(const char *s1, const char *s2, int n);
		static int			Icmp(const char *s1, const char *s2);
		static int			Icmpn(const char *s1, const char *s2, int n);
		static int			IcmpNoColor(const char *s1, const char *s2);
		static int			IcmpPath(const char *s1, const char *s2);			// compares paths and makes sure folders come first
		static int			IcmpnPath(const char *s1, const char *s2, int n);	// compares paths and makes sure folders come first
		static void			Append(char *dest, int size, const char *src);
		static void			Copynz(char *dest, const char *src, int destsize);
		static int			snPrintf(char *dest, int size, const char *fmt, ...) id_attribute((format(printf,3,4)));
		static int			vsnPrintf(char *dest, int size, const char *fmt, va_list argptr);
		static int			FindChar(const char *str, const char c, int start = 0, int end = -1);
		static int			FindText(const char *str, const char *text, bool casesensitive = true, int start = 0, int end = -1);
		static bool			Filter(const char *filter, const char *name, bool casesensitive);
		static void			StripMediaName(const char *name, idStr &mediaName);
		static bool			CheckExtension(const char *name, const char *ext);
		static const char 	*FloatArrayToString(const float *array, const int length, const int precision);
#ifdef _SPLASHDAMAGE
    	static bool			IsValidEmailAddress( const char* address );

    	static const char*	MS2HMS( double ms, const hmsFormat_t& formatSpec = defaultHMSFormat );
#endif

		// hash keys
		static int			Hash(const char *string);
		static int			Hash(const char *string, int length);
		static int			IHash(const char *string);					// case insensitive
		static int			IHash(const char *string, int length);		// case insensitive

		// character methods
		static char			ToLower(char c);
		static char			ToUpper(char c);
		static bool			CharIsPrintable(int c);
		static bool			CharIsLower(int c);
		static bool			CharIsUpper(int c);
		static bool			CharIsAlpha(int c);
		static bool			CharIsNumeric(int c);
		static bool			CharIsNewLine(char c);
		static bool			CharIsTab(char c);
		static int			ColorIndex(int c);
		static idVec4 		&ColorForIndex(int i);
#ifdef _SPLASHDAMAGE
		static int			ColorChar(int c);
		static const idVec4&ColorForChar( int c );
    	static bool			CharIsHex( int c );
    	static const char*	StrForColorIndex( int i );
    	static int			HexForChar( int c );
    	void				SetStaticBuffer( char *buffer, int l );
		static int			FileNameHash( const char *string, const int hashSize );	// hash key for the filename (skips extension)
#endif

		friend int			sprintf(idStr &dest, const char *fmt, ...);
		friend int			vsprintf(idStr &dest, const char *fmt, va_list ap);

		void				ReAllocate(int amount, bool keepold);				// reallocate string data buffer
		void				FreeData(void);									// free allocated string memory

		// format value in the given measurement with the best unit, returns the best unit
		int					BestUnit(const char *format, float value, Measure_t measure);
		// format value in the requested unit and measurement
		void				SetUnit(const char *format, float value, int unit, Measure_t measure);

		static void			InitMemory(void);
		static void			ShutdownMemory(void);
		static void			PurgeMemory(void);
		static void			ShowMemoryUsage_f(const idCmdArgs &args);

#ifdef _SPLASHDAMAGE
    	static void			SetStringAllocator( stringDataAllocator_t* allocator );
#endif
		int					DynamicMemoryUsed() const;
		static idStr		FormatNumber(int number);

#ifdef _WCHAR_LANG
        ID_INLINE int			UTF8Length() const;
        ID_INLINE uint32_t		UTF8Char( int& idx ) const;
        static int				UTF8Length( const byte* s );
        static ID_INLINE uint32_t UTF8Char( const char* s, int& idx );
        static uint32_t			UTF8Char( const byte* s, int& idx );
        void					AppendUTF8Char( uint32_t c );
        ID_INLINE void			ConvertToUTF8();
        static bool				IsValidUTF8( const uint8_t* s, const int maxLen, utf8Encoding_t& encoding );
        static ID_INLINE bool	IsValidUTF8( const char* s, const int maxLen, utf8Encoding_t& encoding )
        {
            return IsValidUTF8( ( const uint8_t* )s, maxLen, encoding );
        }
        static ID_INLINE bool	IsValidUTF8( const uint8_t* s, const int maxLen );
        static ID_INLINE bool	IsValidUTF8( const char* s, const int maxLen )
        {
            return IsValidUTF8( ( const uint8_t* )s, maxLen );
        }
        ID_INLINE void		    CopyRange( const char* text, int start, int end );

		// faster if assume is ASCII or UTF8
        static ID_INLINE bool	IsPureASCII( const uint8_t* s, const int maxLen ) {
			for( int i = 0; s[ i ] != '\0' && i < maxLen; i++ )
			{
				if( s[i] >= 0x80 )
					return false;
			}
            return true;
        }
        static ID_INLINE bool	IsPureASCII( const char* s, const int maxLen ) {
            return IsPureASCII( ( const uint8_t* )s, maxLen );
        }
#endif
		static int          	Split(idList<idStr> &ret, const char *macros, char ch = ',');
		static int          	SplitUnique(idList<idStr> &ret, const char *macros, char ch = ',');
        static int          	Joint(idStr &ret, const idList<idStr> &list, const char *ch = ",");
        static int          	JointUnique(idStr &ret, const idList<idStr> &list, const char *ch = ",");
		static void 			StripWhitespace(idStr &str);
		void					Format(const char *text, ...);
		void					Format(const char *text, va_list ap);
		void					AppendFormat(const char *text, ...);
		void					AppendFormat(const char *text, va_list ap);

#ifdef _SPLASHDAMAGE //karin: compat for DOOM3
		void				operator=(const wchar_t *text);

		static void			Append( char *dest, int size, const wchar_t *src );
		static void			Copynz( char *dest, const wchar_t *src, int destsize );
#endif

	protected:
		int					len;
		char 				*data;
#ifdef _SPLASHDAMAGE
		/*
		 * > 0: allocate in heap
		 * < 0: static buffer
		 */
#endif
		int					alloced;
		char				baseBuffer[ STR_ALLOC_BASE ];

		void				Init(void);										// initialize string using base buffer
		void				EnsureAlloced(int amount, bool keepold = true);	// ensure string data buffer is large anough

#ifdef _SPLASHDAMAGE
	    static				stringDataAllocator_t*	stringDataAllocator;
	    static				bool					stringAllocatorIsShared;
	    static hmsFormat_t	defaultHMSFormat;
    
	public:
	    static const int	INVALID_POSITION = -1;
#endif
};

char 					*va(const char *fmt, ...) id_attribute((format(printf,1,2)));
#ifdef _SPLASHDAMAGE
char *					va_floatstring( const char *fmt, ... );
#endif


ID_INLINE void idStr::EnsureAlloced(int amount, bool keepold)
{
#ifdef _SPLASHDAMAGE
	if ( amount > abs(alloced) )
#else
	if (amount > alloced)
#endif
	{
		ReAllocate(amount, keepold);
	}
}

ID_INLINE void idStr::Init(void)
{
	len = 0;
#ifdef _SPLASHDAMAGE
	alloced = -STR_ALLOC_BASE;
#else
	alloced = STR_ALLOC_BASE;
#endif
	data = baseBuffer;
	data[ 0 ] = '\0';
#ifdef ID_DEBUG_UNINITIALIZED_MEMORY
	memset(baseBuffer, 0, sizeof(baseBuffer));
#endif
}

ID_INLINE idStr::idStr(void)
{
	Init();
}

ID_INLINE idStr::idStr(const idStr &text)
{
	int l;

	Init();
	l = text.Length();
	EnsureAlloced(l + 1);
	strcpy(data, text.data);
	len = l;
}

ID_INLINE idStr::idStr(const idStr &text, int start, int end)
{
	int i;
	int l;

	Init();

	if (end > text.Length()) {
		end = text.Length();
	}

	if (start > text.Length()) {
		start = text.Length();
	} else if (start < 0) {
		start = 0;
	}

	l = end - start;

	if (l < 0) {
		l = 0;
	}

	EnsureAlloced(l + 1);

	for (i = 0; i < l; i++) {
		data[ i ] = text[ start + i ];
	}

	data[ l ] = '\0';
	len = l;
}

ID_INLINE idStr::idStr(const char *text)
{
	int l;

	Init();

	if (text) {
		l = strlen(text);
		EnsureAlloced(l + 1);
		strcpy(data, text);
		len = l;
	}
}

ID_INLINE idStr::idStr(const char *text, int start, int end)
{
	int i;
	int l = strlen(text);

	Init();

	if (end > l) {
		end = l;
	}

	if (start > l) {
		start = l;
	} else if (start < 0) {
		start = 0;
	}

	l = end - start;

	if (l < 0) {
		l = 0;
	}

	EnsureAlloced(l + 1);

	for (i = 0; i < l; i++) {
		data[ i ] = text[ start + i ];
	}

	data[ l ] = '\0';
	len = l;
}

ID_INLINE idStr::idStr(const bool b)
{
	Init();
	EnsureAlloced(2);
	data[ 0 ] = b ? '1' : '0';
	data[ 1 ] = '\0';
	len = 1;
}

ID_INLINE idStr::idStr(const char c)
{
	Init();
	EnsureAlloced(2);
	data[ 0 ] = c;
	data[ 1 ] = '\0';
	len = 1;
}

ID_INLINE idStr::idStr(const int i)
{
	char text[ 64 ];
	int l;

	Init();
	l = sprintf(text, "%d", i);
	EnsureAlloced(l + 1);
	strcpy(data, text);
	len = l;
}

ID_INLINE idStr::idStr(const unsigned u)
{
	char text[ 64 ];
	int l;

	Init();
	l = sprintf(text, "%u", u);
	EnsureAlloced(l + 1);
	strcpy(data, text);
	len = l;
}

ID_INLINE idStr::idStr(const float f)
{
	char text[ 64 ];
	int l;

	Init();
	l = idStr::snPrintf(text, sizeof(text), "%f", f);

	while (l > 0 && text[l-1] == '0') text[--l] = '\0';

	while (l > 0 && text[l-1] == '.') text[--l] = '\0';

	EnsureAlloced(l + 1);
	strcpy(data, text);
	len = l;
}

ID_INLINE idStr::~idStr(void)
{
	FreeData();
}

ID_INLINE size_t idStr::Size(void) const
{
	return sizeof(*this) + Allocated();
}

ID_INLINE const char *idStr::c_str(void) const
{
	return data;
}

ID_INLINE idStr::operator const char *(void)
{
	return c_str();
}

ID_INLINE idStr::operator const char *(void) const
{
	return c_str();
}

ID_INLINE char idStr::operator[](int index) const
{
	assert((index >= 0) && (index <= len));
	return data[ index ];
}

ID_INLINE char &idStr::operator[](int index)
{
	assert((index >= 0) && (index <= len));
	return data[ index ];
}

ID_INLINE void idStr::operator=(const idStr &text)
{
    if (&text == this)
    {
        return;
    }

	int l;

	l = text.Length();
	EnsureAlloced(l + 1, false);
	memcpy(data, text.data, l);
	data[l] = '\0';
	len = l;
}

ID_INLINE idStr operator+(const idStr &a, const idStr &b)
{
	idStr result(a);
	result.Append(b);
	return result;
}

ID_INLINE idStr operator+(const idStr &a, const char *b)
{
	idStr result(a);
	result.Append(b);
	return result;
}

ID_INLINE idStr operator+(const char *a, const idStr &b)
{
	idStr result(a);
	result.Append(b);
	return result;
}

ID_INLINE idStr operator+(const idStr &a, const bool b)
{
	idStr result(a);
	result.Append(b ? "true" : "false");
	return result;
}

ID_INLINE idStr operator+(const idStr &a, const char b)
{
	idStr result(a);
	result.Append(b);
	return result;
}

ID_INLINE idStr operator+(const idStr &a, const float b)
{
	char	text[ 64 ];
	idStr	result(a);

	sprintf(text, "%f", b);
	result.Append(text);

	return result;
}

ID_INLINE idStr operator+(const idStr &a, const int b)
{
	char	text[ 64 ];
	idStr	result(a);

	sprintf(text, "%d", b);
	result.Append(text);

	return result;
}

ID_INLINE idStr operator+(const idStr &a, const unsigned b)
{
	char	text[ 64 ];
	idStr	result(a);

	sprintf(text, "%u", b);
	result.Append(text);

	return result;
}

ID_INLINE idStr &idStr::operator+=(const float a)
{
	char text[ 64 ];

	sprintf(text, "%f", a);
	Append(text);

	return *this;
}

ID_INLINE idStr &idStr::operator+=(const int a)
{
	char text[ 64 ];

	sprintf(text, "%d", a);
	Append(text);

	return *this;
}

ID_INLINE idStr &idStr::operator+=(const unsigned a)
{
	char text[ 64 ];

	sprintf(text, "%u", a);
	Append(text);

	return *this;
}

ID_INLINE idStr &idStr::operator+=(const idStr &a)
{
	Append(a);
	return *this;
}

ID_INLINE idStr &idStr::operator+=(const char *a)
{
	Append(a);
	return *this;
}

ID_INLINE idStr &idStr::operator+=(const char a)
{
	Append(a);
	return *this;
}

ID_INLINE idStr &idStr::operator+=(const bool a)
{
	Append(a ? "true" : "false");
	return *this;
}

ID_INLINE bool operator==(const idStr &a, const idStr &b)
{
	return (!idStr::Cmp(a.data, b.data));
}

ID_INLINE bool operator==(const idStr &a, const char *b)
{
	assert(b);
	return (!idStr::Cmp(a.data, b));
}

ID_INLINE bool operator==(const char *a, const idStr &b)
{
	assert(a);
	return (!idStr::Cmp(a, b.data));
}

ID_INLINE bool operator!=(const idStr &a, const idStr &b)
{
	return !(a == b);
}

ID_INLINE bool operator!=(const idStr &a, const char *b)
{
	return !(a == b);
}

ID_INLINE bool operator!=(const char *a, const idStr &b)
{
	return !(a == b);
}

ID_INLINE int idStr::Cmp(const char *text) const
{
	assert(text);
	return idStr::Cmp(data, text);
}

ID_INLINE int idStr::Cmpn(const char *text, int n) const
{
	assert(text);
	return idStr::Cmpn(data, text, n);
}

ID_INLINE int idStr::CmpPrefix(const char *text) const
{
	assert(text);
	return idStr::Cmpn(data, text, strlen(text));
}

ID_INLINE int idStr::Icmp(const char *text) const
{
	assert(text);
	return idStr::Icmp(data, text);
}

ID_INLINE int idStr::Icmpn(const char *text, int n) const
{
	assert(text);
	return idStr::Icmpn(data, text, n);
}

ID_INLINE int idStr::IcmpPrefix(const char *text) const
{
	assert(text);
	return idStr::Icmpn(data, text, strlen(text));
}

ID_INLINE int idStr::IcmpNoColor(const char *text) const
{
	assert(text);
	return idStr::IcmpNoColor(data, text);
}

ID_INLINE int idStr::IcmpPath(const char *text) const
{
	assert(text);
	return idStr::IcmpPath(data, text);
}

ID_INLINE int idStr::IcmpnPath(const char *text, int n) const
{
	assert(text);
	return idStr::IcmpnPath(data, text, n);
}

ID_INLINE int idStr::IcmpPrefixPath(const char *text) const
{
	assert(text);
	return idStr::IcmpnPath(data, text, strlen(text));
}

ID_INLINE int idStr::Length(void) const
{
	return len;
}

ID_INLINE int idStr::Allocated(void) const
{
	if (data != baseBuffer) {
#ifdef _SPLASHDAMAGE
		return abs( alloced );
#else
		return alloced;
#endif
	} else {
		return 0;
	}
}

ID_INLINE void idStr::Empty(void)
{
	EnsureAlloced(1);
	data[ 0 ] = '\0';
	len = 0;
}

ID_INLINE bool idStr::IsEmpty(void) const
{
	return (idStr::Cmp(data, "") == 0);
}

ID_INLINE void idStr::Clear(void)
{
	FreeData();
	Init();
}

ID_INLINE void idStr::Append(const char a)
{
	EnsureAlloced(len + 2);
	data[ len ] = a;
	len++;
	data[ len ] = '\0';
}

ID_INLINE void idStr::Append(const idStr &text)
{
	int newLen;
	int i;

	newLen = len + text.Length();
	EnsureAlloced(newLen + 1);

	for (i = 0; i < text.len; i++) {
		data[ len + i ] = text[ i ];
	}

	len = newLen;
	data[ len ] = '\0';
}

ID_INLINE void idStr::Append(const char *text)
{
	int newLen;
	int i;

	if (text) {
		newLen = len + strlen(text);
		EnsureAlloced(newLen + 1);

		for (i = 0; text[ i ]; i++) {
			data[ len + i ] = text[ i ];
		}

		len = newLen;
		data[ len ] = '\0';
	}
}

ID_INLINE void idStr::Append(const char *text, int l)
{
	int newLen;
	int i;

	if (text && l) {
		newLen = len + l;
		EnsureAlloced(newLen + 1);

		for (i = 0; text[ i ] && i < l; i++) {
			data[ len + i ] = text[ i ];
		}

		len = newLen;
		data[ len ] = '\0';
	}
}

ID_INLINE void idStr::Insert(const char a, int index)
{
	int i, l;

	if (index < 0) {
		index = 0;
	} else if (index > len) {
		index = len;
	}

	l = 1;
	EnsureAlloced(len + l + 1);

	for (i = len; i >= index; i--) {
		data[i+l] = data[i];
	}

	data[index] = a;
	len++;
}

ID_INLINE void idStr::Insert(const char *text, int index)
{
	int i, l;

	if (index < 0) {
		index = 0;
	} else if (index > len) {
		index = len;
	}

	l = strlen(text);
	EnsureAlloced(len + l + 1);

	for (i = len; i >= index; i--) {
		data[i+l] = data[i];
	}

	for (i = 0; i < l; i++) {
		data[index+i] = text[i];
	}

	len += l;
}

ID_INLINE void idStr::ToLower(void)
{
	for (int i = 0; data[i]; i++) {
#ifdef _HUMANHEAD
        // HUMANHEAD pdm: cast to unsigned for the sake of western european characters, which use the sign bit
        if ( CharIsUpper( (unsigned char)data[i] ) )
#else
		if (CharIsUpper(data[i]))
#endif
		{
			data[i] += ('a' - 'A');
		}
	}
}

ID_INLINE void idStr::ToUpper(void)
{
	for (int i = 0; data[i]; i++) {
#ifdef _HUMANHEAD
        // HUMANHEAD pdm: cast to unsigned for the sake of western european characters, which use the sign bit
        if ( CharIsLower( (unsigned char)data[i] ) )
#else
		if (CharIsLower(data[i]))
#endif
		{
			data[i] -= ('a' - 'A');
		}
	}
}

ID_INLINE bool idStr::IsNumeric(void) const
{
	return idStr::IsNumeric(data);
}

ID_INLINE bool idStr::IsColor(void) const
{
	return idStr::IsColor(data);
}

#ifdef _SPLASHDAMAGE
ID_INLINE bool idStr::IsHexColor( void ) const
{
    return IsHexColor( data );
}
#endif

ID_INLINE bool idStr::HasLower(void) const
{
	return idStr::HasLower(data);
}

ID_INLINE bool idStr::HasUpper(void) const
{
	return idStr::HasUpper(data);
}

ID_INLINE idStr &idStr::RemoveColors(void)
{
	idStr::RemoveColors(data);
	len = Length(data);
	return *this;
}

ID_INLINE int idStr::LengthWithoutColors(void) const
{
	return idStr::LengthWithoutColors(data);
}

ID_INLINE void idStr::CapLength(int newlen)
{
	if (len <= newlen) {
		return;
	}

	data[ newlen ] = 0;
	len = newlen;
}

ID_INLINE void idStr::Fill(const char ch, int newlen)
{
	EnsureAlloced(newlen + 1);
	len = newlen;
	memset(data, ch, len);
	data[ len ] = 0;
}

ID_INLINE int idStr::Find(const char c, int start, int end) const
{
	if (end == -1) {
		end = len;
	}

	return idStr::FindChar(data, c, start, end);
}

ID_INLINE int idStr::Find(const char *text, bool casesensitive, int start, int end) const
{
	if (end == -1) {
		end = len;
	}

	return idStr::FindText(data, text, casesensitive, start, end);
}

ID_INLINE bool idStr::Filter(const char *filter, bool casesensitive) const
{
	return idStr::Filter(filter, data, casesensitive);
}

ID_INLINE const char *idStr::Left(int len, idStr &result) const
{
	return Mid(0, len, result);
}

ID_INLINE const char *idStr::Right(int len, idStr &result) const
{
	if (len >= Length()) {
		result = *this;
		return result;
	}

	return Mid(Length() - len, len, result);
}

ID_INLINE idStr idStr::Left(int len) const
{
	return Mid(0, len);
}

ID_INLINE idStr idStr::Right(int len) const
{
	if (len >= Length()) {
		return *this;
	}

	return Mid(Length() - len, len);
}

ID_INLINE void idStr::Strip(const char c)
{
	StripLeading(c);
	StripTrailing(c);
}

ID_INLINE void idStr::Strip(const char *string)
{
	StripLeading(string);
	StripTrailing(string);
}

ID_INLINE bool idStr::CheckExtension(const char *ext)
{
	return idStr::CheckExtension(data, ext);
}

#ifdef _SPLASHDAMAGE
ID_INLINE idStr& idStr::CleanFilename( void )
{
    CleanFilename( data );
    len = Length( data );
    return *this;
}
#endif

ID_INLINE int idStr::Length(const char *s)
{
	int i;

	for (i = 0; s[i]; i++) {}

	return i;
}

ID_INLINE char *idStr::ToLower(char *s)
{
	for (int i = 0; s[i]; i++) {
#ifdef _HUMANHEAD
        // HUMANHEAD pdm: cast to unsigned for the sake of western european characters, which use the sign bit
        if ( CharIsUpper( (unsigned char)s[i] ) )
#else
		if (CharIsUpper(s[i]))
#endif
		{
			s[i] += ('a' - 'A');
		}
	}

	return s;
}

ID_INLINE char *idStr::ToUpper(char *s)
{
	for (int i = 0; s[i]; i++) {
#ifdef _HUMANHEAD
        // HUMANHEAD pdm: cast to unsigned for the sake of western european characters, which use the sign bit
        if ( CharIsLower( (unsigned char)s[i] ) )
#else
		if (CharIsLower(s[i]))
#endif
		{
			s[i] -= ('a' - 'A');
		}
	}

	return s;
}

ID_INLINE int idStr::Hash(const char *string)
{
	int i, hash = 0;

	for (i = 0; *string != '\0'; i++) {
		hash += (*string++) * (i + 119);
	}

	return hash;
}

ID_INLINE int idStr::Hash(const char *string, int length)
{
	int i, hash = 0;

	for (i = 0; i < length; i++) {
		hash += (*string++) * (i + 119);
	}

	return hash;
}

ID_INLINE int idStr::IHash(const char *string)
{
	int i, hash = 0;

	for (i = 0; *string != '\0'; i++) {
		hash += ToLower(*string++) * (i + 119);
	}

	return hash;
}

ID_INLINE int idStr::IHash(const char *string, int length)
{
	int i, hash = 0;

	for (i = 0; i < length; i++) {
		hash += ToLower(*string++) * (i + 119);
	}

	return hash;
}

ID_INLINE bool idStr::IsColor(const char *s)
{
	return (s[0] == C_COLOR_ESCAPE && s[1] != '\0' && s[1] != ' ');
}

#ifdef _SPLASHDAMAGE
ID_INLINE bool idStr::IsHexColor( const char *s )
{
    int i;
    for ( i = 0; s[i] && i < 6; i++ ) {
        if( !CharIsHex( s[i] ) ) {
            return false;
        }
    }
    return ( i == 6 );
}
#endif

ID_INLINE char idStr::ToLower(char c)
{
	if (c <= 'Z' && c >= 'A') {
		return (c + ('a' - 'A'));
	}

	return c;
}

ID_INLINE char idStr::ToUpper(char c)
{
	if (c >= 'a' && c <= 'z') {
		return (c - ('a' - 'A'));
	}

	return c;
}

ID_INLINE bool idStr::CharIsPrintable(int c)
{
	// test for regular ascii and western European high-ascii chars
	return (c >= 0x20 && c <= 0x7E) || (c >= 0xA1 && c <= 0xFF);
}

ID_INLINE bool idStr::CharIsLower(int c)
{
	// test for regular ascii and western European high-ascii chars
	return (c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFF);
}

ID_INLINE bool idStr::CharIsUpper(int c)
{
	// test for regular ascii and western European high-ascii chars
	return (c <= 'Z' && c >= 'A') || (c >= 0xC0 && c <= 0xDF);
}

ID_INLINE bool idStr::CharIsAlpha(int c)
{
	// test for regular ascii and western European high-ascii chars
	return ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
	        (c >= 0xC0 && c <= 0xFF));
}

ID_INLINE bool idStr::CharIsNumeric(int c)
{
	return (c <= '9' && c >= '0');
}

ID_INLINE bool idStr::CharIsNewLine(char c)
{
	return (c == '\n' || c == '\r' || c == '\v');
}

ID_INLINE bool idStr::CharIsTab(char c)
{
	return (c == '\t');
}

ID_INLINE int idStr::ColorIndex(int c)
{
#ifdef _SPLASHDAMAGE
    return ( ( c - '0' ) & COLOR_BITS );
#else
	return (c & 15);
#endif
}

ID_INLINE int idStr::DynamicMemoryUsed() const
{
	return (data == baseBuffer) ? 0 : alloced;
}

#ifdef _SPLASHDAMAGE
ID_INLINE bool idStr::CharIsHex( int c )
{
    return ( ( c >= '0' && c <= '9' ) || ( c >= 'A' && c <= 'F' ) || ( c >= 'a' && c <= 'f' ) );
}

ID_INLINE int idStr::HexForChar( int c )
{
    return ( c > '9' ? ( c >= 'a' ? ( c - 'a' + 10 ) : ( c - '7' ) ) : ( c - '0' ) );
}

ID_INLINE bool idStr::IsValidEmailAddress( void )
{
    return IsValidEmailAddress( data );
}

ID_INLINE int idStr::ColorChar(int c)
{
    return ( c & COLOR_BITS ) + '0';
}
#endif

#ifdef _WCHAR_LANG
/*
========================
idStr::UTF8Length
========================
*/
ID_INLINE int idStr::UTF8Length() const
{
    return UTF8Length( ( byte* )data );
}

/*
========================
idStr::UTF8Char
========================
*/
ID_INLINE uint32_t idStr::UTF8Char( int& idx ) const
{
    return UTF8Char( ( const byte* )data, idx );
}

/*
========================
idStr::ConvertToUTF8
========================
*/
ID_INLINE void idStr::ConvertToUTF8()
{
    idStr temp( *this );
    Clear();
    for( int index = 0; index < temp.Length(); ++index )
    {
        AppendUTF8Char( temp[index] );
    }
}

/*
========================
idStr::UTF8Char
========================
*/
ID_INLINE uint32_t idStr::UTF8Char( const char* s, int& idx )
{
    return UTF8Char( ( byte* )s, idx );
}

/*
========================
idStr::IsValidUTF8
========================
*/
ID_INLINE bool idStr::IsValidUTF8( const uint8_t* s, const int maxLen )
{
    utf8Encoding_t encoding;
    return IsValidUTF8( s, maxLen, encoding );
}

/*
========================
idStr::CopyRange
========================
*/
ID_INLINE void idStr::CopyRange( const char* text, int start, int end )
{
    int l = end - start;
    if( l < 0 )
    {
        l = 0;
    }

    EnsureAlloced( l + 1 );

    for( int i = 0; i < l; i++ )
    {
        data[ i ] = text[ start + i ];
    }

    data[ l ] = '\0';
    len = l;
}
#endif

#ifdef _RAVEN
// RAVEN BEGIN
// bdube: escapes
ID_INLINE int idStr::IsEscape( int* type ) const {
	return idStr::IsEscape( data, type );
}

ID_INLINE int idStr::IcmpNoEscape( const char *text ) const {
  assert( text );
  return idStr::IcmpNoEscape( data, text );
}

ID_INLINE idStr &idStr::RemoveEscapes ( int escapes ) {
	idStr::RemoveEscapes( data, escapes );
	len = Length( c_str() );
	return *this;
}
// RAVEN END
#endif

#ifdef _SPLASHDAMAGE
ID_INLINE void idStr::Append( char *dest, int size, const wchar_t *src ) {
	idStr tmp;
	tmp = src;
	Append(dest, size, tmp.c_str());
}

ID_INLINE void idStr::Copynz( char *dest, const wchar_t *src, int destsize ) {
	idStr tmp;
	tmp = src;
	Copynz(dest, tmp.c_str(), destsize);
}

ID_INLINE int idStr::FileNameHash( const int hashSize ) const {
	return FileNameHash( data, hashSize );
}
#endif

#endif /* !__STR_H__ */
