/***********************************************************************
 This is the source code of Saravali, a program for Vedic and western astrology.

 File       src/base/AtlasImporter.h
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

#ifndef _ATLASIMPORTER_H_
#define _ATLASIMPORTER_H_

#include "constants.h"

#include <wx/string.h>
#include <atomic>
#include <mutex>
#include <thread>

class AtlasDao;

/*************************************************//**
*
*  
*
******************************************************/
class AtlasImporter
{
public:

	AtlasImporter();

	~AtlasImporter();

	ThreadStatus getThreadStatus() const { return a_workerStatus; }

	// cancel import
	void doCancel() { a_workerHasCancelOrder = true; }

	// start import
	void run() { a_workerHasStartOrder = true; }

	void setImportFile( const wxString& );

	void setDatabaseFile( const wxString& );

	// get description for current status (used by import dialog)
	wxString getRunStatusDescription() const;

	// get description for error (used by import dialog)
	wxString getErrorStatusDescrption() const;

protected:

	std::thread worker;

	void execWorker();

	void addQueryPart( const wxString& );

	void execQueryBundle();

	std::atomic_bool a_workerHasStartOrder = false;

	std::atomic_bool a_workerHasCancelOrder = false;

	// progress in percent
	std::atomic_int a_importProgress = 0;

	// current line of sqlfile importer is working on
	std::atomic_int a_currentLine = 0;

	// needed for progress information
	std::atomic_int a_totalSqlfileSize = 0;

	// needed for progress information
	std::atomic_int a_finishedSqlfileSize = 0;

	std::atomic_bool a_doExit = false;

	std::atomic<ThreadStatus> a_workerStatus = ThreadStatus::Waiting;

	std::mutex mutex;

	wxString errorMessage;

	wxString dbfile;

	wxString sqlfile;

	wxString currentQuery;

	AtlasDao *dao = nullptr;

	// current query bundle
	std::list<wxString> qb;

};

#endif // _ATLASIMPORTER_H_

