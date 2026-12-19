/***********************************************************************
 This is the source code of Saravali, a program for Vedic and western astrology.

 File       src/base/AtlasLogic.h
 Release    9.0

 This is free and unencumbered software released into the public domain.

 Anyone is free to copy, modify, publish, use, compile, sell, or
 distribute this software, either in source code form or as a compiled
 binary, for any purpose, commercial or non-commercial, and by any
 means.

 In jurisdictions that recognize copyright laws, the author or authors
 of this software dedicate any and all copyright interest in the
 software to the public domain. We make this dedication for the benefit
 of the public at large and to the detriment of our heirs and
 successors. We intend this dedication to be an overt act of
 relinquishment in perpetuity of all present and future rights to this
 software under copyright law.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
 OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
 ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 OTHER DEALINGS IN THE SOFTWARE.

 For more information, please refer to <http://unlicense.org/>

************************************************************************/

#ifndef ATLASLOGIC_H_
#define ATLASLOGIC_H_

#include "AtlasDao.h"
#include "constants.h"

#include <atomic>
#include <list>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

/*************************************************//**
*
*
*
******************************************************/
class AtlasLogic
{
public:

	AtlasLogic( const bool runWorkerThreads = false );

	~AtlasLogic();

	std::list<AtlasCountry> getFavouriteCountries( std::vector<wxString> );

	void setFilterConditions( wxString f, wxString c, const int& m );

	void updateFilter();

	AtlasEntry *getEntryByRowId( const int &rowid );

	AtlasEntry getFullEntry( const int &featureid );

	// for AtlasDialog: update display of matching items
	bool getCountHasNews() const { return a_countHasNews; }

	// reset flag after information is handled
	void resetCountHasNews() { a_countHasNews = false; }

	int getCount() const { return a_count; }

	// for AtlasDialog: update display of matching items
	bool getFetchHasNews() const { return a_fetchHasNews; }

	// reset flag after information is handled
	void resetFetchHasNews() { a_fetchHasNews = false; }

	void saveEntry( AtlasEntry& );

	void deleteEntry( const int& id );

private:

	// thread for counting total number of matching items
	std::thread countWorker;
	void execCountWorker();

	// for AtlasDialog: update display of matching items
	std::atomic_bool a_countHasNews = true;

	// for countWorker thread: start counting items
	std::atomic_bool a_countHasOrder = false;

	// total nnumber of matching items
	std::atomic_int a_count = 0;

	// thread for fetching atlas items
	std::thread fetchWorker;
	void execFetchWorker();

	// for AtlasDialog: update items
	std::atomic_bool a_fetchHasNews = true;

	// for fetchWorker thread: start fetching items
	std::atomic_bool a_fetchHasOrder = false;

	// is true during replacement of items -> no read/write access from other threads 
	std::atomic_bool a_fetchIsWorking = false;

	// start fetching from this offset
	std::atomic_int a_fetchOffset = 0;

	// flag for termination of secondary threads
	std::atomic_bool a_doExit = false;

	std::mutex mutex;

	class AtlasDao *dao = nullptr;

	// maps for caching items
	std::map<wxString, wxString> countrynames;
	std::map<wxString, wxString> featurenames;
	std::map<wxString, wxString> adminnames;

	wxString getCountryName( wxString iso );

	wxString getAdminName( wxString country_code, wxString admin1_code );

	wxString getFeatureName( wxString feature_class, wxString feature_code );

	// delete entry pointers. Attention: this action must be done exclusively (mutex)
	void resetEntries();

	wxString country;

	wxString filter;

	// DB viewname for fetch: values 0,1,2 { "atlas", "atlas_ascii", "atlas_alias" };
	int mode = 0;

	// see constants.h ATLAS_MAX_GRID_ELEMENTS=50
	AtlasEntry *entries[ATLAS_MAX_GRID_ELEMENTS];

protected:
};

#endif // ATLASLOGIC_H_

