/***********************************************************************
 This is the source code of Saravali, a program for Vedic and western astrology.

 File       src/base/AtlasImporter.cpp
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

#include "AtlasImporter.h"

#include "AtlasDao.h"
#include "enumserializer.h"
#include "FileConfig.h"
#include "logger.h"

#include <wx/filename.h>
#include <wx/textfile.h>

#include <format>

#define QUERY_BUNDLESIZE 100
#define THREE_DOTS " ..."

//#define DEBUG_ATLAS_IMPORTER

/*****************************************************
**
**   AtlasImporter   ---   Constructor
**
******************************************************/
AtlasImporter::AtlasImporter()
{
#ifdef DEBUG_ATLAS_IMPORTER
	debuglog << "AtlasImportWorker Constructor";
#endif

	dao = new AtlasDao;
	worker = std::thread( &AtlasImporter::execWorker, this );
}

/*****************************************************
**
**   AtlasImporter   ---   Destructor
**
******************************************************/
AtlasImporter::~AtlasImporter()
{
	a_doExit = true;
	worker.join();
	delete dao;
}

/*****************************************************
**
**   AtlasImporter   ---   execWorker
**
******************************************************/
void AtlasImporter::execWorker()
{
	while( ! a_doExit )
	{
		if ( a_workerHasStartOrder )
		{
			a_workerHasStartOrder = false;
			a_currentLine = 0;
			a_workerStatus = ThreadStatus::Working;
			a_totalSqlfileSize = 0;
			a_finishedSqlfileSize = 0;
			a_importProgress = 0;

	#ifdef DEBUG_ATLAS_IMPORTER
			debuglog << "AtlasImporter::execWorker import started";
	#endif
			wxString buf;
			wxTextFile textfile;

			if ( ! textfile.Open( sqlfile, wxConvUTF8 ))
			{
				errorMessage = "Cannot open file " + sqlfile;
				errorlog << errorMessage;
				a_workerStatus = ThreadStatus::Error;
			}

			if ( a_workerStatus == ThreadStatus::Working )
			{
				a_totalSqlfileSize = (long)wxFileName::GetSize( sqlfile ).ToULong();

				if ( wxFileName::Exists( dbfile ))
				{
					if ( ! FileConfig::get()->backupFile( dbfile ))
					{
						errorMessage = "Cannot backup database file " + dbfile;
						errorlog << errorMessage;
						a_workerStatus = ThreadStatus::Error;
					}
					if ( a_workerStatus == ThreadStatus::Working &&  ! wxRemoveFile( dbfile ))
					{
						errorMessage = "Cannot remove database file " + dbfile;
						errorlog << errorMessage;
						a_workerStatus = ThreadStatus::Error;
					}
				}
			}

			if ( a_workerStatus == ThreadStatus::Working )
			{
				for ( buf = textfile.GetFirstLine(); ! textfile.Eof(); buf = textfile.GetNextLine())
				{
					buf = buf.Trim( true ).Trim( false );
					a_currentLine++;

					if ( a_workerHasCancelOrder || a_doExit )
					{
						a_workerStatus = ThreadStatus::Canceled;
						break;
					}
					if ( a_workerStatus == ThreadStatus::Error )
					{
						break;
					}
					addQueryPart( buf );
				}
				textfile.Close();
			}

			// Process remaining queries
			if ( a_workerStatus == ThreadStatus::Working && qb.size() > 0 )
			{
				execQueryBundle();
			}

			// Finished, set thread status if still working (i.e. no error, cancel or exit command)
			if ( a_workerStatus == ThreadStatus::Working )
			{
				a_workerStatus = ThreadStatus::Finished;
			}
			a_workerHasCancelOrder = false;

			const auto errorStack = dao->getErrorStack();
			if ( errorStack.size())
			{
				errorlog << "AtlasImporter::execWorker import had " << errorStack.size() << " errors.";
			}

#ifdef DEBUG_ATLAS_IMPORTER
			debuglog << "AtlasImporter::execWorker import finished, " << a_currentLine
				<< " lines imported, thread status " << enum_to_string( a_workerStatus ) << ", "
				<< errorStack.size() << " errors";
#endif
		}
	}
}

/*****************************************************
**
**   AtlasImporter   ---   addQueryPart
**
******************************************************/
void AtlasImporter::addQueryPart( const wxString &buf )
{
	if ( a_workerStatus != ThreadStatus::Working )
	{
		const ThreadStatus status = a_workerStatus;
		errorlog << "AtlasImporter::addQueryPart called with wrong thread status " << enum_to_string( status );
		return;
	}

	// Comment, skip
	if ( buf.StartsWith( "--" )) return;

	if ( ! currentQuery.IsEmpty()) currentQuery << " ";
	currentQuery << buf;

	if ( buf.Find( ';' ) != wxNOT_FOUND )
	{
		a_finishedSqlfileSize += buf.Length();
		a_finishedSqlfileSize += 2;
		a_importProgress = (long)(100.0 * (double)a_finishedSqlfileSize / (double)a_totalSqlfileSize );
		qb.push_back( currentQuery );
		currentQuery.Clear();
		if ( qb.size() > 0 &&  ( qb.size() % QUERY_BUNDLESIZE ) == 0 )
		{
			execQueryBundle();
		}
	}
}

/*****************************************************
**
**   AtlasImporter   ---   execQueryBundle
**
******************************************************/
void AtlasImporter::execQueryBundle()
{
	#ifdef DEBUG_ATLAS_IMPORTER
			debuglog << "AtlasImporter::execQueryBundle size " << qb.size();
	#endif

	assert( dao );
	int ret = dao->executeQueryBundle( qb, false );
	if( ret != (int)qb.size())
	{
		a_workerStatus = ThreadStatus::Error;
		errorMessage = dao->getLastErrorMessage();
	}
	qb.clear();
}

/*****************************************************
**
**   AtlasImporter   ---   setImportFile
**
******************************************************/
void AtlasImporter::setImportFile( const wxString &s )
{
	std::lock_guard guard( mutex );
	sqlfile = s;
}

/*****************************************************
**
**   AtlasImporter   ---   setDatabaseFile
**
******************************************************/
void AtlasImporter::setDatabaseFile( const wxString &s )
{
	std::lock_guard guard( mutex );
	dbfile = s;
}

/*****************************************************
**
**   AtlasImporter   ---   getErrorStatusDescrption
**
******************************************************/
wxString AtlasImporter::getErrorStatusDescrption() const
{
	wxString s;
	if ( a_workerStatus == ThreadStatus::Error )
	{
			s << "Database filename: " << dbfile << "\n"
			<< "SQL filename: " << sqlfile << "\n"
			<< "Error message: " << errorMessage;
	}
	else
	{
		s = _( "No error" );
	}

#ifdef DEBUG_ATLAS_IMPORTER
	debuglog << "AtlasImporter::getErrorStatusDescrption: " << s;
#endif
	return s;
}

/*****************************************************
**
**   AtlasImporter   ---   getRunStatusDescription
**
******************************************************/
wxString AtlasImporter::getRunStatusDescription() const
{
	wxString label;
	if ( a_workerStatus == ThreadStatus::Working )
	{
		if ( a_importProgress == 0 )
		{
			label << tr( "Reading file" ) << THREE_DOTS;
		}
		else if ( a_importProgress < 99 )
		{
			const int p = a_importProgress;
			label = std::format( "{}: {}%", tr( "Insert" ), p );
		}
		else
		{
			label << _( "Commit" ) << THREE_DOTS;
		}
	}
	return label;
}


