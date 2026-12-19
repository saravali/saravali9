/***********************************************************************
 This is the source code of Saravali, a program for Vedic and western astrology.

 File       src/base/AtlasLogic.cpp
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

#include "AtlasLogic.h"

#include "AtlasDao.h"
#include "gdiconfig.h"
#include "logger.h"
#include "mathbase.h"

extern Gdiconfig *gdiconfig;

#define COUNT_THREAD_SLEEP_MILLISEC 50
#define FETCH_THREAD_SLEEP_MILLISEC 50
#define LIFECYCLE_THREAD_SLEEP_MILLISEC 5

//#define DEBUG_ATLAS_LOGIC

/*****************************************************
**
**   AtlasLogic   ---   Constructor
**
******************************************************/
AtlasLogic::AtlasLogic( const bool runWorkerThreads )
{
	dao = new AtlasDao();

	if ( runWorkerThreads )
	{
		for ( int i = 0; i < ATLAS_MAX_GRID_ELEMENTS; i++ ) entries[i] = nullptr;
	  countWorker = std::thread( &AtlasLogic::execCountWorker, this );
	  fetchWorker = std::thread( &AtlasLogic::execFetchWorker, this );
	}
}

/*****************************************************
**
**   AtlasLogic   ---   Destructor
**
******************************************************/
AtlasLogic::~AtlasLogic()
{
	a_doExit.store( true );
	//dao->interruptAllQueries();

	countWorker.join();
	fetchWorker.join();

	// free memory of list elements
	resetEntries();
	delete dao;
}

/*****************************************************
**
**   AtlasLogic   ---   getFavouriteCountries
**
******************************************************/
std::list<AtlasCountry> AtlasLogic::getFavouriteCountries( std::vector<wxString> countries )
{
	wxString name;
	std::list<AtlasCountry> l;

	if ( countries.size() == 0 )
	{
		for( const auto &c : gdiconfig->prefs.atlasDialogFavouriteCountries )
		{
			countries.push_back( c );
		}
	}

	for( uint i = 0; i < countries.size(); i++ )
	{
		name = dao->getCountryName( countries[i] );
		if ( ! name.IsEmpty())
		{
			l.push_back( AtlasCountry( countries[i], name ));
		}
	}
	l.sort( []( const AtlasCountry &c1, const AtlasCountry &c2 ) -> bool { return ( c1.name < c2.name ); } );
	return l;
}

/*****************************************************
**
**   AtlasLogic   ---   getFeatureName
**
******************************************************/
wxString AtlasLogic::getFeatureName( wxString feature_class, wxString feature_code )
{
	wxString name;

	if ( feature_class.IsEmpty()) return wxEmptyString;
	if ( feature_code.IsEmpty()) return wxEmptyString;

	wxString key = feature_class + "." + feature_code;
	if ( featurenames.find( key ) == featurenames.end())
	{
		name = dao->getFeatureName( feature_class, feature_code );
		featurenames[key] = name;
	}
	else
	{
		name = featurenames[key];
	}
	return name;
}

/*****************************************************
**
**   AtlasLogic   ---   getCountryName
**
******************************************************/
wxString AtlasLogic::getCountryName( wxString iso )
{
	wxString name;

	if ( iso.IsEmpty()) return wxEmptyString;
	if ( countrynames.find( iso ) == countrynames.end())
	{
		name = dao->getCountryName( iso );
		countrynames[ iso ] = name;
	}
	else
	{
		name = countrynames[iso];
	}
	return name;
}

/*****************************************************
**
**   AtlasLogic   ---   getAdminName
**
******************************************************/
wxString AtlasLogic::getAdminName( wxString country_code, wxString admin1_code )
{
	wxString name;
	wxString key;
	if ( ! admin1_code.IsEmpty())
	{
		key = country_code + "." + admin1_code;
		if ( adminnames.find( key ) == adminnames.end())
		{
			name = dao->getAdminName( country_code, admin1_code );
			adminnames[ key ] = name;
		}
		else
		{
			name = adminnames[ key ];
		}
	}
	return name;
}

/*****************************************************
**
**   AtlasLogic   ---   resetEntries
**
******************************************************/
void AtlasLogic::resetEntries()
{
	for ( int i = 0; i < ATLAS_MAX_GRID_ELEMENTS; i++ )
	{
		if ( entries[i] ) delete entries[i];
		entries[i] = nullptr;
	}
}

/*****************************************************
**
**   AtlasLogic   ---   execCountWorker
**
******************************************************/
void AtlasLogic::execCountWorker()
{
	//while ( a_doExit.load() == false )
	while ( a_doExit == false )
	{
		std::this_thread::sleep_for( std::chrono::milliseconds( COUNT_THREAD_SLEEP_MILLISEC ));
		if ( a_countHasOrder )
		{
#ifdef DEBUG_ATLAS_LOGIC
			debuglog << "AtlasLogic::execCountWorker: location count started, filter " << filter
				<< " country " << country << " mode " << mode;
			StopWatch sw;
#endif
			const int c = dao->getMatchCount( filter, country, mode );
			a_count = c;
			a_countHasOrder = false;
			a_countHasNews = true;

#ifdef DEBUG_ATLAS_LOGIC
			debuglog << "AtlasLogic::execCountWorker: location count finished, " << c << " results in "
				<< sw.getElapsedMillisec() << " millisec";
#endif
		}
	}
}

/*****************************************************
**
**   AtlasLogic   ---   execFetchWorker
**
******************************************************/
void AtlasLogic::execFetchWorker()
{
	while ( a_doExit.load() == false )
	{
		std::this_thread::sleep_for( std::chrono::milliseconds( FETCH_THREAD_SLEEP_MILLISEC ));
		if ( a_fetchHasOrder )
		{
			a_fetchIsWorking = true;
#ifdef DEBUG_ATLAS_LOGIC
			debuglog << "AtlasLogicFetchWorker: location fetch started, filter " << filter
				<< " country " << country << " mode " << mode << " offset " <<  a_fetchOffset;
			StopWatch sw;
#endif


			std::vector<AtlasEntry> l = dao->getEntries( filter, country, mode,
				ATLAS_MAX_GRID_ELEMENTS, a_fetchOffset.load() );

			if ( l.size() > 0 )
			{
				for ( uint i = 0; i < l.size(); i++ )
				{
					l[i].country = getCountryName( l[i].country_code );
					l[i].admin = getAdminName( l[i].country_code, l[i].admin1_code );
				}

				// update entries
				std::lock_guard guard( mutex );
				resetEntries();
				for ( uint i = 0; i < l.size(); i++ )
				{
					entries[i] = new AtlasEntry( l[i] );
				}
#ifdef DEBUG_ATLAS_LOGIC
				debuglog << "AtlasLogicFetchWorker: location fetch finished, " << l.size() << " results in "
					<< sw.getElapsedMillisec() << " millisec";
#endif

			}
			else
			{
#ifdef DEBUG_ATLAS_LOGIC
				debuglog << "AtlasLogicFetchWorker: location fetch finished, no results";
#endif
				std::lock_guard guard( mutex );
				resetEntries();
			}
			a_fetchIsWorking = false;
			a_fetchHasOrder = false;
			a_fetchHasNews = true;
		}
	}
}

/*****************************************************
**
**   AtlasLogic   ---   updateFilter
**
******************************************************/
void AtlasLogic::updateFilter()
{
	resetEntries();

	a_countHasOrder = true;
	a_fetchHasOrder = true;
}

/*****************************************************
**
**   AtlasLogic   ---   setFilterConditions
**
******************************************************/
void AtlasLogic::setFilterConditions( wxString f, wxString c, const int& m )
{
#ifdef DEBUG_ATLAS_LOGIC
	debuglog << "AtlasLogic::setFilterConditions filter " << f << " country " << c << " mode " << m;
#endif
	filter = f.Trim( true ).Trim( false );
	filter.Replace( "*", "%" );
	filter.Replace( "?", "_" );
	country = c;
	mode = m;

	a_fetchOffset = 0;
	updateFilter();
}

/*****************************************************
**
**   AtlasLogic   ---   getEntryByRowId
**
******************************************************/
AtlasEntry *AtlasLogic::getEntryByRowId( const int &rowid )
{
#ifdef DEBUG_ATLAS_LOGIC
			debuglog << "AtlasLogic::getEntryByRowId rowid " << rowid << " ATLAS_MAX_GRID_ELEMENTS " << ATLAS_MAX_GRID_ELEMENTS
				<< " a_fetchHasOrder " << std::boolalpha << a_fetchHasOrder << " a_fetchIsWorking " << a_fetchIsWorking;
#endif
	for ( int i = 0; i < ATLAS_MAX_GRID_ELEMENTS; i++ )
	{
		if ( entries[i] != nullptr && entries[i]->rowid == rowid )
		{
			return entries[i];
		}
	}
/*
	// TODO was macht der? kann a_fetchIsWorking raus?
	// TODO resetEntries is falsch hier, das wird doch pro row ausgeführt.
	if ( rowid > 0 && ! a_fetchHasOrder && ! a_fetchIsWorking )
	{
		std::lock_guard guard( mutex );
		resetEntries();
		a_fetchOffset = std::max( 0, rowid - 15 );
		a_fetchHasOrder = true;
	}
	*/
	return nullptr;
}

/*****************************************************
**
**   AtlasLogic   ---   getFullEntry
**
******************************************************/
AtlasEntry AtlasLogic::getFullEntry( const int &featureid )
{
	AtlasEntry entry = dao->getFullEntry( featureid );
	entry.country = getCountryName( entry.country_code );
	entry.admin = getAdminName( entry.country_code, entry.admin1_code );
	return entry;
}

/*****************************************************
**
**   AtlasLogic   ---   saveEntry
**
******************************************************/
void AtlasLogic::saveEntry( AtlasEntry &entry )
{
	dao->saveEntry( entry );
}

/*****************************************************
**
**   AtlasLogic   ---   deleteEntry
**
******************************************************/
void AtlasLogic::deleteEntry( const int& id )
{
	dao->deleteEntry( id );
}


