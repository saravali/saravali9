/***********************************************************************
 This is the source code of Saravali, a program for Vedic and western astrology.

 File       src/dialogs/ChartOptionsUranian.cpp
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

#include "ChartOptionsUranian.h"

#include "ChartConfig.h"
#include "enumserializer.h"
#include "logger.h"

#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/valgen.h>

// begin wxGlade: ::extracode
// end wxGlade

/*****************************************************
**
**   ChartOptionsUranian   ---   Constructor
**
******************************************************/
ChartOptionsUranian::ChartOptionsUranian( wxWindow *parent, ContextProps_ptr props, ChartConfig *cfg )
	: ChartOptionsPanel( parent, props, ChartConfigId::Uranian, cfg )
{
	assert( cfg );

	// begin wxGlade: ChartOptionsUranian::ChartOptionsUranian
	wxBoxSizer* sizer_main = new wxBoxSizer(wxVERTICAL);
	wxStaticBoxSizer* sizer_chart_options = new wxStaticBoxSizer(new wxStaticBox(this, wxID_ANY, _("UranianChart Options")), wxHORIZONTAL);
	sizer_main->Add(sizer_chart_options, 1, wxEXPAND, 0);
	wxFlexGridSizer* grid_chart_options = new wxFlexGridSizer(2, 2, 0, 0);
	sizer_chart_options->Add(grid_chart_options, 1, wxEXPAND, 0);
	label_chartorigin = new wxStaticText(sizer_chart_options->GetStaticBox(), wxID_ANY, _("Origin for Higher Divisions"));
	grid_chart_options->Add(label_chartorigin, 1, wxALIGN_CENTER_VERTICAL|wxALL, 3);
	const wxString *choice_chart_origin_choices = NULL;
	choice_chart_origin = new wxChoice(sizer_chart_options->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, 0, choice_chart_origin_choices);
	grid_chart_options->Add(choice_chart_origin, 0, wxALL|wxEXPAND, 3);
	label_chartcenter = new wxStaticText(sizer_chart_options->GetStaticBox(), wxID_ANY, _("Center of Chart"));
	grid_chart_options->Add(label_chartcenter, 1, wxALIGN_CENTER_VERTICAL|wxALL, 3);
	const wxString choice_chart_center_choices[] = {
		_("Nothing"),
		_("Division D-N"),
		_("Total Degrees"),
		_("D-N + Total Degrees"),
	};
	choice_chart_center = new wxChoice(sizer_chart_options->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, 4, choice_chart_center_choices);
	choice_chart_center->SetSelection(0);
	grid_chart_options->Add(choice_chart_center, 0, wxALL|wxEXPAND, 3);
	wxStaticBoxSizer* sizer_colors = new wxStaticBoxSizer(new wxStaticBox(this, wxID_ANY, _("Use Colors for")), wxVERTICAL);
	sizer_main->Add(sizer_colors, 0, wxALL|wxEXPAND, 3);
	check_use_planetcolors = new wxCheckBox(sizer_colors->GetStaticBox(), wxID_ANY, _("Planets"));
	sizer_colors->Add(check_use_planetcolors, 0, wxALL, 3);
	check_use_signcolors = new wxCheckBox(sizer_colors->GetStaticBox(), wxID_ANY, _("Signs"));
	sizer_colors->Add(check_use_signcolors, 0, wxALL|wxEXPAND, 3);
	check_use_housecolors = new wxCheckBox(sizer_colors->GetStaticBox(), wxID_ANY, _("House Numbers"));
	sizer_colors->Add(check_use_housecolors, 0, wxALL|wxEXPAND, 3);
	wxStaticBoxSizer* sizer_matches = new wxStaticBoxSizer(new wxStaticBox(this, wxID_ANY, _("Events")), wxVERTICAL);
	sizer_main->Add(sizer_matches, 0, wxALL|wxEXPAND, 3);
	check_showmatches = new wxCheckBox(sizer_matches->GetStaticBox(), wxID_ANY, _("Show Matches on Mouseover"));
	sizer_matches->Add(check_showmatches, 0, wxALL, 3);
	
	SetSizer(sizer_main);
	sizer_main->Fit(this);
	// end wxGlade

	check_use_planetcolors->SetValidator( wxGenericValidator( &cfg->showPlanetColors ));
	check_use_signcolors->SetValidator( wxGenericValidator( &cfg->showSignColors ));
	check_use_housecolors->SetValidator( wxGenericValidator( &cfg->showHouseColors ));

	choice_chart_origin->Clear();
	for ( const auto &o : Enum<UranianChartOrigin>() )
	{
		choice_chart_origin->Append( enum_to_string( o ));
	}
	choice_chart_origin->SetValidator( wxGenericValidator( (int*)&cfg->uranianChartOrigin ));

	choice_chart_center->SetValidator( wxGenericValidator( &cfg->chartCenterType ));

	check_showmatches->SetValidator( wxGenericValidator( &cfg->showMatchesOnMouseOver ));
}

